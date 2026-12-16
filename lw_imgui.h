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
** Dear ImGui integration. Uses SDL2/OpenGL by default, or GLFW/OpenGL
** when USE_GLFW is defined.
*************************************************************************/

#ifndef LW_IMGUI_H
#define LW_IMGUI_H

#include <SDL.h>

#ifdef USE_GLFW
typedef struct GLFWwindow GLFWwindow;
#endif

struct ImVec2;

namespace lwlib
{
	class Command;
	namespace Imgui
	{
		enum class ToolLayout
		{
			Floating,
			RightSidebar,
			LeftSidebar,
			Max
		};

		enum class ToolPanel
		{
			MapTools,
			Picker,
			Edit
		};

		constexpr int FontSizeMinPercent = 75;
		constexpr int FontSizeMaxPercent = 150;
		constexpr int FontSizeDefaultPercent = 100;

		bool isEnabled();

		// Show the current bindings when the preceding UI item is hovered.
		void commandTooltip(const Command &command);

		// Draw status text in the reserved strip at the bottom of the window.
		float statusBarHeight(const char *text);
		void drawStatusBar(const char *text);

		// Set first-use geometry and resilient size limits for a resizable tool panel.
		void setNextToolWindowGeometry(const ImVec2 &position, const ImVec2 &initialSize,
			const ImVec2 &minimumSize, const ImVec2 &minimumMaxSize);
		void setNextToolWindowGeometryFromRight(float rightMargin, float y,
			const ImVec2 &initialSize, const ImVec2 &minimumSize,
			const ImVec2 &minimumMaxSize);
		ToolLayout toolLayout();
		bool toolPanelsDocked();
		float reservedToolPanelWidth();
		float mapViewOriginX();
		int toolPanelWindowFlags(ToolPanel panel);
		bool toolPanelFloating(ToolPanel panel);
	void drawToolPanelFloatingControl(ToolPanel panel);
	void pushToolPanelContentInset(ToolPanel panel);
	void popToolPanelContentInset();
		void setEditToolPanelVisible(bool visible);
		void setPickerToolPanelVisible(bool visible);
		void setNextFloatingToolPanelGeometry(ToolPanel panel);
		bool initialEditToolPanelVisible();
		bool initialPickerToolPanelVisible();
		void setNextToolPanelGeometry(ToolPanel panel);
		void drawToolLayoutControl();
		void drawToolPanelDivider();

		// Query after newFrame() and before forwarding input to the editor.
		bool wantsCaptureMouse();
		bool wantsCaptureKeyboard();

		// Let the platform backend manage cursor visibility and shape.
		void setMouseCursorChanges(bool enabled);

		// Requires a current GL context.
#ifdef USE_GLFW
		void init(GLFWwindow *window);
#else
		void init(SDL_Window *window, SDL_GLContext context);
#endif

		// Forward SDL events to the SDL2 platform backend before newFrame().
		void processEvent(const SDL_Event *event);

		void shutdown();

		// Begin a new imgui frame; call after event polling.
		void newFrame(int &fontSizePercent);

#ifdef USE_IMGUI
		void drawFontSizeControl(int &fontSizePercent);
#endif

		// Build the editor's imgui UI; call between newFrame and render.
		void drawUi();
		void drawSessionButton();
		void drawSessionWindow(bool canHighlightRegion = true);
		void drawMessages(const char *const *messages, int count, float reservedBottom);

		// Render imgui draw data; call before buffer swap.
		void render();
	}
}

#endif
