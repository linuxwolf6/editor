/*************************************************************************
** Wolf3D Legacy
** Copyright (C) 2012 by LinuxWolf - Team RayCAST
**
** This program is free software; you can redistribute it and/or
** modify it under the terms of the GNU General Public License
** as published by the Free Software Foundation; either version 2
** of the License, or (at your option) any later version.
**
** This program is distributed in the hope that it will be useful,
** but WITHOUT ANY WARRANTY; without even the implied warranty of
** MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
** GNU General Public License for more details.
**************************************************************************
** LinuxWolf Library for Wolf3D Legacy
*************************************************************************/

#include <stdlib.h>
#include <stdio.h>
#include <queue>
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include "sdl_compat.h"
#include "lw_glfw.h"
#include "lw_imgui.h"
#include "lw_session.h"

using namespace lwlib;

namespace lwlib
{
	namespace Glfw
	{
		GLFWwindow* window;
		std::queue<SDL_Event> sdlEventFifo;
		//int sdlButtons = 0;

		static void error_callback(int error, const char* description);

		static void key_callback(GLFWwindow* window, int key, int scancode, int action, int mods);

		static void cursor_enter_callback(GLFWwindow* window, int entered);

		static void window_focus_callback(GLFWwindow* window, int focused);

		//static void mousebutton_callback(GLFWwindow* window, int button, int action, int mods);

		static const int keyToSdlKeyMap[][2] =
		{
			{ GLFW_KEY_SPACE, SDLK_SPACE },
			{ GLFW_KEY_APOSTROPHE, SDLK_UNKNOWN },
			{ GLFW_KEY_GRAVE_ACCENT, SDLK_BACKQUOTE },
			{ GLFW_KEY_COMMA, SDLK_COMMA },
			{ GLFW_KEY_MINUS, SDLK_MINUS },
			{ GLFW_KEY_PERIOD, SDLK_PERIOD },
			{ GLFW_KEY_SLASH, SDLK_SLASH },
			{ GLFW_KEY_0, SDLK_0 },
			{ GLFW_KEY_1, SDLK_1 },
			{ GLFW_KEY_2, SDLK_2 },
			{ GLFW_KEY_3, SDLK_3 },
			{ GLFW_KEY_4, SDLK_4 },
			{ GLFW_KEY_5, SDLK_5 },
			{ GLFW_KEY_6, SDLK_6 },
			{ GLFW_KEY_7, SDLK_7 },
			{ GLFW_KEY_8, SDLK_8 },
			{ GLFW_KEY_9, SDLK_9 },
			{ GLFW_KEY_SEMICOLON, SDLK_SEMICOLON },
			{ GLFW_KEY_EQUAL, SDLK_EQUALS },
			{ GLFW_KEY_A, SDLK_a },
			{ GLFW_KEY_B, SDLK_b },
			{ GLFW_KEY_C, SDLK_c },
			{ GLFW_KEY_D, SDLK_d },
			{ GLFW_KEY_E, SDLK_e },
			{ GLFW_KEY_F, SDLK_f },
			{ GLFW_KEY_G, SDLK_g },
			{ GLFW_KEY_H, SDLK_h },
			{ GLFW_KEY_I, SDLK_i },
			{ GLFW_KEY_J, SDLK_j },
			{ GLFW_KEY_K, SDLK_k },
			{ GLFW_KEY_L, SDLK_l },
			{ GLFW_KEY_M, SDLK_m },
			{ GLFW_KEY_N, SDLK_n },
			{ GLFW_KEY_O, SDLK_o },
			{ GLFW_KEY_P, SDLK_p },
			{ GLFW_KEY_Q, SDLK_q },
			{ GLFW_KEY_R, SDLK_r },
			{ GLFW_KEY_S, SDLK_s },
			{ GLFW_KEY_T, SDLK_t },
			{ GLFW_KEY_U, SDLK_u },
			{ GLFW_KEY_V, SDLK_v },
			{ GLFW_KEY_W, SDLK_w },
			{ GLFW_KEY_X, SDLK_x },
			{ GLFW_KEY_Y, SDLK_y },
			{ GLFW_KEY_Z, SDLK_z },
			{ GLFW_KEY_LEFT_BRACKET, SDLK_LEFTBRACKET },
			{ GLFW_KEY_BACKSLASH, SDLK_BACKSLASH },
			{ GLFW_KEY_RIGHT_BRACKET, SDLK_RIGHTBRACKET },
			{ GLFW_KEY_ESCAPE, SDLK_ESCAPE },
			{ GLFW_KEY_ENTER, SDLK_RETURN },
			{ GLFW_KEY_TAB, SDLK_TAB },
			{ GLFW_KEY_BACKSPACE, SDLK_BACKSPACE },
			{ GLFW_KEY_INSERT, SDLK_INSERT },
			{ GLFW_KEY_DELETE, SDLK_DELETE },
			{ GLFW_KEY_RIGHT, SDLK_RIGHT },
			{ GLFW_KEY_LEFT, SDLK_LEFT },
			{ GLFW_KEY_DOWN, SDLK_DOWN },
			{ GLFW_KEY_UP, SDLK_UP },
			{ GLFW_KEY_PAGE_UP, SDLK_PAGEUP },
			{ GLFW_KEY_PAGE_DOWN, SDLK_PAGEDOWN },
			{ GLFW_KEY_HOME, SDLK_HOME },
			{ GLFW_KEY_END, SDLK_END },
			{ GLFW_KEY_CAPS_LOCK, SDLK_CAPSLOCK },
			{ GLFW_KEY_SCROLL_LOCK, SDLK_SCROLLOCK },
			{ GLFW_KEY_NUM_LOCK, SDLK_NUMLOCK },
			{ GLFW_KEY_PRINT_SCREEN, SDLK_PRINT },
			{ GLFW_KEY_PAUSE, SDLK_PAUSE },
			{ GLFW_KEY_F1, SDLK_F1 },
			{ GLFW_KEY_F2, SDLK_F2 },
			{ GLFW_KEY_F3, SDLK_F3 },
			{ GLFW_KEY_F4, SDLK_F4 },
			{ GLFW_KEY_F5, SDLK_F5 },
			{ GLFW_KEY_F6, SDLK_F6 },
			{ GLFW_KEY_F7, SDLK_F7 },
			{ GLFW_KEY_F8, SDLK_F8 },
			{ GLFW_KEY_F9, SDLK_F9 },
			{ GLFW_KEY_F10, SDLK_F10 },
			{ GLFW_KEY_F11, SDLK_F11 },
			{ GLFW_KEY_F12, SDLK_F12 },
			{ GLFW_KEY_F13, SDLK_F13 },
			{ GLFW_KEY_F14, SDLK_F14 },
			{ GLFW_KEY_F15, SDLK_F15 },
			{ GLFW_KEY_KP_0, SDLK_KP0 },
			{ GLFW_KEY_KP_1, SDLK_KP1 },
			{ GLFW_KEY_KP_2, SDLK_KP2 },
			{ GLFW_KEY_KP_3, SDLK_KP3 },
			{ GLFW_KEY_KP_4, SDLK_KP4 },
			{ GLFW_KEY_KP_5, SDLK_KP5 },
			{ GLFW_KEY_KP_6, SDLK_KP6 },
			{ GLFW_KEY_KP_7, SDLK_KP7 },
			{ GLFW_KEY_KP_8, SDLK_KP8 },
			{ GLFW_KEY_KP_9, SDLK_KP9 },
			{ GLFW_KEY_KP_DECIMAL, SDLK_KP_PERIOD },
			{ GLFW_KEY_KP_DIVIDE, SDLK_KP_DIVIDE },
			{ GLFW_KEY_KP_MULTIPLY, SDLK_KP_MULTIPLY },
			{ GLFW_KEY_KP_SUBTRACT, SDLK_KP_MINUS },
			{ GLFW_KEY_KP_ADD, SDLK_KP_PLUS },
			{ GLFW_KEY_KP_ENTER, SDLK_KP_ENTER },
			{ GLFW_KEY_KP_EQUAL, SDLK_KP_EQUALS },
			{ GLFW_KEY_LEFT_SHIFT, SDLK_LSHIFT },
			{ GLFW_KEY_LEFT_CONTROL, SDLK_LCTRL },
			{ GLFW_KEY_LEFT_ALT, SDLK_LALT },
			{ GLFW_KEY_LEFT_SUPER, SDLK_LSUPER },
			{ GLFW_KEY_RIGHT_SHIFT, SDLK_RSHIFT },
			{ GLFW_KEY_RIGHT_CONTROL, SDLK_RCTRL },
			{ GLFW_KEY_RIGHT_ALT, SDLK_RALT },
			{ GLFW_KEY_RIGHT_SUPER, SDLK_RSUPER },
			{ GLFW_KEY_MENU, SDLK_UNKNOWN },
			{ GLFW_KEY_UNKNOWN, SDLK_UNKNOWN },
		};
	}
}

static void Glfw::error_callback(int error, const char* description)
{
	SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "GLFW error %d: %s", error, description);
}

static void Glfw::key_callback(GLFWwindow* window, int key, int scancode, int action, int mods)
{
	if (Session::active())
	{
		char text[160];
		snprintf(text, sizeof(text), "glfw key=%d scan=%d action=%d mods=%d",
			key, scancode, action, mods);
		Session::input(text);
	}

	if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS &&
		(!Session::active() || !Imgui::wantsCaptureKeyboard()))
		glfwSetWindowShouldClose(window, 1);

	SDLKey sdlSym = SDLK_UNKNOWN;
	
	for (int i = 0; keyToSdlKeyMap[i][0] != GLFW_KEY_UNKNOWN; i++)
	{
		if (keyToSdlKeyMap[i][0] == key)
		{
			sdlSym = (SDLKey)keyToSdlKeyMap[i][1];
			break;
		}
	}

	if (sdlSym != SDLK_UNKNOWN &&
		(action == GLFW_PRESS || action == GLFW_RELEASE))
	{
		SDL_Event sdlEvent;
		memset(&sdlEvent, 0, sizeof(sdlEvent));
		sdlEvent.key.type = (action == GLFW_PRESS ? SDL_KEYDOWN : SDL_KEYUP);
		sdlEvent.key.state = (action == GLFW_PRESS ? SDL_PRESSED : SDL_RELEASED);
		sdlEvent.key.keysym.scancode = SDL_GetScancodeFromKey(sdlSym);
		sdlEvent.key.keysym.sym = sdlSym;
		sdlEvent.key.keysym.mod = KMOD_NONE;

		sdlEventFifo.push(sdlEvent);
	}
}

// ImGui chains the callbacks registered before Imgui::init().
static void cursor_pos_callback(GLFWwindow *, double x, double y)
{
	if (Session::active())
	{
		char text[128];
		snprintf(text, sizeof(text), "glfw mouse_move x=%.17g y=%.17g", x, y);
		Session::input(text);
	}
}

static void mousebutton_callback(GLFWwindow *window, int button, int action, int mods)
{
	if (Session::active())
	{
		double x, y;
		glfwGetCursorPos(window, &x, &y);
		char text[160];
		snprintf(text, sizeof(text), "glfw mouse_button=%d action=%d mods=%d x=%.17g y=%.17g",
			button, action, mods, x, y);
		Session::input(text);
	}
}

static void scroll_callback(GLFWwindow *, double x, double y)
{
	if (Session::active())
	{
		char text[128];
		snprintf(text, sizeof(text), "glfw scroll x=%.17g y=%.17g", x, y);
		Session::input(text);
	}
}

static void char_callback(GLFWwindow *, unsigned int codepoint)
{
	if (Session::active())
	{
		char text[64];
		snprintf(text, sizeof(text), "glfw text codepoint=U+%04X", codepoint);
		Session::input(text);
	}
}

static void Glfw::cursor_enter_callback(GLFWwindow* window, int entered)
{
	Session::input(entered ? "glfw cursor_enter" : "glfw cursor_leave");
	SDL_Event sdlEvent;
	memset(&sdlEvent, 0, sizeof(sdlEvent));
	sdlEvent.type = SDL_WINDOWEVENT;
	sdlEvent.window.event = entered ? SDL_WINDOWEVENT_ENTER : SDL_WINDOWEVENT_LEAVE;

	sdlEventFifo.push(sdlEvent);
}

static void Glfw::window_focus_callback(GLFWwindow* window, int focused)
{
	Session::input(focused ? "glfw focus_gain" : "glfw focus_loss");
	SDL_Event sdlEvent;
	memset(&sdlEvent, 0, sizeof(sdlEvent));
	sdlEvent.type = SDL_WINDOWEVENT;
	sdlEvent.window.event = focused ? SDL_WINDOWEVENT_FOCUS_GAINED : SDL_WINDOWEVENT_FOCUS_LOST;
	sdlEventFifo.push(sdlEvent);
}

void Glfw::createWindow(int w, int h)
{
	glfwSetErrorCallback(error_callback);

	if (!glfwInit())
		exit(EXIT_FAILURE);

	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 2);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 0);
	glfwWindowHint(GLFW_RESIZABLE, GLFW_TRUE);

	window = glfwCreateWindow(w, h, "Eisen Edit", NULL, NULL);
	if (!window)
	{
		glfwTerminate();
		exit(EXIT_FAILURE);
	}

	glfwSetKeyCallback(window, key_callback);
	glfwSetCursorEnterCallback(window, cursor_enter_callback);
	glfwSetWindowFocusCallback(window, window_focus_callback);
	glfwSetMouseButtonCallback(window, mousebutton_callback);
	glfwSetCursorPosCallback(window, cursor_pos_callback);
	glfwSetScrollCallback(window, scroll_callback);
	glfwSetCharCallback(window, char_callback);

	glfwMakeContextCurrent(window);
	gladLoadGLLoader((GLADloadproc) glfwGetProcAddress);
	glfwSwapInterval(1);

	Imgui::init(window);
}

void Glfw::destroyWindow(void)
{
	Imgui::shutdown();

	glfwDestroyWindow(window);

	glfwTerminate();
}

void Glfw::swapBuffers(void)
{
	glfwSwapBuffers(window);
}

void Glfw::pollEvents(void)
{
	glfwPollEvents();
}

bool Glfw::nextEvent(SDL_Event &sdlEvent)
{
	if (!sdlEventFifo.empty())
	{
		sdlEvent = sdlEventFifo.front();
		sdlEventFifo.pop();
		return true;
	}

	return false;
}

void Glfw::getCursorPos(int &x, int &y)
{
	double xpos, ypos;
	glfwGetCursorPos(window, &xpos, &ypos);
	x = (int)xpos;
	y = (int)ypos;
}

void Glfw::getWindowSize(int &width, int &height)
{
	glfwGetWindowSize(window, &width, &height);
}

void Glfw::setCursorPos(int x, int y)
{
	glfwSetCursorPos(window, x, y);
}

void Glfw::disableCursor(void)
{
	glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
}

void Glfw::enableCursor(void)
{
	glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
}

int Glfw::getMouseButtons(void)
{
	int sdlButtons=0;
	int state;
	
	state = glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT);
	if (state == GLFW_PRESS)
		sdlButtons |= SDL_BUTTON(SDL_BUTTON_LEFT);

	state = glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_RIGHT);
	if (state == GLFW_PRESS)
		sdlButtons |= SDL_BUTTON(SDL_BUTTON_RIGHT);

	state = glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_MIDDLE);
	if (state == GLFW_PRESS)
		sdlButtons |= SDL_BUTTON(SDL_BUTTON_MIDDLE);
	
	return sdlButtons;
}
