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

#include "lw_tileviewer.h"
#include "lw_img.h"
#include "lw_intmap.h"
#include "lw_imgui.h"
#include "wl_def.h"
#ifdef USE_IMGUI
#include <imgui.h>
#endif
#include <filesystem>
using namespace lwlib;

#define LWLIB_TILEVIEWER_BORDER 0.015
#define LWLIB_TILEVIEWER_MAXACROSS 20
#define LWLIB_TILEVIEWER_MAXDOWN 15
#define LWLIB_TILEVIEWER_RED 4

#define lwlib_TileViewer_KeyAction(name) lwlib_TileViewer_KeyAction_ ## name
#define lwlib_TileViewer_KeyAction_MoveUp "k"
#define lwlib_TileViewer_KeyAction_MoveDown "j"
#define lwlib_TileViewer_KeyAction_MoveLeft "h"
#define lwlib_TileViewer_KeyAction_MoveRight "l"
#define lwlib_TileViewer_KeyAction_NextPage "n"
#define lwlib_TileViewer_KeyAction_PrevPage "b"
#define lwlib_TileViewer_KeyAction_JumpToSprites "s"
#define lwlib_TileViewer_KeyAction_JumpToWalls "w"
#define lwlib_TileViewer_KeyAction_JumpToSounds "e"
#define lwlib_TileViewer_KeyPressed(name) lwlib_Keys_CheckEvent(priv.keys, \
	lwlib_TileViewer_KeyAction(name), lwlib_Keys_Event(Pressed))
#define lwlib_TileViewer_KeyReleased(name) lwlib_Keys_CheckEvent(priv.keys, \
	lwlib_TileViewer_KeyAction(name), lwlib_Keys_Event(Released))
#define lwlib_TileViewer_KeyRepeat(name) lwlib_Keys_CheckEvent(priv.keys, \
	lwlib_TileViewer_KeyAction(name), lwlib_Keys_Event(Repeat))
#define lwlib_TileViewer_KeyFastRepeat(name) lwlib_Keys_CheckEvent(priv.keys, \
	lwlib_TileViewer_KeyAction(name), lwlib_Keys_Event(FastRepeat))
#define lwlib_TileViewer_KeyDown(name) lwlib_Keys_CheckEvent(priv.keys, \
	lwlib_TileViewer_KeyAction(name), lwlib_Keys_Event(Down))

typedef lwlib_Byte_t byte;

static void lwlib_TileViewer_ShapeToImage(int shapenum, byte *image)
{
	int x, y, i;
	word *cmdptr;
	t_compshape *shape;
	byte *sprite;
	short *linecmds;

	memset(image, 255, TEXTURESIZE * TEXTURESIZE);

	shape = (t_compshape *)PM_GetSprite(shapenum);
	sprite = (byte *)shape;

	cmdptr = shape->dataofs;
	for (x = shape->leftpix; x <= shape->rightpix; x++)
	{
		linecmds = (short *)(sprite + *cmdptr++);
		for (; *linecmds; linecmds += 3)
		{
			i = linecmds[2] / 2 + linecmds[1];
			for (y = linecmds[2] / 2; y < linecmds[0] / 2; y++, i++)
			{
				image[x * TEXTURESIZE + y] = sprite[i];
			}
		}
	}
}

ED_Sprite_t *TileViewer::selectedSprite()
{
	int spriteNum;
	ED_Sprite_t *sprite;
	ED_SpriteSeq_t *sprites;

	if (priv.tileSelector >= PMSpriteStart && priv.tileSelector < PMSoundStart)
	{
		sprites = ED_Sprites(ed);

		spriteNum = priv.tileSelector - PMSpriteStart;
		if ((size_t)spriteNum < vec_size(*sprites))
		{
			sprite = &vec_at(*sprites, spriteNum);
			return sprite;
		}
	}

	return NULL;
}

void TileViewer::drawTileInfo()
{
	ED_Sprite_t *sprite;
	lwlib_String_t tmpStr;

	sprite = selectedSprite();
	if (sprite != NULL)
	{
		lwlib_Snprintf(tmpStr, "%d: \"%s\"", priv.tileSelector - PMSpriteStart, sprite->name.v);
	}
	else
	{
		lwlib_Snprintf(tmpStr, "%d", priv.tileSelector);
	}

	lwlib_Copy(priv.tileInfoBuffer, tmpStr);
#ifndef USE_IMGUI
	priv.font->printPosFit(vec2i(0, 0), priv.tileInfoBuffer);
#endif
}

static void lwlib_TileViewer_StatInfoMaker_AddToEdit(
	TileViewer_StatInfoMaker_t *statInfoMaker, Edit *edit)
{
	edit->addItem_bool("doInsert", 
		&statInfoMaker->doInsert);
	edit->addItem_string("name", 
		statInfoMaker->name, sizeof(statInfoMaker->name));
	edit->addItem_enum("type", 
		(int *)&statInfoMaker->type, ED_Stat_Str, NULL,
		ED_Stat_StrCount);
	edit->addItem_string("bonus", 
		statInfoMaker->bonus, sizeof(statInfoMaker->bonus));
	edit->addItem_enum("specialFlags", 
		(int *)&statInfoMaker->specialFlags,
		ED_ObjFlag_Str, ED_ObjFlag_Val,
		ED_ObjFlag_StrCount);
	edit->addItem_int("animframes", 
		&statInfoMaker->animframes);
}

static void lwlib_TileViewer_StatInfoReport_AddToEdit(
	TileViewer_StatInfoReport_t *statInfoReport, Edit *edit)
{
	edit->addItem_bool("generateReport", 
		&statInfoReport->generateReport);
}

TileViewer::TileViewer()
{
	lwlib_Zero(priv);

	priv.tilesAcross = 4;
	priv.tilesDown = 1;
}

TileViewer::~TileViewer()
{
	int i;

	for (i = 0; (size_t)i < vec_size(priv.tileImgs); i++)
	{
		delete vec_at(priv.tileImgs, i);
	}
	vec_free(priv.tileImgs, Img_t);
	lwlib_IntMapClear(&priv.tileImgMap);

	for (i = 0; (size_t)i < vec_size(priv.diagWallImgs); i++)
	{
		delete vec_at(priv.diagWallImgs, i);
	}
	vec_free(priv.diagWallImgs, Img_t);
	lwlib_IntMapClear(&priv.diagWallImgMap);
}

void TileViewer::addToEdit(Edit *edit)
{
	edit->addItem_int("tileSelector", &priv.tileSelector);
	edit->addItem_group("extraOptions");
	edit->addItem_int("tilesAcross", &priv.tilesAcross);
	edit->addItem_int("tilesDown", &priv.tilesDown);
	edit->addItem_bool("toSpriteStart", &priv.toSpriteStart);
	edit->addItem_bool("toWallStart", &priv.toWallStart);
	edit->addItem_bool("toSoundStart", &priv.toSoundStart);
	edit->addItem_bool("exportTile", &priv.exportTile);
	edit->navigateBack();
	lwlib_Edit_AddGroup(edit, "statInfoMaker", 
		lwlib_TileViewer_StatInfoMaker_AddToEdit(&priv.statInfoMaker, edit));
	lwlib_Edit_AddGroup(edit, "statInfoReport", 
		lwlib_TileViewer_StatInfoReport_AddToEdit(&priv.statInfoReport, edit));
}

void TileViewer::updateEdit(Edit *edit)
{
	ED_Sprite_t *sprite;

	if (priv.exportTile)
	{
		priv.exportTile = false;
		exportTile();
	}

	sprite = selectedSprite();
	if (sprite != NULL)
	{
		edit->addItem_string("spriteName", 
			sprite->name, sizeof(sprite->name));

		if (priv.statInfoReport.generateReport)
		{
			priv.statInfoReport.generateReport = false;
			ED_StatInfoReport(ed);
		}
	}
}

void TileViewer::updateFrame()
{
	int tileSelector;
	int nw, nh;
	int tilesPerPage;
	int page, cell;

	if (priv.toSpriteStart)
	{
		priv.toSpriteStart = false;
		priv.tileSelector = PMSpriteStart;
	}

	if (priv.toWallStart)
	{
		priv.toWallStart = false;
		priv.tileSelector = 0;
	}

	if (priv.toSoundStart)
	{
		priv.toSoundStart = false;
		priv.tileSelector = PMSoundStart;
	}

	if (priv.edit->isActive())
	{
		return;
	}

	tileSelector = priv.tileSelector;
	nw = lwlib_CLIP(priv.tilesAcross, 1, LWLIB_TILEVIEWER_MAXACROSS - 1);
	nh = lwlib_CLIP(priv.tilesDown, 1, LWLIB_TILEVIEWER_MAXDOWN - 1);
	tilesPerPage = nw * nh;
	page = tileSelector / tilesPerPage;
	cell = tileSelector % tilesPerPage;

	if (lwlib_TileViewer_KeyRepeat(MoveRight))
	{
		if ((cell % nw) == nw - 1)
		{
			tileSelector = (page + 1) * tilesPerPage + ((cell / nw) * nw);
		}
		else
		{
			tileSelector++;
		}
	}

	if (lwlib_TileViewer_KeyRepeat(MoveLeft))
	{
		if ((cell % nw) == 0)
		{
			tileSelector = (page - 1) * tilesPerPage + ((cell / nw) * nw + nw - 1);
		}
		else
		{
			tileSelector--;
		}
	}

	if (lwlib_TileViewer_KeyRepeat(MoveDown))
	{
		tileSelector += nw;
	}

	if (lwlib_TileViewer_KeyRepeat(MoveUp))
	{
		tileSelector -= nw;
	}

	if (lwlib_TileViewer_KeyRepeat(NextPage))
	{
		tileSelector += tilesPerPage;
	}

	if (lwlib_TileViewer_KeyRepeat(PrevPage))
	{
		tileSelector -= tilesPerPage;
	}

	if (lwlib_TileViewer_KeyPressed(JumpToSprites))
	{
		priv.toSpriteStart = true;
	}

	if (lwlib_TileViewer_KeyPressed(JumpToWalls))
	{
		priv.toWallStart = true;
	}

	if (lwlib_TileViewer_KeyPressed(JumpToSounds))
	{
		priv.toSoundStart = true;
	}

	priv.tileSelector = tileSelector;
}

void TileViewer::draw(Gl *gl)
{
	int x, y;
	int sw, sh, cx, cy;
	int nw, nh;
	int bw, bh;
	int px, py;
	int tileStart, tileRem;

	nw = lwlib_CLIP(priv.tilesAcross, 1, LWLIB_TILEVIEWER_MAXACROSS - 1);
	nh = lwlib_CLIP(priv.tilesDown, 1, LWLIB_TILEVIEWER_MAXDOWN - 1);

	sw = priv.gl->getWidth();
	sh = priv.gl->getHeight();

	bw = (int)(LWLIB_TILEVIEWER_BORDER * (double)sw);
	bh = (int)(LWLIB_TILEVIEWER_BORDER * (double)sh);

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
					sh + 2 * bh, GAMEPAL_RGBA(LWLIB_TILEVIEWER_RED, 0), 
					false, 0);
			}

			drawTile(tileStart + y * nw + x, px, py, sw, sh);
		}
	}

	if (!priv.edit->isActive())
	{
		drawTileInfo();
	}
	else
	{
		priv.tileInfoBuffer[0] = '\0';
	}
}

void TileViewer::drawImgui()
{
#ifdef USE_IMGUI
	ImGui::SetNextWindowPos(ImVec2(ImGui::GetIO().DisplaySize.x - 262.0f, 44.0f),
		ImGuiCond_FirstUseEver);
	ImGui::SetNextWindowSize(ImVec2(250.0f, 0.0f), ImGuiCond_FirstUseEver);
	ImGui::SetNextWindowSizeConstraints(ImVec2(220.0f, 0.0f), ImVec2(320.0f, 480.0f));
	if (!ImGui::Begin("Tile viewer controls##tileviewer", nullptr,
		ImGuiWindowFlags_AlwaysAutoResize))
	{
		ImGui::End();
		Imgui::drawStatusBar(priv.tileInfoBuffer);
		return;
	}

	if (ED_Sprite_t *sprite = selectedSprite())
	{
		ImGui::Text("Tile %d: %s", priv.tileSelector, sprite->name.v);
	}
	else
	{
		ImGui::Text("Tile %d", priv.tileSelector);
	}

	ImGui::SetNextItemWidth(-1.0f);
	ImGui::InputInt("Selected tile", &priv.tileSelector);

	const int tilesAcross = lwlib_CLIP(priv.tilesAcross, 1, LWLIB_TILEVIEWER_MAXACROSS - 1);
	const int tilesDown = lwlib_CLIP(priv.tilesDown, 1, LWLIB_TILEVIEWER_MAXDOWN - 1);
	const int tilesPerPage = tilesAcross * tilesDown;
	if (ImGui::BeginTable("navigation", 2, ImGuiTableFlags_SizingStretchSame))
	{
		ImGui::TableNextColumn();
		if (ImGui::Button("Previous page", ImVec2(-1.0f, 0.0f)))
		{
			priv.tileSelector -= tilesPerPage;
		}
		ImGui::TableNextColumn();
		if (ImGui::Button("Next page", ImVec2(-1.0f, 0.0f)))
		{
			priv.tileSelector += tilesPerPage;
		}
		ImGui::TableNextColumn();
		if (ImGui::Button("Move left", ImVec2(-1.0f, 0.0f)))
		{
			const int page = priv.tileSelector / tilesPerPage;
			const int cell = priv.tileSelector % tilesPerPage;
			priv.tileSelector = (cell % tilesAcross == 0)
				? (page - 1) * tilesPerPage + (cell / tilesAcross) * tilesAcross + tilesAcross - 1
				: priv.tileSelector - 1;
		}
		ImGui::TableNextColumn();
		if (ImGui::Button("Move right", ImVec2(-1.0f, 0.0f)))
		{
			const int page = priv.tileSelector / tilesPerPage;
			const int cell = priv.tileSelector % tilesPerPage;
			priv.tileSelector = (cell % tilesAcross == tilesAcross - 1)
				? (page + 1) * tilesPerPage + (cell / tilesAcross) * tilesAcross
				: priv.tileSelector + 1;
		}
		ImGui::TableNextColumn();
		if (ImGui::Button("Move up", ImVec2(-1.0f, 0.0f)))
		{
			priv.tileSelector -= tilesAcross;
		}
		ImGui::TableNextColumn();
		if (ImGui::Button("Move down", ImVec2(-1.0f, 0.0f)))
		{
			priv.tileSelector += tilesAcross;
		}
		ImGui::EndTable();
	}

	if (ImGui::BeginTable("sections", 3, ImGuiTableFlags_SizingStretchSame))
	{
		ImGui::TableNextColumn();
		if (ImGui::Button("Walls", ImVec2(-1.0f, 0.0f)))
		{
			priv.tileSelector = 0;
		}
		ImGui::TableNextColumn();
		if (ImGui::Button("Sprites", ImVec2(-1.0f, 0.0f)))
		{
			priv.tileSelector = PMSpriteStart;
		}
		ImGui::TableNextColumn();
		if (ImGui::Button("Sounds", ImVec2(-1.0f, 0.0f)))
		{
			priv.tileSelector = PMSoundStart;
		}
		ImGui::EndTable();
	}

	ImGui::BeginDisabled(priv.tileSelector < 0 || priv.tileSelector >= PMSoundStart);
	if (ImGui::Button("Export tile", ImVec2(-1.0f, 0.0f)))
	{
		priv.exportTile = true;
	}
	ImGui::EndDisabled();
	ImGui::End();
	Imgui::drawStatusBar(priv.tileInfoBuffer);
#endif
}

void TileViewer::setGl(Gl *gl)
{
	priv.gl = gl;
}

void TileViewer::setKeys(lwlib_Keys_t keys)
{
	priv.keys = keys;
}

void TileViewer::setFont(Font *font)
{
	priv.font = font;
}

void TileViewer::setPalette(SDL_Color *palette)
{
	priv.palette = palette;
}

void TileViewer::setDataPath(const char *dataPath)
{
	lwlib_StrCopy(priv.dataPath, dataPath);
}

void TileViewer::exportTile()
{
	byte *source;
	SDL_Surface *surf;
	int x, y;

	if (priv.tileSelector < 0 || priv.tileSelector >= PMSoundStart)
	{
		printf("exportTile: tile %d has no image\n", priv.tileSelector);
		return;
	}

	source = lwlib_CallocMany(byte, TEXTURESIZE * TEXTURESIZE);
	if (priv.tileSelector < PMSpriteStart)
	{
		memcpy(source, (byte *)PM_GetPage(priv.tileSelector),
			TEXTURESIZE * TEXTURESIZE);
	}
	else
	{
		lwlib_TileViewer_ShapeToImage(priv.tileSelector - PMSpriteStart,
			source);
	}

	surf = SDL_CreateRGBSurface(0, TEXTURESIZE, TEXTURESIZE,
		8, 0, 0, 0, 0);
	if (surf != NULL)
	{
		auto path = (std::filesystem::path(priv.dataPath.v) /
			(std::to_string(priv.tileSelector) + ".bmp")).string();

		SDL_SetPaletteColors(surf->format->palette, priv.palette, 0, 256);

		// source is column major; transpose to row major
		for (y = 0; y < TEXTURESIZE; y++)
		{
			for (x = 0; x < TEXTURESIZE; x++)
			{
				((byte *)surf->pixels)[y * surf->pitch + x] =
					source[x * TEXTURESIZE + y];
			}
		}

		SDL_SaveBMP(surf, path.c_str());
		SDL_FreeSurface(surf);

		printf("exportTile: wrote %s\n", path.c_str());
	}

	free(source);
}

void TileViewer::setEdit(Edit *edit)
{
	priv.edit = edit;
}

Img_t TileViewer::getTileImg(int tile)
{
    byte *source;
	Img_t img;

	lwlib_Zero(img);

	if (!lwlib_IntMapContains(&priv.tileImgMap, tile))
	{
		lwlib_Zero(img);
		if (tile < PMSpriteStart)
		{
			source = (byte *)PM_GetPage(tile);
			img = new Img();
			img->fromSource(source, TEXTURESIZE, TEXTURESIZE, 1, 
				TEXTURESIZE, false, gamepal);
		}
		else if (tile < PMSoundStart)
		{
			source = lwlib_CallocMany(byte, TEXTURESIZE * TEXTURESIZE);
			lwlib_TileViewer_ShapeToImage(tile - PMSpriteStart, source);
			img = new Img();
			img->fromSource(source, TEXTURESIZE, TEXTURESIZE, 1, 
				TEXTURESIZE, true, gamepal);
		}

		if (img == NULL)
		{
			return img;
		}

		lwlib_IntMapInsert(&priv.tileImgMap, tile, 
			(lwlib_Word_t)vec_size(priv.tileImgs));

		img->transpose();
#ifdef SDL_TRUE_COLOR
		img->expandPalette(true);
#endif

		vec_push(priv.tileImgs, Img_t, img);
	}
	else
	{
		img = vec_at(priv.tileImgs, 
			(int)lwlib_IntMapElem(&priv.tileImgMap, tile));
	}

	return img;
}

Img_t TileViewer::getDoorImg(int maptile, int doorThemeTile, bool &transparent)
{
	const bool vertical = (maptile % 2 == 0);
	const int lock = (maptile - DOORTILE_FIRST) / 2;
	Img_t img = nullptr;
	int tile;

	transparent = false;
	if (ED_GetTileInfo(ed)->enableDoorThemes)
	{
		tile = doorThemeTile ? doorThemeTile : 185;
		tile += lock * 4;
		tile += vertical;
		img = ED_ExtTextureImg(ed, tile, std::nullopt);
		transparent = true;
	}
	else
	{
		tile = DOORWALL;
#ifdef USE_NBDOORS
		tile += lock;
#else
		if (lock >= 1 && lock <= 4)
			tile += 6;
		else if (lock == 5)
			tile += 4;
		else if (lock == 6)
		{
			img = ED_ExtSprImg(ed, vertical ? "SPR_ENEMYDOOR_VERT" : "SPR_ENEMYDOOR_HORZ");
		}
		else if (lock == 7)
		{
			img = ED_ExtSprImg(ed,
							   vertical ? "T2KSPR_INCINDOOR_VERT" : "T2KSPR_INCINDOOR_HORZ");
		}
		tile += vertical;
#endif
		if (img == nullptr)
		{
			img = ED_ExtTextureImg(ed, tile, std::nullopt);
			transparent = true;
		}
	}

	if (img == nullptr)
	{
		img = getTileImg(tile);
	}

	return img;
}

Img_t TileViewer::getDiagWallImg(int tile)
{
    byte *source;
	Img_t img;

	const int tilepage=tile/4;
	const int quadrant=tile%4;

	lwlib_Zero(img);

	if (!lwlib_IntMapContains(&priv.diagWallImgMap, tile))
	{
		lwlib_Zero(img);
		source = lwlib_CallocMany(byte, TEXTURESIZE * TEXTURESIZE);
		memcpy(source, (byte *)PM_GetPage(tilepage), TEXTURESIZE*TEXTURESIZE);

		int x,y;
		for (x=0; x<TEXTURESIZE; x++)
		{
			for (y=0; y<TEXTURESIZE; y++)
			{
				byte &pix = source[(x<<TEXTURESHIFT)+y];
				pix = quadrant==0&&(x+y>TEXTURESIZE)?0xff:pix;
				pix = quadrant==1&&(y-x>0)?0xff:pix;
				pix = quadrant==2&&(x+y<TEXTURESIZE)?0xff:pix;
				pix = quadrant==3&&(x-y>0)?0xff:pix;
			}
		}

		img = new Img();
		img->fromSource(source, TEXTURESIZE, TEXTURESIZE, 1, 
			TEXTURESIZE, true, gamepal);

		lwlib_IntMapInsert(&priv.diagWallImgMap, tile, 
			(lwlib_Word_t)vec_size(priv.diagWallImgs));

		img->transpose();
#ifdef SDL_TRUE_COLOR
		img->expandPalette(true);
#endif

		vec_push(priv.diagWallImgs, Img_t, img);
	}
	else
	{
		img = vec_at(priv.diagWallImgs, 
			(int)lwlib_IntMapElem(&priv.diagWallImgMap, tile));
	}

	return img;
}

void TileViewer::drawTile(int tile, int cx, int cy, int sw, int sh)
{
	Gl *gl;
	Img_t img;

	gl = priv.gl;

	img = getTileImg(tile);
	if (img != NULL)
	{
		img->drawScaled(gl, cx, cy, sw, sh, false, 0);
	}
}
