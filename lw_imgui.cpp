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
#include "lw_session.h"

#ifdef USE_IMGUI
#define LW_IMGUI_ACTIVE 1
#else
#define LW_IMGUI_ACTIVE 0
#endif

#if LW_IMGUI_ACTIVE
#include <imgui.h>
#include <imgui_internal.h>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <cstdio>
#include <filesystem>
#include <string>
#include <vector>
#ifdef USE_GLFW
#include <glad/glad.h>
#include <imgui_impl_glfw.h>
#else
#include <GL/gl.h>
#include <imgui_impl_sdl2.h>
#endif
#include <imgui_impl_opengl3.h>
#endif

using namespace lwlib;

#if LW_IMGUI_ACTIVE

static Imgui::ToolLayout g_toolLayout = Imgui::ToolLayout::Floating;
static float g_toolPanelWidth = 360.0f;
static float g_toolPanelHeightWeights[] = {0.34f, 0.38f, 0.28f};
static bool g_pickerPanelVisible = true;
static bool g_toolPanelFloating[] = {false, false, false};
static bool g_toolPanelFloatingPositionPending[] = {false, false, false};
static bool g_editPanelVisible = false;
static int g_toolPanelSettingsEntry;
static int g_fontSizeSettingsEntry;
static int g_fontSizePercent = Imgui::FontSizeDefaultPercent;
static bool g_fontSizePercentHasSavedValue;
static bool g_fontSizePercentApplied;
static std::string g_iniFilename;

static void *ToolPanelSettingsReadOpen(ImGuiContext *, ImGuiSettingsHandler *, const char *name)
{
	if (strcmp(name, "ToolPanels") == 0)
		return &g_toolPanelSettingsEntry;
	if (strcmp(name, "FontSize") == 0)
		return &g_fontSizeSettingsEntry;
	return nullptr;
}

static void ToolPanelSettingsReadLine(ImGuiContext *, ImGuiSettingsHandler *, void *entry,
	const char *line)
{
	int layout;
	float width;
	int fontSizePercent;
	int panelVisible;
	int panelFloating;
	float panelHeight;
	if (entry == &g_fontSizeSettingsEntry &&
		sscanf(line, "Percent=%d", &fontSizePercent) == 1 &&
		fontSizePercent >= Imgui::FontSizeMinPercent &&
		fontSizePercent <= Imgui::FontSizeMaxPercent)
	{
		g_fontSizePercent = fontSizePercent;
		g_fontSizePercentHasSavedValue = true;
	}
	else if (entry == &g_toolPanelSettingsEntry &&
		sscanf(line, "MapToolsFloating=%d", &panelFloating) == 1 &&
		(panelFloating == 0 || panelFloating == 1))
		g_toolPanelFloating[static_cast<int>(Imgui::ToolPanel::MapTools)] =
			panelFloating != 0;
	else if (entry == &g_toolPanelSettingsEntry &&
		sscanf(line, "PickerFloating=%d", &panelFloating) == 1 &&
		(panelFloating == 0 || panelFloating == 1))
		g_toolPanelFloating[static_cast<int>(Imgui::ToolPanel::Picker)] =
			panelFloating != 0;
	else if (entry == &g_toolPanelSettingsEntry &&
		sscanf(line, "EditFloating=%d", &panelFloating) == 1 &&
		(panelFloating == 0 || panelFloating == 1))
		g_toolPanelFloating[static_cast<int>(Imgui::ToolPanel::Edit)] =
			panelFloating != 0;
	else if (entry == &g_toolPanelSettingsEntry &&
		sscanf(line, "PickerVisible=%d", &panelVisible) == 1 &&
		(panelVisible == 0 || panelVisible == 1))
		g_pickerPanelVisible = panelVisible != 0;
	else if (entry == &g_toolPanelSettingsEntry &&
		sscanf(line, "EditVisible=%d", &panelVisible) == 1 &&
		(panelVisible == 0 || panelVisible == 1))
		g_editPanelVisible = panelVisible != 0;
	else if (entry == &g_toolPanelSettingsEntry &&
		sscanf(line, "MapToolsHeight=%f", &panelHeight) == 1 &&
		panelHeight >= 0.01f && panelHeight <= 0.98f)
		g_toolPanelHeightWeights[0] = panelHeight;
	else if (entry == &g_toolPanelSettingsEntry &&
		sscanf(line, "PickerHeight=%f", &panelHeight) == 1 &&
		panelHeight >= 0.01f && panelHeight <= 0.98f)
		g_toolPanelHeightWeights[1] = panelHeight;
	else if (entry == &g_toolPanelSettingsEntry &&
		sscanf(line, "EditHeight=%f", &panelHeight) == 1 &&
		panelHeight >= 0.01f && panelHeight <= 0.98f)
		g_toolPanelHeightWeights[2] = panelHeight;
	else if (sscanf(line, "Layout=%d", &layout) == 1)
		g_toolLayout = static_cast<Imgui::ToolLayout>(lwlib_CLIP(layout, 0,
			static_cast<int>(Imgui::ToolLayout::Max) - 1));
	else if (sscanf(line, "Width=%f", &width) == 1)
		g_toolPanelWidth = lwlib_CLIP(width, 140.0f, 600.0f);
}

static void ToolPanelSettingsClearAll(ImGuiContext *, ImGuiSettingsHandler *)
{
	g_toolLayout = Imgui::ToolLayout::Floating;
	g_toolPanelWidth = 360.0f;
	g_toolPanelHeightWeights[0] = 0.34f;
	g_toolPanelHeightWeights[1] = 0.38f;
	g_toolPanelHeightWeights[2] = 0.28f;
	g_pickerPanelVisible = true;
	for (int i = 0; i < static_cast<int>(Imgui::ToolPanel::Edit) + 1; ++i)
	{
		g_toolPanelFloating[i] = false;
		g_toolPanelFloatingPositionPending[i] = false;
	}
	g_editPanelVisible = false;
	g_fontSizePercent = Imgui::FontSizeDefaultPercent;
	g_fontSizePercentHasSavedValue = false;
	g_fontSizePercentApplied = false;
}

static void ToolPanelSettingsWriteAll(ImGuiContext *, ImGuiSettingsHandler *, ImGuiTextBuffer *out)
{
	out->appendf("[Wolf3DEditor][ToolPanels]\nLayout=%d\nWidth=%.1f\n"
		"MapToolsHeight=%.4f\nPickerHeight=%.4f\nEditHeight=%.4f\n"
		"PickerVisible=%d\nMapToolsFloating=%d\nPickerFloating=%d\n"
		"EditFloating=%d\nEditVisible=%d\n\n",
		static_cast<int>(g_toolLayout), g_toolPanelWidth,
		g_toolPanelHeightWeights[0], g_toolPanelHeightWeights[1],
		g_toolPanelHeightWeights[2],
		g_pickerPanelVisible ? 1 : 0,
		g_toolPanelFloating[static_cast<int>(Imgui::ToolPanel::MapTools)] ? 1 : 0,
		g_toolPanelFloating[static_cast<int>(Imgui::ToolPanel::Picker)] ? 1 : 0,
		g_toolPanelFloating[static_cast<int>(Imgui::ToolPanel::Edit)] ? 1 : 0,
		g_editPanelVisible ? 1 : 0);
	out->appendf("[Wolf3DEditor][FontSize]\nPercent=%d\n\n", g_fontSizePercent);
}

static void RegisterToolPanelSettings()
{
	ImGuiSettingsHandler handler;
	handler.TypeName = "Wolf3DEditor";
	handler.TypeHash = ImHashStr(handler.TypeName);
	handler.ClearAllFn = ToolPanelSettingsClearAll;
	handler.ReadOpenFn = ToolPanelSettingsReadOpen;
	handler.ReadLineFn = ToolPanelSettingsReadLine;
	handler.WriteAllFn = ToolPanelSettingsWriteAll;
	ImGui::AddSettingsHandler(&handler);
}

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

Imgui::ToolLayout Imgui::toolLayout()
{
	return g_toolLayout;
}

bool Imgui::toolPanelsDocked()
{
	return g_toolLayout == ToolLayout::RightSidebar || g_toolLayout == ToolLayout::LeftSidebar;
}

float Imgui::reservedToolPanelWidth()
{
	if (!toolPanelsDocked())
		return 0.0f;
	const bool hasDockedPanel =
		!g_toolPanelFloating[static_cast<int>(ToolPanel::MapTools)] ||
		(g_pickerPanelVisible &&
			!g_toolPanelFloating[static_cast<int>(ToolPanel::Picker)]) ||
		(g_editPanelVisible &&
			!g_toolPanelFloating[static_cast<int>(ToolPanel::Edit)]);
	if (!hasDockedPanel)
		return 0.0f;

	const float displayWidth = ImGui::GetIO().DisplaySize.x;
	const float maximumWidth = lwlib_MAX(140.0f, lwlib_MIN(600.0f, displayWidth - 320.0f));
	// Keep the saved width so a temporary viewport constraint does not persist.
	return lwlib_CLIP(g_toolPanelWidth, 140.0f, maximumWidth);
}

float Imgui::mapViewOriginX()
{
	return g_toolLayout == ToolLayout::LeftSidebar ? reservedToolPanelWidth() : 0.0f;
}

int Imgui::toolPanelWindowFlags(ToolPanel panel)
{
	if (!toolPanelsDocked() || toolPanelFloating(panel))
		return 0;
	return ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize |
		ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings |
		ImGuiWindowFlags_NoBringToFrontOnFocus;
}

void Imgui::setEditToolPanelVisible(bool visible)
{
	if (g_editPanelVisible != visible)
	{
		g_editPanelVisible = visible;
		ImGui::MarkIniSettingsDirty();
	}
}

void Imgui::setPickerToolPanelVisible(bool visible)
{
	if (g_pickerPanelVisible != visible)
	{
		g_pickerPanelVisible = visible;
		ImGui::MarkIniSettingsDirty();
	}
}

bool Imgui::toolPanelFloating(ToolPanel panel)
{
	return g_toolPanelFloating[static_cast<int>(panel)];
}

void Imgui::drawToolPanelFloatingControl(ToolPanel panel)
{
	if (!toolPanelsDocked())
		return;

	const int index = static_cast<int>(panel);
	const bool isFloating = g_toolPanelFloating[index];
	ImGui::PushID(index);
	const bool activated = ImGui::Button("##floatPanel", ImVec2(24.0f, 24.0f));
	const ImVec2 buttonMin = ImGui::GetItemRectMin();
	const ImVec2 buttonMax = ImGui::GetItemRectMax();
	const ImU32 iconColor = ImGui::GetColorU32(ImGuiCol_Text);
	ImDrawList *drawList = ImGui::GetWindowDrawList();
	if (isFloating)
	{
		drawList->AddRect(ImVec2(buttonMin.x + 4.0f, buttonMin.y + 5.0f),
			ImVec2(buttonMax.x - 4.0f, buttonMax.y - 5.0f), iconColor, 0.0f, 0, 1.2f);
		drawList->AddLine(ImVec2(buttonMin.x + 10.0f, buttonMin.y + 5.0f),
			ImVec2(buttonMin.x + 10.0f, buttonMax.y - 5.0f), iconColor, 1.2f);
		drawList->AddLine(ImVec2(buttonMin.x + 5.0f, buttonMin.y + 9.0f),
			ImVec2(buttonMin.x + 9.0f, buttonMin.y + 9.0f), iconColor, 1.2f);
	}
	else
	{
		drawList->AddRect(ImVec2(buttonMin.x + 4.0f, buttonMin.y + 10.0f),
			ImVec2(buttonMax.x - 9.0f, buttonMax.y - 4.0f), iconColor, 0.0f, 0, 1.2f);
		drawList->AddLine(ImVec2(buttonMin.x + 10.0f, buttonMin.y + 14.0f),
			ImVec2(buttonMax.x - 3.0f, buttonMin.y + 5.0f), iconColor, 1.2f);
		drawList->AddLine(ImVec2(buttonMax.x - 8.0f, buttonMin.y + 5.0f),
			ImVec2(buttonMax.x - 3.0f, buttonMin.y + 5.0f), iconColor, 1.2f);
		drawList->AddLine(ImVec2(buttonMax.x - 3.0f, buttonMin.y + 5.0f),
			ImVec2(buttonMax.x - 3.0f, buttonMin.y + 10.0f), iconColor, 1.2f);
	}
	if (ImGui::IsItemHovered(ImGuiHoveredFlags_ForTooltip))
		ImGui::SetTooltip("%s this panel", isFloating ? "Dock" : "Float");
	ImGui::PopID();
	if (activated)
	{
		g_toolPanelFloating[index] = !isFloating;
		g_toolPanelFloatingPositionPending[index] = g_toolPanelFloating[index];
		ImGui::MarkIniSettingsDirty();
	}
}

void Imgui::pushToolPanelContentInset(ToolPanel panel)
{
	ImVec2 padding = ImGui::GetStyle().WindowPadding;
	if (toolPanelsDocked() && g_toolLayout == ToolLayout::RightSidebar &&
		!toolPanelFloating(panel))
		padding.x += 12.0f;
	ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, padding);
}

void Imgui::popToolPanelContentInset()
{
	ImGui::PopStyleVar();
}

void Imgui::setNextFloatingToolPanelGeometry(ToolPanel panel)
{
	const int index = static_cast<int>(panel);
	const ImVec2 displaySize = ImGui::GetIO().DisplaySize;
	ImVec2 position;
	ImVec2 initialSize;
	ImVec2 minimumSize;
	ImVec2 minimumMaxSize;
	if (!toolPanelsDocked())
	{
		switch (panel)
		{
		case ToolPanel::MapTools:
			position = ImVec2(displaySize.x - 272.0f - 260.0f, 44.0f);
			initialSize = ImVec2(260.0f, 0.0f);
			minimumSize = ImVec2(230.0f, 240.0f);
			minimumMaxSize = ImVec2(340.0f, 620.0f);
			break;
		case ToolPanel::Picker:
			position = ImVec2(10.0f, 44.0f);
			initialSize = ImVec2(390.0f, 520.0f);
			minimumSize = ImVec2(280.0f, 240.0f);
			minimumMaxSize = ImVec2(520.0f, 760.0f);
			break;
		case ToolPanel::Edit:
			position = ImVec2(20.0f, 40.0f);
			initialSize = ImVec2(520.0f, 560.0f);
			minimumSize = ImVec2(360.0f, 300.0f);
			minimumMaxSize = ImVec2(560.0f, 620.0f);
			break;
		}
	}
	else
	{
		const float mapOrigin = mapViewOriginX();
		switch (panel)
		{
		case ToolPanel::MapTools:
			position = ImVec2(mapOrigin + 10.0f, 44.0f);
			initialSize = ImVec2(260.0f, 0.0f);
			minimumSize = ImVec2(230.0f, 240.0f);
			minimumMaxSize = ImVec2(340.0f, 620.0f);
			break;
		case ToolPanel::Picker:
			position = ImVec2(mapOrigin + 290.0f, 44.0f);
			initialSize = ImVec2(390.0f, 520.0f);
			minimumSize = ImVec2(280.0f, 240.0f);
			minimumMaxSize = ImVec2(520.0f, 760.0f);
			break;
		case ToolPanel::Edit:
			position = ImVec2(mapOrigin + 20.0f, 500.0f);
			initialSize = ImVec2(520.0f, 560.0f);
			minimumSize = ImVec2(360.0f, 300.0f);
			minimumMaxSize = ImVec2(560.0f, 620.0f);
			break;
		}
	}
	setNextToolWindowGeometry(position, initialSize, minimumSize, minimumMaxSize);
	if (g_toolPanelFloatingPositionPending[index])
	{
		ImGui::SetNextWindowPos(position, ImGuiCond_Always);
		ImGui::SetNextWindowSize(initialSize, ImGuiCond_Always);
		g_toolPanelFloatingPositionPending[index] = false;
	}
}

bool Imgui::initialEditToolPanelVisible()
{
	return g_editPanelVisible;
}

bool Imgui::initialPickerToolPanelVisible()
{
	return g_pickerPanelVisible;
}

void Imgui::setNextToolPanelGeometry(ToolPanel panel)
{
	if (!toolPanelsDocked())
		return;
	if (toolPanelFloating(panel))
		return;

	const ImVec2 displaySize = ImGui::GetIO().DisplaySize;
	const float panelWidth = reservedToolPanelWidth();
	const float statusHeight = statusBarHeight("");
	const float availableHeight = lwlib_MAX(120.0f, displaySize.y - statusHeight);
	const bool visible[] = {
		!g_toolPanelFloating[static_cast<int>(ToolPanel::MapTools)],
		g_pickerPanelVisible && !g_toolPanelFloating[static_cast<int>(ToolPanel::Picker)],
		g_editPanelVisible && !g_toolPanelFloating[static_cast<int>(ToolPanel::Edit)]};
	float totalWeight = 0.0f;
	for (int i = 0; i < 3; ++i)
	{
		if (visible[i])
			totalWeight += g_toolPanelHeightWeights[i];
	}

	float y = 0.0f;
	float panelHeight = availableHeight;
	const int panelIndex = static_cast<int>(panel);
	for (int i = 0; i < panelIndex; ++i)
	{
		if (visible[i])
			y += availableHeight * g_toolPanelHeightWeights[i] / totalWeight;
	}
	if (visible[panelIndex])
		panelHeight = availableHeight * g_toolPanelHeightWeights[panelIndex] / totalWeight;
	else
		panelHeight = 1.0f;
	if (panelIndex == 2 && visible[panelIndex])
		panelHeight = availableHeight - y;

	const float panelX = g_toolLayout == ToolLayout::LeftSidebar ? 0.0f :
		displaySize.x - panelWidth;
	ImGui::SetNextWindowPos(ImVec2(panelX, y), ImGuiCond_Always);
	ImGui::SetNextWindowSize(ImVec2(panelWidth, panelHeight), ImGuiCond_Always);
}

void Imgui::drawToolLayoutControl()
{
	int layout = static_cast<int>(g_toolLayout);
	if (ImGui::Combo("Tool layout", &layout,
		"Floating popups\0Right sidebar\0Left sidebar\0"))
	{
		g_toolLayout = static_cast<ToolLayout>(lwlib_CLIP(layout, 0,
			static_cast<int>(ToolLayout::Max) - 1));
		for (int i = 0; i < static_cast<int>(ToolPanel::Edit) + 1; ++i)
			g_toolPanelFloatingPositionPending[i] = true;
		ImGui::MarkIniSettingsDirty();
	}
}

void Imgui::drawToolPanelDivider()
{
	if (!toolPanelsDocked() || reservedToolPanelWidth() <= 0.0f)
		return;

	const ImVec2 displaySize = ImGui::GetIO().DisplaySize;
	const float panelWidth = reservedToolPanelWidth();
	const float height = lwlib_MAX(120.0f, displaySize.y - statusBarHeight(""));
	constexpr float dividerWidth = 12.0f;
	const bool leftSidebar = g_toolLayout == ToolLayout::LeftSidebar;
	const float dividerX = leftSidebar ? panelWidth :
		displaySize.x - panelWidth - dividerWidth;
	ImGui::SetNextWindowPos(ImVec2(dividerX, 0.0f),
		ImGuiCond_Always);
	ImGui::SetNextWindowSize(ImVec2(dividerWidth, height), ImGuiCond_Always);
	const ImGuiWindowFlags flags = ImGuiWindowFlags_NoDecoration |
		ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoFocusOnAppearing |
		ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize |
		ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoBackground |
		ImGuiWindowFlags_NoBringToFrontOnFocus;
	ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
	if (ImGui::Begin("##ToolPanelDivider", nullptr, flags))
	{
		ImGui::BringWindowToDisplayFront(ImGui::GetCurrentWindow());
		ImGui::InvisibleButton("##drag", ImVec2(dividerWidth, height));
		if (ImGui::IsItemHovered() || ImGui::IsItemActive())
			ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeEW);
		if (ImGui::IsItemActive() && ImGui::GetIO().MouseDelta.x != 0.0f)
		{
			g_toolPanelWidth = panelWidth +
				(g_toolLayout == ToolLayout::LeftSidebar ? 1.0f : -1.0f) *
				ImGui::GetIO().MouseDelta.x;
			ImGui::MarkIniSettingsDirty();
		}
		const ImVec2 windowPos = ImGui::GetWindowPos();
		const float x = leftSidebar ? windowPos.x : windowPos.x + dividerWidth;
		ImGui::GetWindowDrawList()->AddLine(ImVec2(x, 0.0f), ImVec2(x, height),
			ImGui::GetColorU32(ImGuiCol_SeparatorHovered), 2.0f);
	}
	ImGui::End();
	ImGui::PopStyleVar();

	const bool visible[] = {
		!g_toolPanelFloating[static_cast<int>(ToolPanel::MapTools)],
		g_pickerPanelVisible && !g_toolPanelFloating[static_cast<int>(ToolPanel::Picker)],
		g_editPanelVisible && !g_toolPanelFloating[static_cast<int>(ToolPanel::Edit)]};
	float totalWeight = 0.0f;
	for (int i = 0; i < 3; ++i)
	{
		if (visible[i])
			totalWeight += g_toolPanelHeightWeights[i];
	}
	const float panelX = g_toolLayout == ToolLayout::LeftSidebar ? 0.0f :
		displaySize.x - panelWidth;
	const float dividerHeight = 18.0f;
	float y = 0.0f;
	int previousPanel = -1;
	for (int i = 0; i < 3; ++i)
	{
		if (!visible[i])
			continue;

		if (previousPanel >= 0)
		{
			const float upperWeight = g_toolPanelHeightWeights[previousPanel];
			const float lowerWeight = g_toolPanelHeightWeights[i];
			const float combinedWeight = upperWeight + lowerWeight;
			const float combinedHeight = height * combinedWeight / totalWeight;
			const float upperHeight = height * upperWeight / totalWeight;
			const float dividerY = y - dividerHeight * 0.5f;
			ImGui::SetNextWindowPos(ImVec2(panelX, dividerY), ImGuiCond_Always);
			ImGui::SetNextWindowSize(ImVec2(panelWidth, dividerHeight), ImGuiCond_Always);
			char windowName[48];
			snprintf(windowName, sizeof(windowName), "##ToolPanelHorizontalDivider%d", i);
			ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
			if (ImGui::Begin(windowName, nullptr, flags))
			{
				ImGui::BringWindowToDisplayFront(ImGui::GetCurrentWindow());
				ImGui::InvisibleButton("##drag", ImVec2(panelWidth, dividerHeight));
				if (ImGui::IsItemHovered() || ImGui::IsItemActive())
					ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeNS);
				if (ImGui::IsItemActive() && ImGui::GetIO().MouseDelta.y != 0.0f)
				{
					const float minimumPanelHeight = lwlib_MIN(100.0f, combinedHeight * 0.5f);
					const float newUpperHeight = lwlib_CLIP(upperHeight +
						ImGui::GetIO().MouseDelta.y, minimumPanelHeight,
						combinedHeight - minimumPanelHeight);
					g_toolPanelHeightWeights[previousPanel] = combinedWeight *
						newUpperHeight / combinedHeight;
					g_toolPanelHeightWeights[i] = combinedWeight -
						g_toolPanelHeightWeights[previousPanel];
					ImGui::MarkIniSettingsDirty();
				}
				const ImVec2 windowPos = ImGui::GetWindowPos();
				const float lineY = windowPos.y + dividerHeight * 0.5f;
				ImGui::GetWindowDrawList()->AddLine(ImVec2(panelX, lineY),
					ImVec2(panelX + panelWidth, lineY),
					ImGui::GetColorU32(ImGuiCol_SeparatorHovered), 2.0f);
			}
			ImGui::End();
			ImGui::PopStyleVar();
		}

		y += height * g_toolPanelHeightWeights[i] / totalWeight;
		previousPanel = i;
	}
}

namespace
{
	char sessionNameInput[81];
	char noteInput[4096];
	std::vector<std::string> savedSessions;
	std::string selectedSession;
	bool sessionWindowOpen;
	int sessionWindowDrawnFrame = -1;
	int messageWindowDrawnFrame = -1;
	bool selectingRegion;
	bool draggingRegion;
	bool regionReady;
	ImVec2 regionStart;
	ImVec2 regionEnd;

	void drawRegionSelector()
	{
		const ImVec2 size = ImGui::GetIO().DisplaySize;
		ImGui::SetNextWindowPos(ImVec2(0, 0));
		ImGui::SetNextWindowSize(size);
		const ImGuiWindowFlags flags = ImGuiWindowFlags_NoDecoration |
			ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBackground |
			ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoMove;
		ImGui::Begin("##SessionRegion", nullptr, flags);
		ImGui::BringWindowToDisplayFront(ImGui::GetCurrentWindow());
		ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeAll);
		ImGui::TextUnformatted("Drag to highlight a region. Press Esc to cancel.");

		if (ImGui::IsKeyPressed(ImGuiKey_Escape, false))
		{
			selectingRegion = draggingRegion = false;
		}
		else if (ImGui::IsMousePosValid())
		{
			const ImVec2 mouse = ImGui::GetMousePos();
			const ImVec2 point(std::clamp(mouse.x, 0.0f, size.x),
				std::clamp(mouse.y, 0.0f, size.y));
			if (ImGui::IsMouseClicked(ImGuiMouseButton_Left) && ImGui::IsWindowHovered())
			{
				regionStart = point;
				draggingRegion = true;
			}

			if (draggingRegion)
			{
				const ImVec2 low(std::min(regionStart.x, point.x), std::min(regionStart.y, point.y));
				const ImVec2 high(std::max(regionStart.x, point.x), std::max(regionStart.y, point.y));
				ImDrawList *overlay = ImGui::GetForegroundDrawList();
				overlay->AddRectFilled(low, high, IM_COL32(66, 164, 255, 50));
				overlay->AddRect(low, high, IM_COL32(66, 164, 255, 255), 0.0f, 2.0f);

				if (ImGui::IsMouseReleased(ImGuiMouseButton_Left))
				{
					draggingRegion = false;
					if (low.x < high.x && low.y < high.y)
					{
						regionStart = low;
						regionEnd = high;
						regionReady = true;
						selectingRegion = false;
					}
				}
			}
		}
		else if (!ImGui::IsMouseDown(ImGuiMouseButton_Left))
		{
			draggingRegion = false;
		}
		ImGui::End();
	}

	void captureSessionFrame(const ImDrawData &drawData)
	{
		if (!regionReady && !Session::captureDue())
			return;

		const ImVec2 scale = drawData.FramebufferScale;
		const int width = static_cast<int>(drawData.DisplaySize.x * scale.x);
		const int height = static_cast<int>(drawData.DisplaySize.y * scale.y);
		if (width <= 0 || height <= 0)
			return;

		const size_t stride = static_cast<size_t>(width) * 3;
		std::vector<unsigned char> pixels(stride * height);
		GLint packAlignment;
		glGetIntegerv(GL_PACK_ALIGNMENT, &packAlignment);
		glPixelStorei(GL_PACK_ALIGNMENT, 1);
		glReadPixels(0, 0, width, height, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());
		glPixelStorei(GL_PACK_ALIGNMENT, packAlignment);
		for (int y = 0; y < height / 2; ++y)
		{
			auto *row = pixels.data() + y * stride;
			std::swap_ranges(row, row + stride, pixels.data() + (height - y - 1) * stride);
		}

		// End coordinates are exclusive and use the PNG's top-left origin.
		int region[4] = {
			std::clamp(static_cast<int>(std::floor(regionStart.x * scale.x)), 0, width),
			std::clamp(static_cast<int>(std::floor(regionStart.y * scale.y)), 0, height),
			std::clamp(static_cast<int>(std::ceil(regionEnd.x * scale.x)), 0, width),
			std::clamp(static_cast<int>(std::ceil(regionEnd.y * scale.y)), 0, height)
		};
		Session::capture(pixels.data(), width, height, regionReady ? region : nullptr);
		regionReady = false;
	}
}

bool Imgui::wantsCaptureMouse()
{
	return selectingRegion || sessionWindowOpen || ImGui::GetIO().WantCaptureMouse;
}

bool Imgui::wantsCaptureKeyboard()
{
	return selectingRegion || sessionWindowOpen || ImGui::GetIO().WantCaptureKeyboard;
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
	std::error_code error;
	const auto editorDir = std::filesystem::current_path() / ".editor";
	std::filesystem::create_directories(editorDir, error);
	const auto iniPath = editorDir / "imgui.ini";
	if (!error)
	{
		std::error_code existsError;
		if (!std::filesystem::exists(iniPath, existsError) && !existsError)
		{
			std::error_code copyError;
			std::filesystem::copy_file("imgui.ini", iniPath,
				std::filesystem::copy_options::none, copyError);
		}
		g_iniFilename = iniPath.string();
	}
	else
	{
		g_iniFilename = (std::filesystem::path(".editor") / "imgui.ini").string();
	}
	ImGui::GetIO().IniFilename = g_iniFilename.c_str();
	RegisterToolPanelSettings();
	ImGui::LoadIniSettingsFromDisk(g_iniFilename.c_str());
	std::snprintf(sessionNameInput, sizeof(sessionNameInput), "%s", Session::rememberedName().c_str());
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
	ImGui::SaveIniSettingsToDisk(ImGui::GetIO().IniFilename);
	ImGui_ImplOpenGL3_Shutdown();
#ifdef USE_GLFW
	ImGui_ImplGlfw_Shutdown();
#else
	ImGui_ImplSDL2_Shutdown();
#endif
	ImGui::DestroyContext();
}

void Imgui::newFrame(int &fontSizePercent)
{
	ImGui_ImplOpenGL3_NewFrame();
#ifdef USE_GLFW
	ImGui_ImplGlfw_NewFrame();
#else
	ImGui_ImplSDL2_NewFrame();
#endif
	if (!g_fontSizePercentApplied)
	{
		if (g_fontSizePercentHasSavedValue)
			fontSizePercent = g_fontSizePercent;
		else
		{
			g_fontSizePercent = fontSizePercent;
			ImGui::MarkIniSettingsDirty();
		}
		g_fontSizePercentApplied = true;
	}
	ImGui::GetStyle().FontScaleMain = fontSizePercent / 100.0f;
	ImGui::NewFrame();
	if (ImGui::IsKeyPressed(ImGuiKey_GraveAccent, false))
	{
		sessionWindowOpen = !sessionWindowOpen;
		selectingRegion = draggingRegion = false;
		auto &characters = ImGui::GetIO().InputQueueCharacters;
		for (int i = 0; i < characters.Size; ++i)
		{
			if (characters[i] == '`' || characters[i] == '~')
			{
				characters.erase(characters.Data + i);
				break;
			}
		}
	}
}

void Imgui::drawFontSizeControl(int &fontSizePercent)
{
	if (ImGui::SliderInt("Font size", &fontSizePercent, FontSizeMinPercent,
		FontSizeMaxPercent, "%d%%", ImGuiSliderFlags_AlwaysClamp))
	{
		g_fontSizePercent = fontSizePercent;
		g_fontSizePercentHasSavedValue = true;
		ImGui::MarkIniSettingsDirty();
	}
}

void Imgui::processEvent(const SDL_Event *event)
{
#ifndef USE_GLFW
	ImGui_ImplSDL2_ProcessEvent(event);
#else
	(void)event;
#endif
}

void Imgui::drawMessages(const char *const *messages, int count, float reservedBottom)
{
	messageWindowDrawnFrame = ImGui::GetFrameCount();
	const std::string sessionStatus = Session::active() ?
		"Session active: " + Session::name() : std::string();
	const int lineCount = count + (sessionStatus.empty() ? 0 : 1);
	if (lineCount == 0)
		return;

	const auto messageAt = [&](int line) {
		return line < count ? messages[line] : sessionStatus.c_str();
	};
	const ImGuiIO &io = ImGui::GetIO();
	const float maxWidth = std::clamp(io.DisplaySize.x - 24.0f, 120.0f, 640.0f);
	float width = 1.0f;
	for (int line = 0; line < lineCount; ++line)
		width = std::max(width, ImGui::CalcTextSize(messageAt(line)).x);
	width = std::min(width, maxWidth);

	float height = ImGui::GetStyle().ItemSpacing.y * (lineCount - 1);
	for (int line = 0; line < lineCount; ++line)
		height += ImGui::CalcTextSize(messageAt(line), nullptr, false, width).y;

	const ImVec2 padding(10.0f, 6.0f);
	const ImVec2 size(width + 2.0f * padding.x, height + 2.0f * padding.y);
	ImGui::SetNextWindowPos(ImVec2(12.0f, io.DisplaySize.y - reservedBottom - size.y - 8.0f));
	ImGui::SetNextWindowSize(size);
	ImGui::SetNextWindowBgAlpha(0.48f);
	ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, padding);
	const ImGuiWindowFlags flags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoInputs |
		ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoFocusOnAppearing |
		ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoScrollbar;
	if (ImGui::Begin("##EditorMessages", nullptr, flags))
	{
		for (int line = 0; line < lineCount; ++line)
		{
			ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + width);
			ImGui::TextUnformatted(messageAt(line));
			ImGui::PopTextWrapPos();
		}
	}
	ImGui::End();
	ImGui::PopStyleVar();
}

static void refreshSavedSessions()
{
	savedSessions = Session::savedNames();
	if (std::find(savedSessions.begin(), savedSessions.end(), selectedSession) == savedSessions.end())
		selectedSession.clear();
}

static void drawSavedSessions()
{
	ImGui::SetNextItemWidth(280.0f);
	ImGui::BeginDisabled(savedSessions.empty());
	const char *preview = savedSessions.empty() ? "No saved sessions" :
		selectedSession.empty() ? "Select a session" : selectedSession.c_str();
	if (ImGui::BeginCombo("Saved sessions", preview))
	{
		for (const auto &name : savedSessions)
		{
			const bool selected = selectedSession == name;
			if (ImGui::Selectable(name.c_str(), selected))
				selectedSession = name;
			if (selected)
				ImGui::SetItemDefaultFocus();
		}
		ImGui::EndCombo();
	}
	ImGui::EndDisabled();

	ImGui::BeginDisabled(selectedSession.empty() || Session::active());
	if (ImGui::Button("Resume session"))
		Session::resume(selectedSession.c_str());
	ImGui::EndDisabled();
	ImGui::SameLine();
	ImGui::BeginDisabled(selectedSession.empty() || selectedSession == Session::name());
	if (ImGui::Button("Delete session..."))
		ImGui::OpenPopup("Delete session?");
	ImGui::EndDisabled();

	if (ImGui::BeginPopupModal("Delete session?", nullptr,
		ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoSavedSettings))
	{
		ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + 365.0f);
		ImGui::Text("Permanently delete \"%s\" and its logs and screenshots?", selectedSession.c_str());
		ImGui::PopTextWrapPos();
		if (ImGui::Button("Cancel"))
			ImGui::CloseCurrentPopup();
		ImGui::SameLine();
		if (ImGui::Button("Delete session"))
		{
			Session::deleteSaved(selectedSession.c_str());
			refreshSavedSessions();
			ImGui::CloseCurrentPopup();
		}
		ImGui::EndPopup();
	}
}

void Imgui::drawSessionWindow(bool canHighlightRegion)
{
	// Draw inside an open file dialog so toggling Session leaves that dialog in place.
	if (sessionWindowDrawnFrame == ImGui::GetFrameCount())
		return;
	sessionWindowDrawnFrame = ImGui::GetFrameCount();

	if (sessionWindowOpen && !ImGui::IsPopupOpen("Session"))
	{
		refreshSavedSessions();
		ImGui::OpenPopup("Session");
	}

	const ImVec2 size = ImGui::GetIO().DisplaySize;
	ImGui::SetNextWindowPos(ImVec2(size.x * 0.5f, size.y * 0.5f),
		ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
	if (!ImGui::BeginPopupModal("Session", nullptr,
		ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoSavedSettings))
		return;

	if (!sessionWindowOpen)
	{
		ImGui::CloseCurrentPopup();
		ImGui::EndPopup();
		return;
	}

	ImGui::SetNextItemWidth(280.0f);
	if (Session::active())
	{
		char name[sizeof(sessionNameInput)];
		std::snprintf(name, sizeof(name), "%s", Session::name().c_str());
		ImGui::InputText("Session name", name, sizeof(name), ImGuiInputTextFlags_ReadOnly);
		ImGui::SetNextItemWidth(280.0f);
		const bool noteSubmitted = ImGui::InputText("Note", noteInput, sizeof(noteInput),
			ImGuiInputTextFlags_EnterReturnsTrue);
		ImGui::BeginDisabled(noteInput[0] == '\0');
		if ((ImGui::Button("Save note") || noteSubmitted) && noteInput[0] != '\0')
		{
			Session::note(noteInput);
			noteInput[0] = '\0';
		}
		ImGui::EndDisabled();

		if (ImGui::Button("Stop session") && Session::stop())
		{
			noteInput[0] = '\0';
			if (selectedSession.empty())
				selectedSession = name;
		}
		if (Session::active())
		{
			ImGui::SameLine();
			ImGui::BeginDisabled(!canHighlightRegion);
			if (ImGui::Button("Highlight region"))
			{
				selectingRegion = true;
				sessionWindowOpen = false;
			}
			ImGui::EndDisabled();
			if (!canHighlightRegion && ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
				ImGui::SetTooltip("Close the map file dialog to highlight a region.");
		}
	}
	else
	{
		if (ImGui::InputText("New session name", sessionNameInput, sizeof(sessionNameInput)))
			Session::rememberName(sessionNameInput);
		if (ImGui::Button("Start session") && Session::start(sessionNameInput))
		{
			selectedSession = Session::name();
			refreshSavedSessions();
		}
	}
	ImGui::Separator();
	drawSavedSessions();

	if (!Session::warning().empty())
	{
		ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + 365.0f);
		ImGui::TextColored(ImVec4(1.0f, 0.70f, 0.30f, 1.0f), "%s", Session::warning().c_str());
		ImGui::PopTextWrapPos();
	}
	if (ImGui::Button("Close"))
		sessionWindowOpen = false;
	if (!sessionWindowOpen)
		ImGui::CloseCurrentPopup();
	ImGui::EndPopup();
}

void Imgui::drawSessionButton()
{
	if (ImGui::Button("Session (`)", ImVec2(-1.0f, 0.0f)))
		sessionWindowOpen = true;
}

void Imgui::drawUi()
{
	if (messageWindowDrawnFrame != ImGui::GetFrameCount())
		drawMessages(nullptr, 0, 0.0f);

	if (selectingRegion)
	{
		drawRegionSelector();
		return;
	}
	drawSessionWindow();
}

void Imgui::render()
{
	ImGui::Render();
	ImDrawData *drawData = ImGui::GetDrawData();
	ImGui_ImplOpenGL3_RenderDrawData(drawData);
	captureSessionFrame(*drawData);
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

Imgui::ToolLayout Imgui::toolLayout()
{
	return ToolLayout::Floating;
}

bool Imgui::toolPanelsDocked()
{
	return false;
}

float Imgui::reservedToolPanelWidth()
{
	return 0.0f;
}

float Imgui::mapViewOriginX()
{
	return 0.0f;
}

int Imgui::toolPanelWindowFlags(ToolPanel)
{
	return 0;
}

bool Imgui::toolPanelFloating(ToolPanel)
{
	return false;
}

void Imgui::drawToolPanelFloatingControl(ToolPanel)
{
}

void Imgui::pushToolPanelContentInset(ToolPanel)
{
}

void Imgui::popToolPanelContentInset()
{
}

void Imgui::setEditToolPanelVisible(bool)
{
}

void Imgui::setPickerToolPanelVisible(bool)
{
}

void Imgui::setNextFloatingToolPanelGeometry(ToolPanel)
{
}

bool Imgui::initialEditToolPanelVisible()
{
	return false;
}

bool Imgui::initialPickerToolPanelVisible()
{
	return true;
}

void Imgui::setNextToolPanelGeometry(ToolPanel)
{
}

void Imgui::drawToolLayoutControl()
{
}

void Imgui::drawToolPanelDivider()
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

void Imgui::newFrame(int &)
{
}

void Imgui::drawMessages(const char *const *, int, float)
{
}

void Imgui::drawSessionWindow(bool)
{
}

void Imgui::drawSessionButton()
{
}

void Imgui::drawUi()
{
}

void Imgui::render()
{
}

#endif
