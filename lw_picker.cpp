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
#include <fstream>
#include <sstream>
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
	"BoundItems",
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

Img_t Picker::getTileImg(int tile, Picker_ObjType::e type)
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

	switch (type)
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
    case Picker_ObjType::BoundItems:
        tile = -1;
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

	img = getTileImg(tile, priv.curObjType);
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
	case Picker_ObjType::BoundItems:
		lwlib_Snprintf(infoStr, "bound items");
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
	const TilesetPreview& tilesetPreview,
	const std::filesystem::path &programDataPath,
	const std::filesystem::path &gameSpecificDataPath
	)
{
	lwlib_Zero(priv);
	priv.enemySkillFilter = -1;
	priv.enemyDirectionFilter = -1;
	persistedObjType = priv.objType;
	for (int i = 0; i < 9; ++i)
		priv.boundItemTypes[i] = -1;
	boundItemsPath = std::filesystem::current_path() / ".editor" /
		"picker-bindings.txt";
	legacyBoundItemsPath = gameSpecificDataPath / "picker-bindings.txt";

	priv.keys = keys;
	priv.gl = gl;
	priv.font = font;
	priv.edit = edit;
	priv.tileViewer = tileViewer;
	priv.mouse = mouse;
	priv.palette = palette;
	priv.delegateAPI = delegateAPI;
	priv.imguiOpen = Imgui::initialPickerToolPanelVisible();
	priv.tilesAcross = 4;
	priv.tilesDown = 1;
	priv.tileMoveSensitivity = 0.005;
	priv.tileCursorSize = 0.2;
    priv.useExternalLoader = true;
    priv.tilesetPreviewPtr = &tilesetPreview;
	const char *iconNames[] = {
		"wall", "floor", "ceiling", "wall_patch", "static_actor",
		"enemy", "door", "area", "color_index", "tileset",
	};
	for (int i = 0; i < (int)lwlib_CountArray(iconNames); ++i)
	{
		const auto iconPath = programDataPath / "editor" / "textures" / "ui" / "picker" /
			(std::string(iconNames[i]) + ".tga");
		const std::string iconPathString = iconPath.string();
		priv.categoryIcons[i] = Img::load(iconPathString.c_str());
	}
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
	for (i = 0; i < (int)lwlib_CountArray(priv.categoryIcons); i++)
	{
		delete priv.categoryIcons[i];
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

	if (priv.objType != Picker_ObjType::BoundItems && priv.curObjType != priv.objType)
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
	if (priv.objType != persistedObjType)
		saveBoundItems();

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
	imgui();
	Imgui::drawStatusBar(priv.tileInfoBuffer);
#endif
}

bool Picker::imgui()
{
	bool selectionChanged = false;
	Imgui::setPickerToolPanelVisible(priv.imguiOpen);
#ifdef USE_IMGUI
	priv.imguiHovered = false;
	if (!priv.imguiOpen)
	{
		return false;
	}
	static char filter[128] = {};
	struct PickerItem
	{
		Picker_ObjType::e type;
		int tile;
		int bindingSlot;
	};
	const struct
	{
		Picker_ObjType::e type;
		const char *label;
		ImGuiKey hotkey;
		const char *keyName;
	} types[] = {
		{Picker_ObjType::Wall, "Walls", ImGuiKey_W, "w"},
		{Picker_ObjType::Floor, "Floors", ImGuiKey_F, "f"},
		{Picker_ObjType::Ceiling, "Ceilings", ImGuiKey_C, "c"},
		{Picker_ObjType::WallPatch, "Wall patches", ImGuiKey_P, "p"},
		{Picker_ObjType::StatActor, "Static actors", ImGuiKey_S, "s"},
		{Picker_ObjType::EnemyActor, "Enemies", ImGuiKey_E, "e"},
		{Picker_ObjType::Door, "Doors", ImGuiKey_D, "d"},
		{Picker_ObjType::Area, "Areas", ImGuiKey_A, "a"},
		{Picker_ObjType::ColorIndex, "Color indices", ImGuiKey_I, "i"},
		{Picker_ObjType::Tileset, "Tilesets", ImGuiKey_T, "t"},
		{Picker_ObjType::BoundItems, "Bound items", ImGuiKey_None, nullptr},
	};
	const bool supportsFloorCeilingPlanes = ED_MapPlanes(ed) >= 3;

	if (Imgui::toolPanelsDocked() &&
		!Imgui::toolPanelFloating(Imgui::ToolPanel::Picker))
		Imgui::setNextToolPanelGeometry(Imgui::ToolPanel::Picker);
	else
		Imgui::setNextFloatingToolPanelGeometry(Imgui::ToolPanel::Picker);
	Imgui::pushToolPanelContentInset(Imgui::ToolPanel::Picker);
	const bool pickerWindowVisible = ImGui::Begin("Picker", &priv.imguiOpen,
		Imgui::toolPanelWindowFlags(Imgui::ToolPanel::Picker));
	Imgui::setPickerToolPanelVisible(priv.imguiOpen);
	priv.imguiHovered = ImGui::IsWindowHovered(ImGuiHoveredFlags_RootAndChildWindows);
	const bool pickerHadKeyboardFocus =
		ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows);
	const bool pickerHasActiveMouseInteraction =
		ImGui::IsMouseDown(ImGuiMouseButton_Left) ||
		ImGui::IsMouseReleased(ImGuiMouseButton_Left) ||
		ImGui::IsPopupOpen("", ImGuiPopupFlags_AnyPopupId);
	if (!pickerHasActiveMouseInteraction)
	{
		if (priv.imguiHovered && !pickerHadKeyboardFocus)
			ImGui::SetWindowFocus();
		else if (!priv.imguiHovered && pickerHadKeyboardFocus)
			ImGui::SetWindowFocus(nullptr);
	}
	const bool pickerHasKeyboardFocus =
		ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows);
	if (!pickerWindowVisible)
	{
		ImGui::End();
		Imgui::popToolPanelContentInset();
		return false;
	}

	Imgui::drawToolPanelFloatingControl(Imgui::ToolPanel::Picker);
	std::optional<Picker_ObjType::e> clickedCategory;
	std::optional<Picker_ObjType::e> shortcutCategory;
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
			Img_t icon = type.type == Picker_ObjType::BoundItems ? nullptr :
				priv.categoryIcons[type.type];
			bool activated = false;
			if (icon != nullptr)
			{
				icon->refreshTex(priv.gl);
				const ImTextureRef texture((ImTextureID)(uintptr_t)icon->texId());
				activated = ImGui::ImageButton("##category", texture, ImVec2(40.0f, 40.0f));
			}
			else if (type.type == Picker_ObjType::BoundItems)
			{
				activated = ImGui::Button("1-9", ImVec2(48.0f, 48.0f));
			}
			else
			{
				activated = ImGui::Button("?", ImVec2(48.0f, 48.0f));
			}
			activated = activated || ImGui::IsItemClicked(ImGuiMouseButton_Left);
			if (pickerHasKeyboardFocus && type.hotkey != ImGuiKey_None &&
				ImGui::IsKeyPressed(type.hotkey, false) && !selected)
				shortcutCategory = type.type;
			if (ImGui::IsItemHovered())
			{
				if (type.keyName != nullptr)
					ImGui::SetTooltip("%s (%s)", type.label, type.keyName);
				else
					ImGui::SetTooltip("%s", type.label);
			}
			if (activated && !selected)
				clickedCategory = type.type;
			if (selected)
				ImGui::PopStyleColor(3);
			ImGui::PopID();
		}
		ImGui::EndTable();
	}

	ImGui::SetNextItemWidth(-1.0f);
	ImGui::InputTextWithHint("##pickerFilter", "Filter items", filter, sizeof(filter));
	const bool editingText = ImGui::IsItemActive() || ImGui::GetIO().WantTextInput;
	const auto category = editingText || clickedCategory ? clickedCategory : shortcutCategory;
	if (category)
	{
		priv.objType = *category;
		saveBoundItems();
	}
	if (priv.objType == Picker_ObjType::BoundItems && ImGui::Button("Clear bindings"))
	{
		for (int slot = 0; slot < 9; ++slot)
		{
			priv.boundItemTypes[slot] = -1;
			priv.boundItemTiles[slot] = -1;
		}
		saveBoundItems();
	}
	if (priv.objType == Picker_ObjType::EnemyActor)
	{
		int skillFilterIndex = priv.enemySkillFilter < 0 ? 0 : priv.enemySkillFilter;
		if (ImGui::Combo("Skill", &skillFilterIndex,
			"All\0Easy\0Medium\0Hard\0"))
		{
			priv.enemySkillFilter = skillFilterIndex == 0 ? -1 : skillFilterIndex;
			saveBoundItems();
		}
		int directionFilterIndex = priv.enemyDirectionFilter < 0 ? 0 :
			priv.enemyDirectionFilter == 8 ? 5 : priv.enemyDirectionFilter + 1;
		if (ImGui::Combo("Direction", &directionFilterIndex,
			"All\0East\0North\0West\0South\0No direction\0"))
		{
			priv.enemyDirectionFilter = directionFilterIndex == 0 ? -1 :
				directionFilterIndex == 5 ? 8 : directionFilterIndex - 1;
			saveBoundItems();
		}
	}
	ImGui::Text("Selected: %s %d", Picker_ObjType_Str[priv.curObjType], priv.tileSelector);
	ImGui::TextDisabled("Hover or select an item, then press 1-9 to bind it.");
	ImGui::Separator();

	std::vector<PickerItem> items;
	auto appendItems = [&](Picker_ObjType::e type, int tile) {
		items.push_back({type, tile, -1});
	};
	switch (priv.objType)
	{
	case Picker_ObjType::Wall:
		for (int tile = 1; tile < DOORTILE_FIRST; ++tile)
		{
			if (horizwall[tile] >= DOORWALL &&
				ED_ExtTextureImg(ed, tile, std::nullopt) == nullptr)
				continue;
			appendItems(Picker_ObjType::Wall, tile);
		}
		break;
	case Picker_ObjType::Floor:
	case Picker_ObjType::Ceiling:
		for (int tile = 0; tile < PMSpriteStart; ++tile)
			appendItems(priv.objType, tile);
		break;
	case Picker_ObjType::WallPatch:
		for (int tile = 0; tile <= ED_GetTileInfo(ed)->lastWallPatchActor -
			ED_GetTileInfo(ed)->firstWallPatchActor; ++tile)
			appendItems(Picker_ObjType::WallPatch, tile);
		break;
	case Picker_ObjType::StatActor:
		for (int tile = 0; ED_StatInfo(ed, tile) != nullptr; ++tile)
			appendItems(Picker_ObjType::StatActor, tile);
		break;
	case Picker_ObjType::EnemyActor:
		for (int tile = 0; (size_t)tile < vec_size(ED_Spawns(ed)); ++tile)
		{
			ED_Spawn_t *spawn = ED_Spawn(ed, tile);
			if (spawn != nullptr && (priv.enemySkillFilter < 0 ||
				spawn->skill == priv.enemySkillFilter) &&
				(priv.enemyDirectionFilter < 0 ||
				spawn->dir == priv.enemyDirectionFilter))
				appendItems(Picker_ObjType::EnemyActor, tile);
		}
		break;
	case Picker_ObjType::Door:
		for (int tile = 0; tile < (DOORTILE_LAST - DOORTILE_FIRST + 1) / 2; ++tile)
			appendItems(Picker_ObjType::Door, tile);
		break;
	case Picker_ObjType::Area:
		for (int tile = 0; tile < NUMAREAS; ++tile)
			appendItems(Picker_ObjType::Area, tile);
		break;
	case Picker_ObjType::ColorIndex:
		for (int tile = 0; tile < 256; ++tile)
			appendItems(Picker_ObjType::ColorIndex, tile);
		break;
	case Picker_ObjType::Tileset:
		for (const auto &entry : *priv.tilesetPreviewPtr)
			appendItems(Picker_ObjType::Tileset, (int)entry.first);
		break;
	case Picker_ObjType::BoundItems:
		for (int slot = 0; slot < 9; ++slot)
		{
			Picker_ObjType::e type;
			int tile;
			if (getBoundItem(slot, type, tile))
				items.push_back({type, tile, slot});
		}
		break;
	}

	const float itemWidth = 84.0f;
	const float imageSide = 64.0f;
	const int columns = lwlib_MAX(1, (int)(ImGui::GetContentRegionAvail().x / itemWidth));
	bool hasHoveredItem = false;
	Picker_ObjType::e hoveredItemType = priv.curObjType;
	int hoveredItemTile = priv.tileSelector;
	ImGui::PushStyleVar(ImGuiStyleVar_ScrollbarSize, 24.0f);
	ImGui::PushStyleVar(ImGuiStyleVar_GrabMinSize, 48.0f);
	if (ImGui::BeginChild("pickerItems", ImVec2(0.0f, 0.0f), ImGuiChildFlags_Borders))
	{
		if (ImGui::BeginTable("pickerGrid", columns, ImGuiTableFlags_SizingStretchSame))
		{
			for (const PickerItem &item : items)
			{
				Img_t img = getTileImg(item.tile, item.type);
				if (img == nullptr)
					continue;

				std::string label;
				switch (item.type)
				{
				case Picker_ObjType::Wall: label = "Wall " + std::to_string(item.tile); break;
				case Picker_ObjType::Floor: label = "Floor " + std::to_string(item.tile); break;
				case Picker_ObjType::Ceiling: label = "Ceiling " + std::to_string(item.tile); break;
				case Picker_ObjType::WallPatch: label = "Patch " + std::to_string(item.tile); break;
				case Picker_ObjType::StatActor:
					if (ED_StatInfo_t *info = ED_StatInfo(ed, item.tile))
						label = std::string(info->name.v) + " (" + std::to_string(item.tile) + ")";
					break;
				case Picker_ObjType::EnemyActor:
					if (ED_Spawn_t *spawn = ED_Spawn(ed, item.tile))
						label = std::string(spawn->enemyName.v) + " (" + std::to_string(item.tile) + ")";
					break;
				case Picker_ObjType::Door: label = "Door " + std::to_string(item.tile); break;
				case Picker_ObjType::Area: label = "Area " + std::to_string(item.tile); break;
				case Picker_ObjType::ColorIndex: label = "Color " + std::to_string(item.tile); break;
				case Picker_ObjType::Tileset: label = "Tileset " + std::to_string(item.tile); break;
				case Picker_ObjType::BoundItems: break;
				}
				if (label.empty())
					label = std::to_string(item.tile);
				if (item.bindingSlot >= 0)
					label = std::to_string(item.bindingSlot + 1) + ": " + label;
				if (filter[0] != '\0' && label.find(filter) == std::string::npos &&
					std::to_string(item.tile).find(filter) == std::string::npos)
					continue;

				ImGui::TableNextColumn();
				ImGui::PushID((int)item.type);
				ImGui::PushID(item.tile);
				ImGui::PushID(item.bindingSlot);
				img->refreshTex(priv.gl);
				const float scale = lwlib_MIN(imageSide / (float)img->getWidth(),
					imageSide / (float)img->getHeight());
				const ImVec2 imageSize(img->getWidth() * scale, img->getHeight() * scale);
				const ImTextureRef texture((ImTextureID)(uintptr_t)img->texId());
				const bool selected = item.type == priv.curObjType && item.tile == priv.tileSelector;
				if (selected)
				{
					const ImVec4 activeColor = ImGui::GetStyleColorVec4(ImGuiCol_ButtonActive);
					ImGui::PushStyleColor(ImGuiCol_Button,
						activeColor);
					ImGui::PushStyleColor(ImGuiCol_ButtonHovered, activeColor);
					ImGui::PushStyleColor(ImGuiCol_ButtonActive, activeColor);
				}
				const ImVec2 imageMin = ImGui::GetCursorScreenPos();
				const bool imageActivated = ImGui::ImageButton("##preview", texture, imageSize);
				if (imageActivated || ImGui::IsItemClicked(ImGuiMouseButton_Left))
				{
					selectionChanged = selectionChanged ||
						priv.curObjType != item.type || priv.tileSelector != item.tile;
					priv.curObjType = item.type;
					priv.tileSelector = item.tile;
				}
				if (ImGui::IsItemHovered())
				{
					hasHoveredItem = true;
					hoveredItemType = item.type;
					hoveredItemTile = item.tile;
				}
				std::string boundNumbers;
				for (int slot = 0; slot < 9; ++slot)
				{
					Picker_ObjType::e boundType;
					int boundTile;
					if (getBoundItem(slot, boundType, boundTile) &&
						boundType == item.type && boundTile == item.tile)
					{
						if (!boundNumbers.empty())
							boundNumbers += ",";
						boundNumbers += (char)('1' + slot);
					}
				}
				if (!boundNumbers.empty())
				{
					ImDrawList *drawList = ImGui::GetWindowDrawList();
					const ImVec2 badgeMin(imageMin.x + 3.0f, imageMin.y + 3.0f);
					const ImVec2 badgeTextSize = ImGui::CalcTextSize(boundNumbers.c_str());
					const ImVec2 badgeMax(badgeMin.x + badgeTextSize.x + 8.0f,
						badgeMin.y + badgeTextSize.y + 4.0f);
					drawList->AddRectFilled(badgeMin, badgeMax, IM_COL32(0, 0, 0, 210), 3.0f);
					drawList->AddText(ImVec2(badgeMin.x + 4.0f, badgeMin.y + 2.0f),
						IM_COL32(255, 255, 255, 255), boundNumbers.c_str());
				}
				if (selected)
					ImGui::PopStyleColor(3);
				ImGui::TextWrapped("%s", label.c_str());
				ImGui::PopID();
				ImGui::PopID();
				ImGui::PopID();
			}
			ImGui::EndTable();
		}
	}
	ImGui::EndChild();
	ImGui::PopStyleVar(2);
	if (priv.imguiHovered && !editingText)
	{
		const Picker_ObjType::e bindType = hasHoveredItem ? hoveredItemType : priv.curObjType;
		const int bindTile = hasHoveredItem ? hoveredItemTile : priv.tileSelector;
		for (int slot = 0; slot < 9; ++slot)
		{
			if (ImGui::IsKeyPressed((ImGuiKey)(ImGuiKey_1 + slot)))
				bindItem(slot, bindType, bindTile);
		}
	}
	if (selectionChanged)
		saveBoundItems();
	ImGui::End();
	Imgui::popToolPanelContentInset();
#endif
	return selectionChanged;
}

void Picker::toggleImgui()
{
	priv.imguiOpen = !priv.imguiOpen;
	Imgui::setPickerToolPanelVisible(priv.imguiOpen);
}

bool Picker::imguiOpen() const
{
#ifdef USE_IMGUI
	return priv.imguiOpen;
#else
	return false;
#endif
}

bool Picker::imguiHovered() const
{
#ifdef USE_IMGUI
	return priv.imguiHovered;
#else
	return false;
#endif
}

void Picker::loadPersistedSettings()
{
	loadBoundItems();
}

void Picker::bindItem(int slot, Picker_ObjType::e type, int tile)
{
	if (slot < 0 || slot >= 9 || tile < 0 || type < Picker_ObjType::Wall ||
		type >= Picker_ObjType::BoundItems)
		return;
	for (int i = 0; i < 9; ++i)
	{
		if (i != slot && priv.boundItemTypes[i] == (int)type &&
			priv.boundItemTiles[i] == tile)
			priv.boundItemTypes[i] = -1;
	}
	priv.boundItemTypes[slot] = (int)type;
	priv.boundItemTiles[slot] = tile;
	saveBoundItems();
}

void Picker::loadBoundItems()
{
	std::ifstream file;
	bool migrateLegacy = false;
	std::error_code error;
	if (!std::filesystem::exists(boundItemsPath, error) && !error &&
		legacyBoundItemsPath != boundItemsPath)
	{
		file.open(legacyBoundItemsPath);
		migrateLegacy = static_cast<bool>(file);
	}
	else
	{
		file.open(boundItemsPath);
	}
#ifdef USE_IMGUI
	Picker_ObjType::e selectedType = Picker_ObjType::Wall;
	int selectedTile = -1;
#endif
	std::string line;
	while (std::getline(file, line))
	{
		std::istringstream row(line);
		std::string entryType;
		if (!(row >> entryType))
			continue;

		if (entryType == "enemySkillFilter")
		{
			int filter;
			if (row >> filter && (filter == -1 || (filter >= 1 && filter <= 3)))
				priv.enemySkillFilter = filter;
			continue;
		}
		if (entryType == "enemyDirectionFilter")
		{
			int filter;
			if (row >> filter && (filter == -1 || (filter >= 0 && filter <= 3) ||
				filter == 8))
				priv.enemyDirectionFilter = filter;
			continue;
		}
		if (entryType == "category")
		{
			int type;
			if (row >> type && type >= Picker_ObjType::Wall &&
				type <= Picker_ObjType::BoundItems)
			{
				priv.objType = (Picker_ObjType::e)type;
				if (priv.objType != Picker_ObjType::BoundItems)
					priv.curObjType = priv.objType;
			}
			continue;
		}

#ifdef USE_IMGUI
		if (entryType == "selection")
		{
			int type;
			int tile;
			if (row >> type >> tile && type >= Picker_ObjType::Wall &&
				type < Picker_ObjType::BoundItems && tile >= 0)
			{
				selectedType = (Picker_ObjType::e)type;
				selectedTile = tile;
			}
			continue;
		}
#endif
		int slot;
		int type;
		int tile;
		std::istringstream bindingRow(line);
		if (entryType == "binding")
			bindingRow >> entryType;
		if (bindingRow >> slot >> type >> tile && slot >= 0 && slot < 9 &&
			tile >= 0 && type >= Picker_ObjType::Wall &&
			type < Picker_ObjType::BoundItems)
		{
			priv.boundItemTypes[slot] = type;
			priv.boundItemTiles[slot] = tile;
		}
	}
#ifdef USE_IMGUI
	if (selectedTile >= 0)
	{
		priv.curObjType = selectedType;
		priv.tileSelector = selectedTile;
	}
#endif
	persistedObjType = priv.objType;
	if (migrateLegacy)
		saveBoundItems();
}

void Picker::saveBoundItems()
{
	std::error_code error;
	std::filesystem::create_directories(boundItemsPath.parent_path(), error);
	if (error)
		return;

	std::ofstream file(boundItemsPath, std::ios::trunc);
	if (!file)
		return;
	file << "category " << (int)priv.objType << '\n';
#ifdef USE_IMGUI
	file << "selection " << (int)priv.curObjType << ' ' << priv.tileSelector << '\n';
#endif
	file << "enemySkillFilter " << priv.enemySkillFilter << '\n';
	file << "enemyDirectionFilter " << priv.enemyDirectionFilter << '\n';
	for (int slot = 0; slot < 9; ++slot)
	{
		Picker_ObjType::e type;
		int tile;
		if (getBoundItem(slot, type, tile))
			file << "binding " << slot << ' ' << (int)type << ' ' << tile << '\n';
	}
	persistedObjType = priv.objType;
}

bool Picker::getBoundItem(int slot, Picker_ObjType::e &type, int &tile) const
{
	if (slot < 0 || slot >= 9 || priv.boundItemTypes[slot] < Picker_ObjType::Wall ||
		priv.boundItemTypes[slot] >= Picker_ObjType::BoundItems ||
		priv.boundItemTiles[slot] < 0)
		return false;
	type = (Picker_ObjType::e)priv.boundItemTypes[slot];
	tile = priv.boundItemTiles[slot];
	return true;
}

int Picker::tileSelector()
{
	return priv.tileSelector;
}

Picker_ObjType::e Picker::getObjType()
{
	return priv.curObjType;
}
