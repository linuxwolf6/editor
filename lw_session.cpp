#include "lw_session.h"
#include "lw_pngwrite.h"
#ifdef USE_GLFW
#include "lw_glfw.h"
#endif

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <locale>
#include <mutex>
#include <sstream>
#include <unordered_map>

#ifdef _WIN32
#include <windows.h>
#else
#include <fcntl.h>
#include <sys/file.h>
#include <unistd.h>
#endif

using namespace lwlib;

namespace
{
	namespace fs = std::filesystem;
	using Clock = std::chrono::steady_clock;
	constexpr auto captureInterval = std::chrono::seconds(5);
	constexpr auto diagnosticInterval = std::chrono::seconds(5);
	constexpr auto mousePositionInterval = std::chrono::milliseconds(500);

	// SDL diagnostics may come from worker threads. Serialize them with the
	// editor's session records so the files share one chronological sequence.
	std::mutex logMutex;
	SDL_LogOutputFunction previousLogOutput;
	void *previousLogData;

	fs::path root;
	std::string sessionName;
	std::string commandLine;
	std::string buildId;
	std::string sessionWarning;
	std::ofstream timeline;
	std::ofstream messages;
	std::ofstream diagnostics;
	std::unordered_map<std::string, Clock::time_point> recentDiagnostics;
	Clock::time_point pruneDiagnosticsAt;
	bool diagnosticWriteFailed;
	uint64_t sequence;
	Clock::time_point nextCapture;
	Clock::time_point nextMousePosition;
	int lastMouseX, lastMouseY;

	// The OS releases the lock on exit, including after an unclean shutdown.
	class SessionLock
	{
	public:
		bool acquire(const fs::path &path)
		{
#ifdef _WIN32
			handle = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr,
				OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
			return handle != INVALID_HANDLE_VALUE;
#else
			fd = open(path.c_str(), O_WRONLY | O_CREAT | O_CLOEXEC, 0666);
			return fd >= 0 && flock(fd, LOCK_EX | LOCK_NB) == 0;
#endif
		}

		~SessionLock()
		{
#ifdef _WIN32
			if (handle != INVALID_HANDLE_VALUE)
				CloseHandle(handle);
#else
			if (fd >= 0)
				close(fd);
#endif
		}

	private:
#ifdef _WIN32
		HANDLE handle = INVALID_HANDLE_VALUE;
#else
		int fd = -1;
#endif
	};

	SessionLock sessionLock;
	bool ownsLock;

	std::string quote(const std::string &value)
	{
		static const char hex[] = "0123456789ABCDEF";
		std::string result = "\"";
		for (unsigned char c : value)
		{
			switch (c)
			{
			case '\\': result += "\\\\"; break;
			case '"': result += "\\\""; break;
			case '\n': result += "\\n"; break;
			case '\r': result += "\\r"; break;
			case '\t': result += "\\t"; break;
			default:
				if (c >= 32 && c < 127)
					result += static_cast<char>(c);
				else
				{
					result += "\\x";
					result += hex[c >> 4];
					result += hex[c & 15];
				}
			}
		}
		return result + '"';
	}

	// Fingerprint the executable itself so the ID reflects local edits and
	// build options and stays stable when the same binary is copied or renamed.
	std::string executableBuildId(const char *launchPath)
	{
		std::ifstream executable;
#ifdef _WIN32
		std::wstring path(32768, L'\0');
		const DWORD length = GetModuleFileNameW(nullptr, path.data(), static_cast<DWORD>(path.size()));
		if (length > 0 && length < path.size())
			executable.open(fs::path(path.substr(0, length)), std::ios::binary);
#elif defined(__linux__)
		executable.open("/proc/self/exe", std::ios::binary);
#endif
		if (!executable.is_open() && launchPath && launchPath[0])
			executable.open(launchPath, std::ios::binary);
		if (!executable.is_open())
			return "unavailable";

		uint64_t hash = 14695981039346656037ULL;
		char buffer[64 * 1024];
		do
		{
			executable.read(buffer, sizeof(buffer));
			const auto count = executable.gcount();
			for (std::streamsize i = 0; i < count; ++i)
			{
				hash ^= static_cast<unsigned char>(buffer[i]);
				hash *= 1099511628211ULL;
			}
		}
		while (executable);
		if (executable.bad() || !executable.eof())
			return "unavailable";

		std::ostringstream id;
		id.imbue(std::locale::classic());
		id << "fnv1a64:" << std::hex << std::setw(16) << std::setfill('0') << hash;
		return id.str();
	}

	std::string utcTimestamp()
	{
		const auto now = std::chrono::system_clock::now();
		const auto epoch = std::chrono::duration_cast<std::chrono::milliseconds>(
			now.time_since_epoch());
		const auto seconds = std::chrono::duration_cast<std::chrono::seconds>(epoch);
		const std::time_t time = static_cast<std::time_t>(seconds.count());
		std::ostringstream text;
		text.imbue(std::locale::classic());
		text << std::put_time(std::gmtime(&time), "%Y-%m-%dT%H:%M:%S") << '.'
			<< std::setw(3) << std::setfill('0') << (epoch - seconds).count() << 'Z';
		return text.str();
	}

	bool warn(const char *text)
	{
		sessionWarning = text;
		return false;
	}

	bool writeRecord(const char *kind, const std::string &detail, std::ofstream *copy)
	{
		std::ostringstream line;
		line.imbue(std::locale::classic());
		line << ++sequence << ' ' << utcTimestamp() << ' ' << kind;
		if (!detail.empty())
			line << ' ' << detail;
		line << '\n';
		const auto entry = line.str();
		timeline << entry << std::flush;
		if (copy)
			*copy << entry << std::flush;
		return timeline && (!copy || *copy);
	}

	void recordLocked(const char *kind, const std::string &detail = {}, bool message = false)
	{
		if (Session::active() && !writeRecord(kind, detail, message ? &messages : nullptr))
			warn("Could not write to the session logs.");
	}

	void record(const char *kind, const std::string &detail = {}, bool message = false)
	{
		const std::lock_guard<std::mutex> lock(logMutex);
		recordLocked(kind, detail, message);
	}

	const char *priorityName(SDL_LogPriority priority)
	{
		switch (priority)
		{
		case SDL_LOG_PRIORITY_INFO: return "info";
		case SDL_LOG_PRIORITY_WARN: return "warning";
		case SDL_LOG_PRIORITY_ERROR: return "error";
		case SDL_LOG_PRIORITY_CRITICAL: return "critical";
		default: return "unknown";
		}
	}

	void SDLCALL logOutput(void *, int category, SDL_LogPriority priority, const char *message)
	{
		if (previousLogOutput)
			previousLogOutput(previousLogData, category, priority, message);

		if (priority < SDL_LOG_PRIORITY_INFO)
			return;

		const std::lock_guard<std::mutex> lock(logMutex);
		if (!Session::active())
			return;

		const auto now = Clock::now();
		if (now >= pruneDiagnosticsAt)
		{
			for (auto it = recentDiagnostics.begin(); it != recentDiagnostics.end();)
			{
				if (now - it->second >= diagnosticInterval)
					it = recentDiagnostics.erase(it);
				else
					++it;
			}
			pruneDiagnosticsAt = now + diagnosticInterval;
		}

		const std::string detail = std::string("level=") + priorityName(priority) +
			" category=" + std::to_string(category) + " text=" + quote(message);
		auto [entry, inserted] = recentDiagnostics.try_emplace(detail, now);
		if (!inserted && now - entry->second < diagnosticInterval)
			return;
		entry->second = now;

		if (!writeRecord("diagnostic", detail, &diagnostics) && !diagnosticWriteFailed)
		{
			diagnosticWriteFailed = true;
			std::fputs("Could not write to the session diagnostic log.\n", stderr);
		}
	}

	void restoreLogOutput()
	{
		SDL_LogSetOutputFunction(previousLogOutput, previousLogData);
	}

	bool validName(const std::string &name)
	{
		const auto alphanumeric = [](char c) {
			return (c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') ||
				(c >= 'a' && c <= 'z');
		};
		if (name.empty() || name.size() > 80 || !alphanumeric(name.front()) ||
			name.back() == ' ')
			return false;

		std::string upper;
		for (char c : name)
		{
			if (!alphanumeric(c) && c != ' ' && c != '-' && c != '_')
				return false;
			upper += (c >= 'a' && c <= 'z') ? c - 'a' + 'A' : c;
		}
		return upper != "CON" && upper != "PRN" && upper != "AUX" && upper != "NUL" &&
			!(upper.size() == 4 && (upper.compare(0, 3, "COM") == 0 ||
				upper.compare(0, 3, "LPT") == 0) && upper[3] >= '0' && upper[3] <= '9');
	}

	fs::path activePath()
	{
		return root / ".active-session";
	}

	bool isSavedSession(const fs::path &folder)
	{
		std::error_code error;
		return fs::is_directory(fs::symlink_status(folder, error)) &&
			fs::is_regular_file(fs::symlink_status(folder / "session.txt", error));
	}

	bool saveName(const fs::path &path, const std::string &name)
	{
		auto temporary = path;
		temporary += ".tmp";
		std::ofstream state(temporary, std::ios::binary | std::ios::trunc);
		state << name << '\n';
		state.close();
		std::error_code error;
		if (state)
		{
			fs::rename(temporary, path, error);
			if (!error)
				return true;
		}
		fs::remove(temporary, error);
		return false;
	}

	// A process can exit partway through a write. Recover the last complete
	// line and preserve the sequence shared by both logs across launches.
	bool recoverLog(const fs::path &path)
	{
		std::ifstream previous(path, std::ios::binary);
		if (!previous)
			return false;

		uintmax_t completeBytes = 0;
		std::string line;
		while (std::getline(previous, line) && !previous.eof())
		{
			completeBytes += line.size() + 1;
			std::istringstream entry(line);
			entry.imbue(std::locale::classic());
			uint64_t number;
			if (entry >> number)
				sequence = std::max(sequence, number);
		}
		if (previous.bad())
			return false;
		previous.close();

		std::error_code error;
		if (fs::file_size(path, error) > completeBytes && !error)
			fs::resize_file(path, completeBytes, error);
		return !error;
	}

	bool openLogs(const fs::path &folder, bool resume)
	{
		const auto timelinePath = folder / "session.txt";
		const auto messagesPath = folder / "messages.log";
		const auto diagnosticsPath = folder / "diagnostics.log";
		sequence = 0;
		if (resume)
		{
			std::error_code error;
			const bool hasDiagnostics = fs::exists(diagnosticsPath, error);
			if (error || !recoverLog(timelinePath) || !recoverLog(messagesPath) ||
				(hasDiagnostics && !recoverLog(diagnosticsPath)))
				return false;
		}

		timeline = std::ofstream(timelinePath, std::ios::app | std::ios::binary);
		messages = std::ofstream(messagesPath, std::ios::app | std::ios::binary);
		diagnostics = std::ofstream(diagnosticsPath, std::ios::app | std::ios::binary);
		if (timeline && messages && diagnostics)
			return true;

		timeline.close();
		messages.close();
		diagnostics.close();
		return false;
	}

	void getMousePosition(int &x, int &y)
	{
#ifdef USE_GLFW
		Glfw::getCursorPos(x, y);
#else
		SDL_GetMouseState(&x, &y);
#endif
	}

	void begin(const std::string &name, bool resume)
	{
		sessionName = name;
		sessionWarning.clear();
		if (!resume && !saveName(root / ".session-name", name))
			warn("Could not remember the session name.");
		nextCapture = Clock::now();
		nextMousePosition = nextCapture + mousePositionInterval;
		getMousePosition(lastMouseX, lastMouseY);
		recentDiagnostics.clear();
		pruneDiagnosticsAt = nextCapture;
		diagnosticWriteFailed = false;
		recordLocked(resume ? "session_resume" : "session_start", quote(name));
		recordLocked("build_id", quote(buildId));
		recordLocked("command_line", commandLine);
	}
}

void Session::init(const fs::path &dataPath, int argc, char *argv[])
{
	SDL_LogGetOutputFunction(&previousLogOutput, &previousLogData);
	SDL_LogSetOutputFunction(logOutput, nullptr);
	std::atexit(restoreLogOutput);

	const std::lock_guard<std::mutex> lock(logMutex);
	root = dataPath / "sessions";
	buildId = executableBuildId(argc > 0 ? argv[0] : nullptr);
	for (int i = 0; i < argc; ++i)
	{
		if (i > 0)
			commandLine += ' ';
		commandLine += quote(argv[i]);
	}

	std::error_code error;
	fs::create_directories(root, error);
	if (error || !(ownsLock = sessionLock.acquire(root / ".lock")))
		warn("The session directory is unavailable or is in use by another editor.");
}

bool Session::active()
{
	return !sessionName.empty();
}

std::string Session::rememberedName()
{
	if (root.empty())
		return {};

	std::string name;
	std::ifstream saved(root / ".session-name", std::ios::binary);
	if (std::getline(saved, name))
		return name;

	std::ifstream state(activePath(), std::ios::binary);
	if (std::getline(state, name) && validName(name))
		return name;
	return {};
}

void Session::rememberName(const char *name)
{
	const std::lock_guard<std::mutex> lock(logMutex);
	if (ownsLock && !saveName(root / ".session-name", name))
		warn("Could not remember the session name.");
}

std::vector<std::string> Session::savedNames()
{
	const std::lock_guard<std::mutex> lock(logMutex);
	std::vector<std::string> names;
	if (root.empty())
		return names;

	std::error_code error;
	for (fs::directory_iterator entry(root, error), end; !error && entry != end; entry.increment(error))
	{
		const auto name = entry->path().filename().u8string();
		if (validName(name) && isSavedSession(entry->path()))
			names.push_back(name);
	}
	std::sort(names.begin(), names.end());
	return names;
}

bool Session::resume(const char *name)
{
	const std::lock_guard<std::mutex> lock(logMutex);
	if (active() || !ownsLock)
		return false;

	const std::string savedName = name;
	if (!validName(savedName))
		return warn("The session name is invalid.");

	const auto folder = root / savedName;
	if (!isSavedSession(folder) || !openLogs(folder, true))
		return warn("Could not resume the saved session.");
	if (!saveName(activePath(), savedName))
	{
		timeline.close();
		messages.close();
		diagnostics.close();
		return warn("Could not save the resumed session state.");
	}
	begin(savedName, true);
	return true;
}

bool Session::deleteSaved(const char *name)
{
	const std::lock_guard<std::mutex> lock(logMutex);
	if (!ownsLock)
		return warn("The session directory is unavailable or is in use by another editor.");
	if (!validName(name))
		return warn("The session name is invalid.");
	const auto folder = root / name;
	if (!isSavedSession(folder))
		return warn("The selected session is no longer available.");

	std::error_code error;
	if (active())
	{
		if (fs::equivalent(folder, root / sessionName, error))
			return warn("Stop the recording before deleting this session.");
		if (error)
			return warn("Could not verify that the selected session is inactive.");
	}
	else if (fs::exists(activePath(), error))
	{
		std::string savedName;
		std::ifstream state(activePath(), std::ios::binary);
		if (!std::getline(state, savedName))
			return warn("Could not read the saved session state.");
		state.close();
		if (validName(savedName) && (savedName == name || fs::equivalent(folder, root / savedName, error)))
			fs::remove(activePath(), error);
	}
	if (error)
		return warn("Could not check or clear the saved session state.");

	fs::remove_all(folder, error);
	if (error)
		return warn("Could not delete all files in the selected session.");
	sessionWarning.clear();
	return true;
}

const std::string &Session::name()
{
	return sessionName;
}

const std::string &Session::warning()
{
	return sessionWarning;
}

bool Session::start(const char *name)
{
	const std::lock_guard<std::mutex> lock(logMutex);
	if (active() || !ownsLock)
		return false;
	if (!validName(name))
		return warn("Use 1-80 letters, digits, spaces, hyphens or underscores. Start with a letter or digit.");

	std::error_code error;
	const auto folder = root / name;
	if (fs::exists(activePath(), error) || error)
		return warn("A saved session could not be resumed. Its state must be resolved before starting another.");

	if (!fs::create_directory(folder, error))
	{
		if (!error || error == std::errc::file_exists)
			return warn("A session folder with this name already exists.");
		return warn("Could not create the session folder.");
	}

	if (openLogs(folder, false) && saveName(activePath(), name))
	{
		begin(name, false);
		return true;
	}

	timeline.close();
	messages.close();
	diagnostics.close();
	fs::remove(folder / "session.txt", error);
	fs::remove(folder / "messages.log", error);
	fs::remove(folder / "diagnostics.log", error);
	fs::remove(folder, error);
	return warn("Could not save the session state or open its logs.");
}

bool Session::stop()
{
	const std::lock_guard<std::mutex> lock(logMutex);
	if (!active())
		return false;

	std::error_code error;
	fs::remove(activePath(), error);
	if (error)
		return warn("Could not clear the saved session state.");

	sessionWarning.clear();
	recordLocked("session_stop");
	timeline.close();
	messages.close();
	diagnostics.close();
	recentDiagnostics.clear();
	sessionName.clear();
	return true;
}

void Session::editorExit()
{
	record("editor_exit");
}

void Session::input(const std::string &event)
{
	record("input", event);
}

void Session::input(const SDL_Event &event)
{
	if (!active() || event.type == SDL_MOUSEMOTION)
		return;

	std::ostringstream text;
	text.imbue(std::locale::classic());
	text << "sdl type=" << event.type << " ticks=" << event.common.timestamp;
	switch (event.type)
	{
	case SDL_KEYDOWN:
	case SDL_KEYUP:
		text << (event.type == SDL_KEYDOWN ? " key_down" : " key_up")
			<< " key=" << quote(SDL_GetKeyName(event.key.keysym.sym))
			<< " code=" << event.key.keysym.sym << " scan=" << event.key.keysym.scancode
			<< " mods=" << event.key.keysym.mod << " repeat=" << int(event.key.repeat);
		break;
	case SDL_TEXTINPUT:
		text << " text=" << quote(event.text.text);
		break;
	case SDL_TEXTEDITING:
		text << " composition=" << quote(event.edit.text) << " start=" << event.edit.start
			<< " length=" << event.edit.length;
		break;
#if SDL_VERSION_ATLEAST(2, 0, 22)
	case SDL_TEXTEDITING_EXT:
		if (event.editExt.text)
			text << " composition=" << quote(event.editExt.text) << " start="
				<< event.editExt.start << " length=" << event.editExt.length;
		break;
#endif
	case SDL_MOUSEBUTTONDOWN:
	case SDL_MOUSEBUTTONUP:
		text << (event.type == SDL_MOUSEBUTTONDOWN ? " mouse_down" : " mouse_up")
			<< " button=" << int(event.button.button) << " x=" << event.button.x
			<< " y=" << event.button.y << " clicks=" << int(event.button.clicks);
		break;
	case SDL_MOUSEWHEEL:
		text << " scroll x=" << event.wheel.x << " y=" << event.wheel.y
			<< " direction=" << event.wheel.direction;
#if SDL_VERSION_ATLEAST(2, 0, 18)
		text << " precise_x=" << event.wheel.preciseX << " precise_y=" << event.wheel.preciseY;
#endif
		break;
	case SDL_JOYAXISMOTION:
		text << " joystick_axis id=" << event.jaxis.which << " axis="
			<< int(event.jaxis.axis) << " value=" << event.jaxis.value;
		break;
	case SDL_JOYBUTTONDOWN:
	case SDL_JOYBUTTONUP:
		text << " joystick_button id=" << event.jbutton.which << " button="
			<< int(event.jbutton.button) << " state=" << int(event.jbutton.state);
		break;
	case SDL_JOYHATMOTION:
		text << " joystick_hat id=" << event.jhat.which << " hat="
			<< int(event.jhat.hat) << " value=" << int(event.jhat.value);
		break;
	case SDL_JOYBALLMOTION:
		text << " joystick_ball id=" << event.jball.which << " ball="
			<< int(event.jball.ball) << " dx=" << event.jball.xrel << " dy=" << event.jball.yrel;
		break;
	case SDL_CONTROLLERAXISMOTION:
		text << " controller_axis id=" << event.caxis.which << " axis="
			<< int(event.caxis.axis) << " value=" << event.caxis.value;
		break;
	case SDL_CONTROLLERBUTTONDOWN:
	case SDL_CONTROLLERBUTTONUP:
		text << " controller_button id=" << event.cbutton.which << " button="
			<< int(event.cbutton.button) << " state=" << int(event.cbutton.state);
		break;
#if SDL_VERSION_ATLEAST(2, 0, 14)
	case SDL_CONTROLLERTOUCHPADDOWN:
	case SDL_CONTROLLERTOUCHPADMOTION:
	case SDL_CONTROLLERTOUCHPADUP:
		text << " controller_touch id=" << event.ctouchpad.which
			<< " pad=" << event.ctouchpad.touchpad << " finger=" << event.ctouchpad.finger
			<< " x=" << event.ctouchpad.x << " y=" << event.ctouchpad.y
			<< " pressure=" << event.ctouchpad.pressure;
		break;
	case SDL_CONTROLLERSENSORUPDATE:
		text << " controller_sensor id=" << event.csensor.which
			<< " sensor=" << event.csensor.sensor << " data=" << event.csensor.data[0]
			<< ',' << event.csensor.data[1] << ',' << event.csensor.data[2];
		break;
#endif
	case SDL_FINGERDOWN:
	case SDL_FINGERUP:
	case SDL_FINGERMOTION:
		text << " touch id=" << event.tfinger.touchId << " finger=" << event.tfinger.fingerId
			<< " x=" << event.tfinger.x << " y=" << event.tfinger.y
			<< " dx=" << event.tfinger.dx << " dy=" << event.tfinger.dy
			<< " pressure=" << event.tfinger.pressure;
		break;
	case SDL_DROPFILE:
	case SDL_DROPTEXT:
		if (event.drop.file)
			text << " drop=" << quote(event.drop.file);
		break;
	case SDL_WINDOWEVENT:
		text << " window event=" << int(event.window.event) << " data1=" << event.window.data1
			<< " data2=" << event.window.data2;
		break;
	}
	input(text.str());
}

void Session::sampleMousePosition()
{
	if (!active())
		return;

	const auto now = Clock::now();
	if (now < nextMousePosition)
		return;
	nextMousePosition = now + mousePositionInterval;

	int x, y;
	getMousePosition(x, y);
	if (x == lastMouseX && y == lastMouseY)
		return;
	lastMouseX = x;
	lastMouseY = y;

#ifdef USE_GLFW
	const char *backend = "glfw";
#else
	const char *backend = "sdl";
#endif
	input(std::string(backend) + " mouse_position x=" + std::to_string(x) + " y=" + std::to_string(y));
}

void Session::message(const char *text)
{
	if (active() && text && text[0])
		record("message", quote(text), true);
}

void Session::note(const char *text)
{
	record("note", quote(text));
}

bool Session::captureDue()
{
	return active() && Clock::now() >= nextCapture;
}

void Session::capture(const unsigned char *pixels, int width, int height, const int *region)
{
	const std::lock_guard<std::mutex> lock(logMutex);
	if (!active())
		return;

	const auto now = Clock::now();
	if (now >= nextCapture)
		nextCapture = now + captureInterval - (now - nextCapture) % captureInterval;

	const auto folder = root / sessionName;
	std::string filename;
	std::error_code error;
	do
	{
		std::ostringstream name;
		name.imbue(std::locale::classic());
		name << "screen-" << std::setw(12) << std::setfill('0') << sequence + 1 << ".png";
		filename = name.str();
		if (!fs::exists(folder / filename, error))
			break;
		++sequence;
	}
	while (!error);

	const auto temporary = folder / ".screen.tmp";
	bool saved = !error && WriteTrueColorPng(temporary, pixels, width, height, width * 3);
	if (saved)
	{
		fs::rename(temporary, folder / filename, error);
		saved = !error;
	}
	if (!saved)
	{
		fs::remove(temporary, error);
		warn("Could not write a session screenshot.");
		recordLocked("message", quote(sessionWarning), true);
	}

	std::ostringstream detail;
	detail.imbue(std::locale::classic());
	detail << "width=" << width << " height=" << height;
	if (saved)
	{
		detail << " file=" << quote(filename);
		recordLocked("screen", detail.str());
	}
	if (region)
	{
		detail << " x0=" << region[0] << " y0=" << region[1]
			<< " x1=" << region[2] << " y1=" << region[3] << " origin=top_left";
		recordLocked("region", detail.str());
	}
}
