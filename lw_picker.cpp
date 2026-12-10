/************************************************************************* ** Wolf3D Legacy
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

#include <map>
#include <optional>
#include <cstdint>
#include <string>
#include <vector>
#include "lw_picker.h"
#include "lw_img.h"
#include "lw_intmap.h"
#include "lw_nbmap.h"
#include "lw_tileviewer.h"
#include "lw_command.h"
#include "lw_imgui.h"
#include "wl_def.h"
#ifdef USE_IMGUI
#include <imgui.h>
#endif
using namespace lwlib;

#ifdef USE_IMGUI
static void Picker_ImguiCommandButton(const char *label, lwlib::Command *command)
{
	const std::string buttonLabel = command->labelWithHotkey(label);
	if (ImGui::Button(buttonLabel.c_str(), ImVec2(-1.0f, 0.0f)))
	{
		command->trigger();
	}
	Imgui::commandTooltip(*command);
}

static void Picker_DrawPlaceholderIcon(ImDrawList *drawList, Picker_ObjType::e type,
	const ImVec2 &origin)
{
	const ImU32 outline = IM_COL32(220, 220, 205, 255);
	const ImU32 shadow = IM_COL32(85, 96, 108, 255);
	const ImU32 stone = IM_COL32(142, 153, 161, 255);
	const ImU32 accent = IM_COL32(207, 151, 65, 255);
	const auto p = [&origin](float x, float y) {
		return ImVec2(origin.x + x, origin.y + y);
	};

	switch (type)
	{
	case Picker_ObjType::Wall:
		drawList->AddRectFilled(p(1, 1), p(33, 33), shadow);
		for (int row = 0; row < 4; ++row)
		{
			const float y = 1.0f + row * 8.0f;
			drawList->AddLine(p(1, y), p(33, y), outline);
			const float offset = (row % 2) ? 0.0f : 8.0f;
			for (float x = offset; x <= 32.0f; x += 16.0f)
				drawList->AddLine(p(x, y), p(x, y + 8.0f), outline);
		}
		drawList->AddLine(p(1, 33), p(33, 33), outline);
		break;
	case Picker_ObjType::Floor:
		drawList->AddRectFilled(p(1, 1), p(33, 33), shadow);
		for (int i = 1; i < 4; ++i)
		{
			const float offset = i * 8.0f;
			drawList->AddLine(p(offset, 1), p(offset, 33), outline);
			drawList->AddLine(p(1, offset), p(33, offset), outline);
		}
		drawList->AddRect(p(1, 1), p(33, 33), outline);
		break;
	case Picker_ObjType::Ceiling:
		drawList->AddRect(p(1, 1), p(33, 33), outline);
		drawList->AddLine(p(1, 1), p(33, 33), stone, 2.0f);
		drawList->AddLine(p(33, 1), p(1, 33), stone, 2.0f);
		drawList->AddCircleFilled(p(17, 17), 4.0f, accent);
		break;
	case Picker_ObjType::WallPatch:
		drawList->AddRectFilled(p(2, 2), p(32, 32), shadow);
		drawList->AddRect(p(2, 2), p(32, 32), outline);
		drawList->AddRectFilled(p(8, 8), p(26, 26), stone);
		drawList->AddLine(p(8, 23), p(23, 8), outline, 2.0f);
		drawList->AddLine(p(12, 26), p(26, 12), outline, 2.0f);
		break;
	case Picker_ObjType::StatActor:
		drawList->AddCircleFilled(p(17, 8), 5.0f, stone);
		drawList->AddRectFilled(p(11, 14), p(23, 27), accent);
		drawList->AddLine(p(12, 27), p(8, 33), outline, 3.0f);
		drawList->AddLine(p(22, 27), p(26, 33), outline, 3.0f);
		drawList->AddLine(p(11, 18), p(5, 24), outline, 3.0f);
		drawList->AddLine(p(23, 18), p(29, 24), outline, 3.0f);
		break;
	case Picker_ObjType::EnemyActor:
		drawList->AddTriangleFilled(p(5, 13), p(10, 2), p(15, 14), stone);
		drawList->AddTriangleFilled(p(19, 14), p(24, 2), p(29, 13), stone);
		drawList->AddCircleFilled(p(17, 18), 13.0f, stone);
		drawList->AddCircleFilled(p(12, 16), 2.5f, IM_COL32(194, 48, 42, 255));
		drawList->AddCircleFilled(p(22, 16), 2.5f, IM_COL32(194, 48, 42, 255));
		drawList->AddLine(p(11, 25), p(23, 25), outline, 2.0f);
		break;
	case Picker_ObjType::Door:
		drawList->AddRectFilled(p(5, 2), p(29, 33), shadow);
		drawList->AddRect(p(5, 2), p(29, 33), outline, 2.0f);
		drawList->AddLine(p(10, 5), p(10, 30), stone);
		drawList->AddCircleFilled(p(24, 19), 2.0f, accent);
		break;
	case Picker_ObjType::Area:
		drawList->AddRectFilled(p(2, 2), p(32, 32), IM_COL32(54, 109, 75, 255));
		drawList->AddRect(p(2, 2), p(32, 32), outline);
		drawList->AddLine(p(12, 2), p(12, 13), outline, 2.0f);
		drawList->AddLine(p(12, 13), p(22, 13), outline, 2.0f);
		drawList->AddLine(p(22, 13), p(22, 32), outline, 2.0f);
		break;
	case Picker_ObjType::ColorIndex:
		drawList->AddRectFilled(p(2, 2), p(15, 15), IM_COL32(220, 66, 54, 255));
		drawList->AddRectFilled(p(19, 2), p(32, 15), IM_COL32(75, 150, 92, 255));
		drawList->AddRectFilled(p(2, 19), p(15, 32), IM_COL32(67, 112, 205, 255));
		drawList->AddRectFilled(p(19, 19), p(32, 32), IM_COL32(224, 190, 71, 255));
		drawList->AddRect(p(2, 2), p(32, 32), outline);
		break;
	case Picker_ObjType::Tileset:
		for (int y = 0; y < 3; ++y)
		{
			for (int x = 0; x < 3; ++x)
			{
				const ImU32 color = ((x + y) % 2) ? stone : shadow;
				drawList->AddRectFilled(p(2 + x * 10, 2 + y * 10),
					p(10 + x * 10, 10 + y * 10), color);
			}
		}
		drawList->AddRect(p(2, 2), p(32, 32), outline);
		break;
	}
}
#endif

#define LWLIB_PICKER_BORDER 0.015
#define LWLIB_PICKER_MAXACROSS 20
#define LWLIB_PICKER_MAXDOWN 15
#define LWLIB_PICKER_RED 4
#define LWLIB_PICKER_BLUE 7

#define deln lwlib_CallDelegateNoArgs
#define del lwlib_CallDelegate

typedef lwlib_Byte_t byte;

lwlib_EnumStr(
	Picker_ObjType,
	"Wall",
	"Floor",
	"Ceiling",
	"WallPatch",
	"StatActor",
	"EnemyActor",
	"Door",
	"Area",
	"ColorIndex",
	"Tileset",
);

Img_t Picker::captionImg(const std::string &str)
{
	const std::string caption = str;
	Img_t img = NULL;

	static std::map<std::string, Img_t> m;
	if (m.find(caption) != m.end())
	{
		img = m[caption];
	}
	else
	{
		uint8_t *data = (uint8_t *)malloc(TEXTURESIZE *
			TEXTURESIZE);
		CHECKMALLOCRESULT(data);
		memset(data, 0xff, TEXTURESIZE * TEXTURESIZE);

		int yoff = 0;
		PM_RenderText(caption, data, yoff);

		img = new Img();
		img->fromSource(data, TEXTURESIZE, TEXTURESIZE, 1, 
			TEXTURESIZE, true, gamepal);
		img->expandPalette(true);

		m[caption] = img;
	}

	return img;
}

Img_t Picker::getTileImg(int tile)
{
	byte *source;
	Img_t img;
	lwlib_DeclDelegateAPI(Picker_DelegateAPI_t, this);
	int origtile;

	origtile = tile;

	lwlib_Zero(img);
	if (tile < 0)
	{
		return img;
	}

	switch (priv.curObjType)
	{
	case Picker_ObjType::Wall:
		if (tile >= DOORTILE_FIRST)
		{
			tile = -1;
		}
		else
		{
            if (priv.useExternalLoader)
            {
                img = ED_ExtTextureImg(ed, tile, std::nullopt);
            }
            if (img != nullptr)
            {
                tile = -1;
                break;
            }
			tile = horizwall[tile];
		}
		break;
	case Picker_ObjType::Floor:
	case Picker_ObjType::Ceiling:
		if (tile >= PMSpriteStart/* || 
			tile >= ED_GetVSWAPInfo(ed)->skyStart*/)
		{
			tile = -1;
		}
		break;
	case Picker_ObjType::WallPatch:
		if (tile >= ED_GetTileInfo(ed)->lastWallPatchActor - 
			ED_GetTileInfo(ed)->firstWallPatchActor + 1)
		{
			tile = -1;
		}
		else
		{
			tile = horizwall[ED_FirstPatchTile(ed) + tile];
            if (tile >= PMSpriteStart //|| tile >= ED_GetVSWAPInfo(ed)->skyStart
                )
			{
				tile = -1;
			}
		}
		break;
	case Picker_ObjType::StatActor:
		{
			if (auto statInfo = ED_StatInfo(ed, tile))
			{
				img = ED_ExtSprImg(ed, statInfo->picnum.v, statInfo->nbMrkId);
				if (img != NULL)
				{
					tile = -1;
					break;
				}
			}
		}
		tile = ED_StatInfoPickerTile(ed, tile);
		if (tile == -1 && img == NULL)
		{
			std::string name;
			ED_StatInfoPicNum(ed, origtile, name);
			img = captionImg(name);
		}
		break;
	case Picker_ObjType::EnemyActor:
		{
			std::string name;
			if (auto spawn = ED_Spawn(ed, tile))
			{
				img = ED_ExtSprImg(ed, spawn->startState.v, spawn->nbMrkId);
				if (img != NULL)
				{
					tile = -1;
					break;
				}
			}
		}
		tile = ED_SpawnPickerTile(ed, tile);
		break;
	case Picker_ObjType::Door:
		{
			bool transparent = false;
			const int doorMapTile = DOORTILE_FIRST + tile * 2 + 1;
			img = priv.tileViewer->getDoorImg(doorMapTile,
				deln(getDoorThemeTile), transparent);
			tile = -1;
		}
		break;
	case Picker_ObjType::Area:
		if (tile >= NUMAREAS)
		{
			tile = -1;
		}
		else
		{
            if (priv.useExternalLoader)
            {
                img = ED_ExtTextureImg(ed, tile, std::nullopt, true);
            }
            if (img != NULL)
            {
                tile = -1;
                break;
            }
			tile = PMSpriteStart;
		}
		break;
	case Picker_ObjType::ColorIndex:
		if (tile < 256)
		{
			if (priv.colorIndexImgs[tile] == NULL)
			{
				source = lwlib_CallocMany(byte, 
					TEXTURESIZE * TEXTURESIZE);
				memset(source, tile, TEXTURESIZE * TEXTURESIZE);
				img = new Img();
				img->fromSource(source, TEXTURESIZE, 
					TEXTURESIZE, 1, TEXTURESIZE, true, priv.palette);
#ifdef SDL_TRUE_COLOR
				img->expandPalette(true);
#endif
				priv.colorIndexImgs[tile] = img;
			}
			img = priv.colorIndexImgs[tile];
		}
		tile = -1;
		break;
        case Picker_ObjType::Tileset: {
            const auto &imgs = *(priv.tilesetPreviewPtr);
            auto it = priv.tilesetPreviewPtr->find(tile);
            if (it == std::end(imgs))
                return img;
            img = it->second;
            tile = -1;
        }
        break;
        }

	if (tile != -1)
	{
		img = priv.tileViewer->getTileImg(tile);
	}

	return img;
}

void Picker::drawTile(int tile, int cx, int cy, int sw, int sh)
{
	Gl *gl;
	Img_t img;

	gl = priv.gl;

	const bool transparent = (priv.curObjType == Picker_ObjType::Tileset ||
		priv.curObjType == Picker_ObjType::Door);

	img = getTileImg(tile);
	if (img != NULL)
	{
		img->drawScaled(gl, cx, cy, sw, sh, transparent, 0);
	}
}

void Picker::drawTileInfo()
{
	int tile;
	lwlib_String_t infoStr;
	lwlib_String_t tmpStr[3];
	ED_StatInfo_t *statInfo;
    short maptile;

	priv.tileInfoBuffer[0] = '\0';

	if (priv.edit->isActive())
	{
		return;
	}

	tile = priv.tileSelector;

	lwlib_Zero(infoStr);

	switch (priv.curObjType)
	{
	case Picker_ObjType::Wall:
		lwlib_Snprintf(infoStr, "wall: %d\n", tile);

        maptile = tile;
        if (ED_NbRemapTile(ed, maptile, true, false))
        {
            lwlib_Copy(tmpStr[0], infoStr);
            lwlib_Snprintf(tmpStr[1], "nbtile = \"%s\"\n", 
                           lwlib::NbInfoEnums_TileInfoId_Str[maptile]);
            lwlib_Snprintf(infoStr, "%s%s", tmpStr[0].v, tmpStr[1].v);
        }
		break;
	case Picker_ObjType::Floor:
		lwlib_Snprintf(infoStr, "floor: %d", tile);
		break;
	case Picker_ObjType::Ceiling:
		lwlib_Snprintf(infoStr, "ceiling: %d", tile);
		break;
	case Picker_ObjType::WallPatch:
		lwlib_Snprintf(infoStr, "wall patch: %d", tile);
		break;
	case Picker_ObjType::StatActor:
		lwlib_Snprintf(infoStr, "static actor: %d\n", tile);

		statInfo = &ED_STATINFO[tile];
		lwlib_Copy(tmpStr[0], infoStr);
		lwlib_Snprintf(tmpStr[1], "sprite = %d\n", ED_SPR(statInfo->picnum));
		lwlib_Snprintf(tmpStr[2], "name = \"%s\"\n", statInfo->name.v);
		lwlib_Snprintf(infoStr, "%s%s%s", tmpStr[0].v, tmpStr[1].v, tmpStr[2].v);
		break;
	case Picker_ObjType::EnemyActor:
		lwlib_Snprintf(infoStr, "%s", 
			ED_SpawnPickerInfoString(ed, tile).v);
		break;
	case Picker_ObjType::Door:
		lwlib_Snprintf(infoStr, "door: %d", tile);
		break;
	case Picker_ObjType::Area:
		lwlib_Snprintf(infoStr, "area: %d\n", tile);

        maptile = tile;
        if (ED_NbRemapTile(ed, maptile, false, true))
        {
            lwlib_Copy(tmpStr[0], infoStr);
            lwlib_Snprintf(tmpStr[1], "nbtile = \"%s\"\n", 
                           lwlib::NbInfoEnums_TileInfoId_Str[maptile]);
            lwlib_Snprintf(infoStr, "%s%s", tmpStr[0].v, tmpStr[1].v);
        }

#if 0 // not needed anymore
		if (tile < surpriseatk_max)
		{
			lwlib_Copy(tmpStr[0], infoStr);
			lwlib_Snprintf(tmpStr[1], "surpriseatk = \"%s\"\n", 
				surpriseatktype_Str[tile]);
			lwlib_Snprintf(infoStr, "%s%s", tmpStr[0].v, tmpStr[1].v);
		}

		if (tile < villager_max)
		{
			lwlib_Copy(tmpStr[0], infoStr);
			lwlib_Snprintf(tmpStr[1], "villager = \"%s\"\n", 
				villagertype_Str[tile]);
			lwlib_Snprintf(infoStr, "%s%s", tmpStr[0].v, tmpStr[1].v);
		}
#endif
		break;
	case Picker_ObjType::ColorIndex:
		lwlib_Snprintf(infoStr, "color index: %d (0x%02X)\n", tile, tile);

		lwlib_Copy(tmpStr[0], infoStr);
		lwlib_Snprintf(tmpStr[1], "(r,g,b) = (%d,%d,%d)\n", 
			gamepal[tile].r, gamepal[tile].g, gamepal[tile].b);
		lwlib_Snprintf(infoStr, "%s%s", tmpStr[0].v, tmpStr[1].v);
		break;
	case Picker_ObjType::Tileset:
		lwlib_Snprintf(infoStr, "tileset: %d", tile);
		break;
	}

	lwlib_Copy(priv.tileInfoBuffer, infoStr);

#ifndef USE_IMGUI
	if (priv.tileInfoBuffer[0] != '\0')
	{
		priv.font->printPosFit(vec2i(0, 0), priv.tileInfoBuffer);
	}
#endif
}

void Picker::handleObjMove()
{

	if (priv.objMove == 0)
	{
		return;
	}

	priv.tileSelector = ED_MoveStatInfo(ed, priv.tileSelector, 
		priv.objMove);
	priv.objMove = 0;
}

static void lwlib_Picker_CommandSet_AddToEdit(
	Picker_CommandSet_t *commandSet, Edit *edit)
{
	lwlib_Edit_AddGroup(edit, "wall",
		commandSet->wall->addToEdit(edit));
	lwlib_Edit_AddGroup(edit, "floor",
		commandSet->floor->addToEdit(edit));
	lwlib_Edit_AddGroup(edit, "ceiling",
		commandSet->ceiling->addToEdit(edit));
	lwlib_Edit_AddGroup(edit, "wallPatch",
		commandSet->wallPatch->addToEdit(edit));
	lwlib_Edit_AddGroup(edit, "statActor",
		commandSet->statActor->addToEdit(edit));
	lwlib_Edit_AddGroup(edit, "enemyActor",
		commandSet->enemyActor->addToEdit(edit));
	lwlib_Edit_AddGroup(edit, "door",
		commandSet->door->addToEdit(edit));
	lwlib_Edit_AddGroup(edit, "area",
		commandSet->area->addToEdit(edit));
	lwlib_Edit_AddGroup(edit, "colorIndex",
		commandSet->colorIndex->addToEdit(edit));
	lwlib_Edit_AddGroup(edit, "tileset",
		commandSet->tileset->addToEdit(edit));
	lwlib_Edit_AddGroup(edit, "nextPage",
		commandSet->nextPage->addToEdit(edit));
	lwlib_Edit_AddGroup(edit, "prevPage",
		commandSet->prevPage->addToEdit(edit));
	lwlib_Edit_AddGroup(edit, "mapToolPending",
		commandSet->mapToolPending->addToEdit(edit));
	lwlib_Edit_AddGroup(edit, "moveLeft",
		commandSet->moveLeft->addToEdit(edit));
	lwlib_Edit_AddGroup(edit, "moveRight",
		commandSet->moveRight->addToEdit(edit));
	lwlib_Edit_AddGroup(edit, "moveDown",
		commandSet->moveDown->addToEdit(edit));
	lwlib_Edit_AddGroup(edit, "moveUp",
		commandSet->moveUp->addToEdit(edit));
}

Picker::Picker(
	lwlib_Keys_t keys,
	Gl *gl,
	Font *font,
	Edit *edit,
	TileViewer *tileViewer,
	Mouse_t mouse,
	SDL_Color *palette,
	Picker_DelegateAPI_t delegateAPI,
	const TilesetPreview& tilesetPreview
	)
{
	lwlib_Zero(priv);

	priv.keys = keys;
	priv.gl = gl;
	priv.font = font;
	priv.edit = edit;
	priv.tileViewer = tileViewer;
	priv.mouse = mouse;
	priv.palette = palette;
	priv.delegateAPI = delegateAPI;
	priv.tilesAcross = 4;
	priv.tilesDown = 1;
	priv.tileMoveSensitivity = 0.005;
	priv.tileCursorSize = 0.2;
    priv.useExternalLoader = true;
    priv.tilesetPreviewPtr = &tilesetPreview;
	priv.commandSet.wall = new Command();
	vec_push(priv.commandSet.all, CommandPtr_t,
		priv.commandSet.wall);
	priv.commandSet.floor = new Command();
	vec_push(priv.commandSet.all, CommandPtr_t,
		priv.commandSet.floor);
	priv.commandSet.ceiling = new Command();
	vec_push(priv.commandSet.all, CommandPtr_t,
		priv.commandSet.ceiling);
	priv.commandSet.wallPatch = new Command();
	vec_push(priv.commandSet.all, CommandPtr_t,
		priv.commandSet.wallPatch);
	priv.commandSet.statActor = new Command();
	vec_push(priv.commandSet.all, CommandPtr_t,
		priv.commandSet.statActor);
	priv.commandSet.enemyActor = new Command();
	vec_push(priv.commandSet.all, CommandPtr_t,
		priv.commandSet.enemyActor);
	priv.commandSet.door = new Command();
	vec_push(priv.commandSet.all, CommandPtr_t,
		priv.commandSet.door);
	priv.commandSet.area = new Command();
	vec_push(priv.commandSet.all, CommandPtr_t,
		priv.commandSet.area);
	priv.commandSet.colorIndex = new Command();
	vec_push(priv.commandSet.all, CommandPtr_t,
		priv.commandSet.colorIndex);
	priv.commandSet.tileset = new Command();
	vec_push(priv.commandSet.all, CommandPtr_t,
		priv.commandSet.tileset);
	priv.commandSet.nextPage = new Command();
	vec_push(priv.commandSet.all, CommandPtr_t,
		priv.commandSet.nextPage);
	priv.commandSet.prevPage = new Command();
	vec_push(priv.commandSet.all, CommandPtr_t,
		priv.commandSet.prevPage);
	priv.commandSet.mapToolPending = new Command();
	vec_push(priv.commandSet.all, CommandPtr_t,
		priv.commandSet.mapToolPending);
	priv.commandSet.moveLeft = new Command();
	vec_push(priv.commandSet.all, CommandPtr_t,
		priv.commandSet.moveLeft);
	priv.commandSet.moveRight = new Command();
	vec_push(priv.commandSet.all, CommandPtr_t,
		priv.commandSet.moveRight);
	priv.commandSet.moveDown = new Command();
	vec_push(priv.commandSet.all, CommandPtr_t,
		priv.commandSet.moveDown);
	priv.commandSet.moveUp = new Command();
	vec_push(priv.commandSet.all, CommandPtr_t,
		priv.commandSet.moveUp);
}

Picker::~Picker()
{
	int i;
	for (i = 0; i < 256; i++)
	{
		delete priv.colorIndexImgs[i];
	}
	vec_repeat(priv.commandSet.all, CommandPtr_t, delete x);
	vec_free(priv.commandSet.all, CommandPtr_t);
}

void Picker::addToEdit(Edit *edit)
{

	edit->addItem_int("tileSelector", &priv.tileSelector);
	edit->addItem_int("tilesAcross", &priv.tilesAcross);
	edit->addItem_int("tilesDown", &priv.tilesDown);
	edit->addItem_enum("objType",
		(int *)&priv.objType, Picker_ObjType_Str,
		NULL, Picker_ObjType_StrCount);
	lwlib_Edit_AddGroup(edit, "commandSet", 
		lwlib_Picker_CommandSet_AddToEdit(&priv.commandSet, edit));
}

void Picker::updateEdit(Edit *edit)
{
	edit->addItem_int("objMove", &priv.objMove);
	edit->setItemEnabled("objMove", priv.curObjType == 
		Picker_ObjType::StatActor);
	edit->addItem_bool("useExternalLoader", &priv.useExternalLoader);
}

void Picker::updateFrame()
{
	int i;
	int goRight, goLeft, goUp, goDown;
	int tileSelector;
	int nw, nh;
	int tilesPerPage;
	int page, cell;
	Point2i mouseMove;

	handleObjMove();

	if (priv.curObjType != priv.objType)
	{
		priv.curObjType = priv.objType;
		priv.tileSelector = 0;
	}

	if (priv.commandSet.wall->pending())
	{
		priv.objType = Picker_ObjType::Wall;
	}
	if (priv.commandSet.floor->pending())
	{
		priv.objType = Picker_ObjType::Floor;
	}
	if (priv.commandSet.ceiling->pending())
	{
		priv.objType = Picker_ObjType::Ceiling;
	}
	if (priv.commandSet.wallPatch->pending())
	{
		priv.objType = Picker_ObjType::WallPatch;
	}
	if (priv.commandSet.statActor->pending())
	{
		priv.objType = Picker_ObjType::StatActor;
	}
	if (priv.commandSet.enemyActor->pending())
	{
		priv.objType = Picker_ObjType::EnemyActor;
	}
	if (priv.commandSet.door->pending())
	{
		priv.objType = Picker_ObjType::Door;
	}
	if (priv.commandSet.area->pending())
	{
		priv.objType = Picker_ObjType::Area;
	}
	if (priv.commandSet.colorIndex->pending())
	{
		priv.objType = Picker_ObjType::ColorIndex;
	}
	if (priv.commandSet.tileset->pending())
	{
		priv.objType = Picker_ObjType::Tileset;
	}

	if (!priv.edit->isActive())
	{
		const bool imguiCapturesMouse = Imgui::wantsCaptureMouse();
		if (imguiCapturesMouse && priv.mouse->isCursorCentred())
		{
			priv.mouse->freeCursorMode();
		}
		else if (!imguiCapturesMouse && !priv.mouse->isCursorCentred())
		{
			priv.mouse->centreCursorMode();
		}

		vec_repeat(priv.commandSet.all, CommandPtr_t,
			x->processEvents(priv.keys, priv.mouse));

		mouseMove = imguiCapturesMouse ? vec2i_zero() : priv.mouse->getMove();
	}
	else
	{
		mouseMove = vec2i_zero();
	}

	for (i = 0; i < 2; i++)
	{
		if (lwlib_C(mouseMove, i) == 0)
		{
			continue;
		}

		lwlib_C(priv.tileMove, i) += (double)lwlib_C(mouseMove, i) *
			priv.tileMoveSensitivity;
		while (lwlib_C(priv.tileMove, i) >= 1.0)
		{
			lwlib_C(priv.tilePos, i)++;
			lwlib_C(priv.tileMove, i)--;
		}
		while (lwlib_C(priv.tileMove, i) < 0.0)
		{
			lwlib_C(priv.tilePos, i)--;
			lwlib_C(priv.tileMove, i)++;
		}
	}

	tileSelector = priv.tileSelector;
	nw = lwlib_CLIP(priv.tilesAcross, 1, LWLIB_PICKER_MAXACROSS - 1);
	nh = lwlib_CLIP(priv.tilesDown, 1, LWLIB_PICKER_MAXDOWN - 1);
	tilesPerPage = nw * nh;
	page = tileSelector / tilesPerPage;
	cell = tileSelector % tilesPerPage;

	goRight = goLeft = goUp = goDown = 0;

	if (lwlib_X(priv.tilePos) > 0)
	{
		goRight += lwlib_X(priv.tilePos);
	}
	if (lwlib_X(priv.tilePos) < 0)
	{
		goLeft -= lwlib_X(priv.tilePos);
	}
	if (lwlib_Y(priv.tilePos) > 0)
	{
		goDown += lwlib_Y(priv.tilePos);
	}
	if (lwlib_Y(priv.tilePos) < 0)
	{
		goUp -= lwlib_Y(priv.tilePos);
	}

	priv.tilePos = vec2i_zero();

	if (priv.commandSet.moveLeft->pending())
	{
		goLeft++;
	}
	if (priv.commandSet.moveRight->pending())
	{
		goRight++;
	}
	if (priv.commandSet.moveDown->pending())
	{
		goDown++;
	}
	if (priv.commandSet.moveUp->pending())
	{
		goUp++;
	}

	while (goRight)
	{
		if ((cell % nw) == nw - 1)
		{
			tileSelector = (page + 1) * tilesPerPage + ((cell / nw) * nw);
		}
		else
		{
			tileSelector++;
		}
		goRight--;
	}

	while (goLeft)
	{
		if ((cell % nw) == 0)
		{
			tileSelector = (page - 1) * tilesPerPage + ((cell / nw) * nw + nw - 1);
		}
		else
		{
			tileSelector--;
		}
		goLeft--;
	}

	while (goDown)
	{
		tileSelector += nw;
		goDown--;
	}

	while (goUp)
	{
		tileSelector -= nw;
		goUp--;
	}

	if (priv.commandSet.nextPage->pending())
	{
		tileSelector += tilesPerPage;
	}

	if (priv.commandSet.prevPage->pending())
	{
		tileSelector -= tilesPerPage;
	}

	if (priv.commandSet.mapToolPending->pending())
	{
		priv.mapToolPending = true;
	}

	//Img_t img = getTileImg(tileSelector);
	//if (img != NULL)
	if (tileSelector >= 0)
	{
		priv.tileSelector = tileSelector;
	}
}

void Picker::draw(Gl *gl)
{
	int x, y;
	int sw, sh, cx, cy;
	int nw, nh;
	int bw, bh;
	int px, py;
	int tileStart, tileRem;

	nw = lwlib_CLIP(priv.tilesAcross, 1, LWLIB_PICKER_MAXACROSS - 1);
	nh = lwlib_CLIP(priv.tilesDown, 1, LWLIB_PICKER_MAXDOWN - 1);

	sw = priv.gl->getWidth();
	sh = priv.gl->getHeight();

	bw = (int)(LWLIB_PICKER_BORDER * (double)sw);
	bh = (int)(LWLIB_PICKER_BORDER * (double)sh);

	cx = (sw / 2);
	cy = (sh / 2);

	sw = TEXTURESIZE * (param_largefont ? 2 : 1);
	cx = cx - (sw + 2 * bw) * nw / 2;

	sh = TEXTURESIZE * (param_largefont ? 2 : 1);
	cy = cy - (sh + 2 * bh) * nh / 2;

	tileStart = (priv.tileSelector / (nw * nh)) * (nw * nh);
	tileRem = priv.tileSelector % (nw * nh);

	for (x = 0; x < nw; x++)
	{
		for (y = 0; y < nh; y++)
		{
			px = cx + (sw + 2 * bw) * x + bw;
			py = cy + (sh + 2 * bh) * y + bh;

			if (y * nw + x == tileRem)
			{
				priv.gl->drawBox(px - bw, 
					py - bh, sw + 2 * bw, 
					sh + 2 * bh, GAMEPAL_RGBA(LWLIB_PICKER_RED, 0), false, 0);
			}

			drawTile(tileStart + y * nw + x, px, py, sw, sh);

			if (y * nw + x == tileRem)
			{
				priv.gl->drawBox(px - bw + (lwlib_X(priv.tileMove) * sw),
					py - bh + (lwlib_Y(priv.tileMove) * sh), 
					priv.tileCursorSize * sw, 
					priv.tileCursorSize * sh, 
					GAMEPAL_RGBA(LWLIB_PICKER_BLUE, 0), false, 0);
			}
		}
	}

	drawTileInfo();

	if (!priv.edit->isActive())
	{
	}
}

void Picker::drawImgui()
{
#ifdef USE_IMGUI
	Imgui::setNextToolWindowGeometryFromRight(262.0f, 44.0f, ImVec2(250.0f, 0.0f),
		ImVec2(220.0f, 240.0f), ImVec2(320.0f, 480.0f));
	if (!ImGui::Begin("Picker controls##picker"))
	{
		ImGui::End();
		Imgui::drawStatusBar(priv.tileInfoBuffer);
		return;
	}

	ImGui::Text("%s  |  Tile %d", Picker_ObjType_Str[priv.objType], priv.tileSelector);
	if (ImGui::BeginTable("types", 2, ImGuiTableFlags_SizingStretchSame))
	{
		const struct
		{
			const char *label;
			Command *command;
		} types[] = {
			{"Wall", priv.commandSet.wall}, {"Floor", priv.commandSet.floor},
			{"Ceiling", priv.commandSet.ceiling}, {"Wall patch", priv.commandSet.wallPatch},
			{"Static actor", priv.commandSet.statActor}, {"Enemy actor", priv.commandSet.enemyActor},
			{"Door", priv.commandSet.door}, {"Area", priv.commandSet.area},
			{"Color index", priv.commandSet.colorIndex}, {"Tileset", priv.commandSet.tileset},
		};
		for (const auto &type : types)
		{
			ImGui::TableNextColumn();
			Picker_ImguiCommandButton(type.label, type.command);
		}
		ImGui::EndTable();
	}

	if (ImGui::BeginTable("navigation", 2, ImGuiTableFlags_SizingStretchSame))
	{
		ImGui::TableNextColumn();
		Picker_ImguiCommandButton("Previous page", priv.commandSet.prevPage);
		ImGui::TableNextColumn();
		Picker_ImguiCommandButton("Next page", priv.commandSet.nextPage);
		ImGui::TableNextColumn();
		Picker_ImguiCommandButton("Move left", priv.commandSet.moveLeft);
		ImGui::TableNextColumn();
		Picker_ImguiCommandButton("Move right", priv.commandSet.moveRight);
		ImGui::TableNextColumn();
		Picker_ImguiCommandButton("Move up", priv.commandSet.moveUp);
		ImGui::TableNextColumn();
		Picker_ImguiCommandButton("Move down", priv.commandSet.moveDown);
		ImGui::EndTable();
	}

	Picker_ImguiCommandButton("Return to map", priv.commandSet.mapToolPending);
	ImGui::End();
	Imgui::drawStatusBar(priv.tileInfoBuffer);
#endif
}

bool Picker::drawMapToolImgui()
{
	bool selectionChanged = false;
#ifdef USE_IMGUI
	static char filter[128] = {};
	const struct
	{
		Picker_ObjType::e type;
		const char *label;
	} types[] = {
		{Picker_ObjType::Wall, "Walls"},
		{Picker_ObjType::Floor, "Floors"},
		{Picker_ObjType::Ceiling, "Ceilings"},
		{Picker_ObjType::WallPatch, "Wall patches"},
		{Picker_ObjType::StatActor, "Static actors"},
		{Picker_ObjType::EnemyActor, "Enemies"},
		{Picker_ObjType::Door, "Doors"},
		{Picker_ObjType::Area, "Areas"},
		{Picker_ObjType::ColorIndex, "Color indices"},
		{Picker_ObjType::Tileset, "Tilesets"},
	};
	const char *selectedTypeLabel = Picker_ObjType_Str[priv.objType];
	const bool supportsFloorCeilingPlanes = ED_MapPlanes(ed) >= 3;
	for (const auto &type : types)
	{
		if (type.type == priv.objType)
		{
			selectedTypeLabel = type.label;
			break;
		}
	}

	Imgui::setNextToolWindowGeometry(ImVec2(10.0f, 44.0f), ImVec2(390.0f, 520.0f),
		ImVec2(280.0f, 240.0f), ImVec2(520.0f, 760.0f));
	if (!ImGui::Begin("Picker##maptool"))
	{
		ImGui::End();
		return false;
	}

	const int categoryColumns = lwlib_CLIP(
		(int)(ImGui::GetContentRegionAvail().x / 54.0f), 1, 6);
	if (ImGui::BeginTable("pickerCategories", categoryColumns,
		ImGuiTableFlags_SizingStretchSame))
	{
		for (const auto &type : types)
		{
			if (!supportsFloorCeilingPlanes &&
				(type.type == Picker_ObjType::Floor || type.type == Picker_ObjType::Ceiling))
				continue;
			const bool selected = type.type == priv.objType;
			ImGui::TableNextColumn();
			ImGui::PushID((int)type.type);
			if (selected)
			{
				const ImVec4 activeColor = ImGui::GetStyleColorVec4(ImGuiCol_ButtonActive);
				ImGui::PushStyleColor(ImGuiCol_Button, activeColor);
				ImGui::PushStyleColor(ImGuiCol_ButtonHovered, activeColor);
				ImGui::PushStyleColor(ImGuiCol_ButtonActive, activeColor);
			}
			const bool activated = ImGui::Button("##category", ImVec2(48.0f, 48.0f));
			const ImVec2 buttonMin = ImGui::GetItemRectMin();
			Picker_DrawPlaceholderIcon(ImGui::GetWindowDrawList(), type.type,
				ImVec2(buttonMin.x + 7.0f, buttonMin.y + 7.0f));
			if (ImGui::IsItemHovered())
				ImGui::SetTooltip("%s", type.label);
			if (activated && !selected)
			{
				priv.objType = type.type;
				priv.curObjType = type.type;
				priv.tileSelector = 0;
				selectedTypeLabel = type.label;
				selectionChanged = true;
			}
			if (selected)
				ImGui::PopStyleColor(3);
			ImGui::PopID();
		}
		ImGui::EndTable();
	}

	ImGui::SetNextItemWidth(-1.0f);
	ImGui::InputTextWithHint("##pickerFilter", "Filter items", filter, sizeof(filter));
	ImGui::Text("Selected: %s %d", selectedTypeLabel, priv.tileSelector);
	ImGui::Separator();

	std::vector<int> items;
	switch (priv.objType)
	{
	case Picker_ObjType::Wall:
		for (int tile = 0; tile < DOORTILE_FIRST; ++tile)
			items.push_back(tile);
		break;
	case Picker_ObjType::Floor:
	case Picker_ObjType::Ceiling:
		for (int tile = 0; tile < PMSpriteStart; ++tile)
			items.push_back(tile);
		break;
	case Picker_ObjType::WallPatch:
		for (int tile = 0; tile <= ED_GetTileInfo(ed)->lastWallPatchActor -
			ED_GetTileInfo(ed)->firstWallPatchActor; ++tile)
			items.push_back(tile);
		break;
	case Picker_ObjType::StatActor:
		for (int tile = 0; ED_StatInfo(ed, tile) != nullptr; ++tile)
			items.push_back(tile);
		break;
	case Picker_ObjType::EnemyActor:
		for (int tile = 0; (size_t)tile < vec_size(ED_Spawns(ed)); ++tile)
			items.push_back(tile);
		break;
	case Picker_ObjType::Door:
		for (int tile = 0; tile < (DOORTILE_LAST - DOORTILE_FIRST + 1) / 2; ++tile)
			items.push_back(tile);
		break;
	case Picker_ObjType::Area:
		for (int tile = 0; tile < NUMAREAS; ++tile)
			items.push_back(tile);
		break;
	case Picker_ObjType::ColorIndex:
		for (int tile = 0; tile < 256; ++tile)
			items.push_back(tile);
		break;
	case Picker_ObjType::Tileset:
		for (const auto &entry : *priv.tilesetPreviewPtr)
			items.push_back((int)entry.first);
		break;
	}

	const float itemWidth = 84.0f;
	const float imageSide = 64.0f;
	const int columns = lwlib_MAX(1, (int)(ImGui::GetContentRegionAvail().x / itemWidth));
	if (ImGui::BeginChild("pickerItems", ImVec2(0.0f, 0.0f), ImGuiChildFlags_Borders))
	{
		if (ImGui::BeginTable("pickerGrid", columns, ImGuiTableFlags_SizingStretchSame))
		{
			for (const int item : items)
			{
				Img_t img = getTileImg(item);
				if (img == nullptr)
					continue;

				std::string label;
				switch (priv.objType)
				{
				case Picker_ObjType::Wall: label = "Wall " + std::to_string(item); break;
				case Picker_ObjType::Floor: label = "Floor " + std::to_string(item); break;
				case Picker_ObjType::Ceiling: label = "Ceiling " + std::to_string(item); break;
				case Picker_ObjType::WallPatch: label = "Patch " + std::to_string(item); break;
				case Picker_ObjType::StatActor:
					if (ED_StatInfo_t *info = ED_StatInfo(ed, item))
						label = std::string(info->name.v) + " (" + std::to_string(item) + ")";
					break;
				case Picker_ObjType::EnemyActor:
					if (ED_Spawn_t *spawn = ED_Spawn(ed, item))
						label = std::string(spawn->enemyName.v) + " (" + std::to_string(item) + ")";
					break;
				case Picker_ObjType::Door: label = "Door " + std::to_string(item); break;
				case Picker_ObjType::Area: label = "Area " + std::to_string(item); break;
				case Picker_ObjType::ColorIndex: label = "Color " + std::to_string(item); break;
				case Picker_ObjType::Tileset: label = "Tileset " + std::to_string(item); break;
				}
				if (label.empty())
					label = std::to_string(item);
				if (filter[0] != '\0' && label.find(filter) == std::string::npos &&
					std::to_string(item).find(filter) == std::string::npos)
					continue;

				ImGui::TableNextColumn();
				ImGui::PushID(item);
				img->refreshTex(priv.gl);
				const float scale = lwlib_MIN(imageSide / (float)img->getWidth(),
					imageSide / (float)img->getHeight());
				const ImVec2 imageSize(img->getWidth() * scale, img->getHeight() * scale);
				const ImTextureRef texture((ImTextureID)(uintptr_t)img->texId());
				const bool selected = item == priv.tileSelector;
				if (selected)
					ImGui::PushStyleColor(ImGuiCol_Button,
						ImGui::GetStyleColorVec4(ImGuiCol_ButtonActive));
				if (ImGui::ImageButton("##preview", texture, imageSize))
				{
					selectionChanged = selectionChanged ||
						priv.curObjType != priv.objType || priv.tileSelector != item;
					priv.curObjType = priv.objType;
					priv.tileSelector = item;
				}
				if (selected)
					ImGui::PopStyleColor();
				ImGui::TextWrapped("%s", label.c_str());
				ImGui::PopID();
			}
			ImGui::EndTable();
		}
	}
	ImGui::EndChild();
	ImGui::End();
#endif
	return selectionChanged;
}

bool Picker::mapToolPending()
{
	bool pending;

	pending = priv.mapToolPending;
	if (pending)
	{
		priv.mapToolPending = false;
	}

	return pending;
}

int Picker::tileSelector()
{
	return priv.tileSelector;
}

Picker_ObjType::e Picker::getObjType()
{
	return priv.curObjType;
}
