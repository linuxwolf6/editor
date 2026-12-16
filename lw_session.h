#ifndef LW_SESSION_H
#define LW_SESSION_H

#include <SDL.h>
#include <filesystem>
#include <string>
#include <vector>

namespace lwlib
{
namespace Session
{
	void init(const std::filesystem::path &dataPath, int argc, char *argv[]);
	bool active();
	std::string rememberedName();
	void rememberName(const char *name);
	std::vector<std::string> savedNames();
	bool resume(const char *name);
	bool deleteSaved(const char *name);
	const std::string &name();
	const std::string &warning();
	bool start(const char *name);
	bool stop();
	void editorExit();

	void input(const SDL_Event &event);
	void input(const std::string &event);
	void sampleMousePosition();
	void message(const char *text);
	void note(const char *text);

	bool captureDue();
	void capture(const unsigned char *pixels, int width, int height,
		const int *region = nullptr);
}
}

#endif
