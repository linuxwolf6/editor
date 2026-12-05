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
**
** Dear ImGui integration. Only active when both USE_IMGUI and USE_GLFW
** are defined; otherwise all functions are no-op stubs.
*************************************************************************/

#ifndef LW_IMGUI_H
#define LW_IMGUI_H

typedef struct GLFWwindow GLFWwindow;

namespace lwlib
{
	namespace Imgui
	{
		bool isEnabled();

		// Query after newFrame() and before forwarding input to the editor.
		bool wantsCaptureMouse();
		bool wantsCaptureKeyboard();

		// Requires a current GL context; installs imgui's GLFW callbacks
		// which chain to any previously installed callbacks.
		void init(GLFWwindow *window);

		void shutdown();

		// Begin a new imgui frame; call after event polling.
		void newFrame();

		// Build the editor's imgui UI; call between newFrame and render.
		void drawUi();

		// Render imgui draw data; call before buffer swap.
		void render();
	}
}

#endif
