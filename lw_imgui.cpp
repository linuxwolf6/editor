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

#if defined(USE_IMGUI) && defined(USE_GLFW)
#define LW_IMGUI_ACTIVE 1
#else
#define LW_IMGUI_ACTIVE 0
#endif

#if LW_IMGUI_ACTIVE
#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>
#endif

using namespace lwlib;

#if LW_IMGUI_ACTIVE

bool Imgui::isEnabled()
{
	return true;
}

bool Imgui::wantsCaptureMouse()
{
	return ImGui::GetIO().WantCaptureMouse;
}

bool Imgui::wantsCaptureKeyboard()
{
	return ImGui::GetIO().WantCaptureKeyboard;
}

void Imgui::init(GLFWwindow *window)
{
	IMGUI_CHECKVERSION();
	ImGui::CreateContext();
	ImGui::StyleColorsDark();

	// install_callbacks=true: ImGui chains to callbacks already installed on
	// the window, keeping the editor's event queue populated as well.
	ImGui_ImplGlfw_InitForOpenGL(window, true);
	ImGui_ImplOpenGL3_Init(nullptr);
}

void Imgui::shutdown()
{
	ImGui_ImplOpenGL3_Shutdown();
	ImGui_ImplGlfw_Shutdown();
	ImGui::DestroyContext();
}

void Imgui::newFrame()
{
	ImGui_ImplOpenGL3_NewFrame();
	ImGui_ImplGlfw_NewFrame();
	ImGui::NewFrame();
}

void Imgui::drawUi()
{
	static bool showDemoWindow = false;

	ImGui::SetNextWindowPos(ImVec2(10, 10), ImGuiCond_FirstUseEver);
	ImGui::Begin("Editor##imgui");
	ImGui::Text("Dear ImGui is active");
	ImGui::Text("%.1f FPS (%.2f ms)", ImGui::GetIO().Framerate,
		1000.0f / ImGui::GetIO().Framerate);
	ImGui::Checkbox("Show imgui demo window", &showDemoWindow);
	ImGui::End();

	if (showDemoWindow)
	{
		ImGui::ShowDemoWindow(&showDemoWindow);
	}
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

bool Imgui::wantsCaptureMouse()
{
	return false;
}

bool Imgui::wantsCaptureKeyboard()
{
	return false;
}

void Imgui::init(GLFWwindow *window)
{
}

void Imgui::shutdown()
{
}

void Imgui::newFrame()
{
}

void Imgui::drawUi()
{
}

void Imgui::render()
{
}

#endif
