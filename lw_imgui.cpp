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

#include "lw_imgui.h"
#include "lw_command.h"

#ifdef USE_IMGUI
#define LW_IMGUI_ACTIVE 1
#else
#define LW_IMGUI_ACTIVE 0
#endif

#if LW_IMGUI_ACTIVE
#include <imgui.h>
#include <cstring>
#ifdef USE_GLFW
#include <imgui_impl_glfw.h>
#else
#include <imgui_impl_sdl2.h>
#endif
#include <imgui_impl_opengl3.h>
#endif

using namespace lwlib;

#if LW_IMGUI_ACTIVE

bool Imgui::isEnabled()
{
	return true;
}

void Imgui::commandTooltip(const Command &command)
{
	if (ImGui::IsItemHovered(ImGuiHoveredFlags_ForTooltip))
	{
		ImGui::SetTooltip("%s", command.inputHint().c_str());
	}
}

float Imgui::statusBarHeight(const char *text)
{
	if (text == nullptr)
	{
		text = "";
	}

	const float lineHeight = ImGui::GetTextLineHeightWithSpacing();
	const float paddingY = 4.0f;
	int lineCount = 0;
	for (const char *p = text; *p != '\0'; ++p)
	{
		if (*p == '\n')
		{
			lineCount++;
		}
	}
	if (text[0] != '\0' && text[strlen(text) - 1] != '\n')
	{
		lineCount++;
	}

	const int reservedLineCount = (lineCount > 3) ? lineCount : 3;
	return reservedLineCount * lineHeight + 2.0f * paddingY + 2.0f;
}

void Imgui::drawStatusBar(const char *text)
{
	if (text == nullptr)
	{
		text = "";
	}

	const ImGuiIO &io = ImGui::GetIO();
	const float paddingY = 4.0f;
	const float height = statusBarHeight(text);

	ImGui::SetNextWindowPos(ImVec2(0.0f, io.DisplaySize.y - height), ImGuiCond_Always);
	ImGui::SetNextWindowSize(ImVec2(io.DisplaySize.x, height), ImGuiCond_Always);
	ImGui::SetNextWindowBgAlpha(0.92f);
	ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(10.0f, paddingY));
	const ImGuiWindowFlags flags = ImGuiWindowFlags_NoDecoration |
		ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoSavedSettings |
		ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoNav |
		ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoScrollbar;
	if (ImGui::Begin("##StatusBar", nullptr, flags) && text[0] != '\0')
	{
		ImGui::TextUnformatted(text);
	}
	ImGui::End();
	ImGui::PopStyleVar();
}

void Imgui::setNextToolWindowGeometry(const ImVec2 &position, const ImVec2 &initialSize,
	const ImVec2 &minimumSize, const ImVec2 &minimumMaxSize)
{
	const ImVec2 displaySize = ImGui::GetIO().DisplaySize;
	const ImVec2 maxSize(lwlib_MAX(minimumMaxSize.x, displaySize.x),
		lwlib_MAX(minimumMaxSize.y, displaySize.y));
	ImGui::SetNextWindowPos(position, ImGuiCond_FirstUseEver);
	ImGui::SetNextWindowSize(initialSize, ImGuiCond_FirstUseEver);
	ImGui::SetNextWindowSizeConstraints(minimumSize, maxSize);
}

void Imgui::setNextToolWindowGeometryFromRight(float rightMargin, float y,
	const ImVec2 &initialSize, const ImVec2 &minimumSize, const ImVec2 &minimumMaxSize)
{
	const ImVec2 displaySize = ImGui::GetIO().DisplaySize;
	const float safeDisplayWidth = lwlib_MAX(minimumMaxSize.x, displaySize.x);
	setNextToolWindowGeometry(ImVec2(safeDisplayWidth - rightMargin, y), initialSize,
		minimumSize, minimumMaxSize);
}

bool Imgui::wantsCaptureMouse()
{
	return ImGui::GetIO().WantCaptureMouse;
}

bool Imgui::wantsCaptureKeyboard()
{
	return ImGui::GetIO().WantCaptureKeyboard;
}

void Imgui::setMouseCursorChanges(bool enabled)
{
	ImGuiIO &io = ImGui::GetIO();
	if (enabled)
	{
		io.ConfigFlags &= ~ImGuiConfigFlags_NoMouseCursorChange;
	}
	else
	{
		io.ConfigFlags |= ImGuiConfigFlags_NoMouseCursorChange;
	}
}

#ifdef USE_GLFW
void Imgui::init(GLFWwindow *window)
#else
void Imgui::init(SDL_Window *window, SDL_GLContext context)
#endif
{
	IMGUI_CHECKVERSION();
	ImGui::CreateContext();
	ImGui::StyleColorsDark();
	ImGui::GetIO().Fonts->AddFontDefaultVector();

#ifdef USE_GLFW
	// Chain to callbacks already installed on the window.
	ImGui_ImplGlfw_InitForOpenGL(window, true);
#else
	ImGui_ImplSDL2_InitForOpenGL(window, context);
#endif
	ImGui_ImplOpenGL3_Init(nullptr);
}

void Imgui::shutdown()
{
	ImGui_ImplOpenGL3_Shutdown();
#ifdef USE_GLFW
	ImGui_ImplGlfw_Shutdown();
#else
	ImGui_ImplSDL2_Shutdown();
#endif
	ImGui::DestroyContext();
}

void Imgui::newFrame(int fontSizePercent)
{
	ImGui_ImplOpenGL3_NewFrame();
#ifdef USE_GLFW
	ImGui_ImplGlfw_NewFrame();
#else
	ImGui_ImplSDL2_NewFrame();
#endif
	ImGui::GetStyle().FontScaleMain = fontSizePercent / 100.0f;
	ImGui::NewFrame();
}

void Imgui::drawFontSizeControl(int &fontSizePercent)
{
	ImGui::SliderInt("Font size", &fontSizePercent, FontSizeMinPercent, FontSizeMaxPercent, "%d%%",
		ImGuiSliderFlags_AlwaysClamp);
}

void Imgui::processEvent(const SDL_Event *event)
{
#ifndef USE_GLFW
	ImGui_ImplSDL2_ProcessEvent(event);
#else
	(void)event;
#endif
}

void Imgui::drawUi()
{
}

void Imgui::render()
{
	ImGui::Render();
	ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}

#else

bool Imgui::isEnabled()
{
	return false;
}

void Imgui::commandTooltip(const Command &command)
{
	(void)command;
}

float Imgui::statusBarHeight(const char *)
{
	return 0.0f;
}

void Imgui::drawStatusBar(const char *)
{
}

void Imgui::setNextToolWindowGeometry(const ImVec2 &, const ImVec2 &, const ImVec2 &,
	const ImVec2 &)
{
}

void Imgui::setNextToolWindowGeometryFromRight(float, float, const ImVec2 &, const ImVec2 &,
	const ImVec2 &)
{
}

bool Imgui::wantsCaptureMouse()
{
	return false;
}

bool Imgui::wantsCaptureKeyboard()
{
	return false;
}

void Imgui::setMouseCursorChanges(bool enabled)
{
	(void)enabled;
}

#ifdef USE_GLFW
void Imgui::init(GLFWwindow *window)
#else
void Imgui::init(SDL_Window *window, SDL_GLContext context)
#endif
{
}

void Imgui::processEvent(const SDL_Event *event)
{
	(void)event;
}

void Imgui::shutdown()
{
}

void Imgui::newFrame(int)
{
}

void Imgui::drawUi()
{
}

void Imgui::render()
{
}

#endif
