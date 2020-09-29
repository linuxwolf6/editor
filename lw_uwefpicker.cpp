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
#include "lw_uwefpicker.h"
#include "lw_img.h"
#include "lw_intmap.h"
#include "lw_command.h"
#include "uwefdoc.h"
#include "wl_def.h"
using namespace lwlib;
using namespace UwefPickerLib;

#define LWLIB_PICKER_BORDER 0.015
#define LWLIB_PICKER_MAXACROSS 20
#define LWLIB_PICKER_MAXDOWN 15
#define LWLIB_PICKER_RED 4
#define LWLIB_PICKER_BLUE 7

typedef lwlib_Byte_t byte;

lwlib_EnumStr(
	ObjType,
	"Texture",
	"Actor",
);

std::string UwefPickerLib::Picker::texNameForTile(int tile)
{
	std::string texname;
	switch (priv.curObjType)
	{
	case ObjType::Texture:
		if ((unsigned)tile < priv.uwefDoc->nativeTextures.size())
		{
			texname = priv.uwefDoc->nativeTextures[tile];
		}
		else if ((unsigned)tile - priv.uwefDoc->nativeTextures.size() <
			priv.uwefDoc->extTextures.size())
		{
			texname = priv.uwefDoc->extTextures[(unsigned)tile - priv.uwefDoc->nativeTextures.size()];
		}
		break;
	case ObjType::Actor:
		if ((unsigned)tile < priv.uwefDoc->actors.size())
		{
			texname = priv.uwefDoc->actors[tile].standSprite;
		}
		break;
	}
	return texname;
}

std::string UwefPickerLib::Picker::nameForTile(int tile)
{
	std::string name;
	switch (priv.curObjType)
	{
	case ObjType::Texture:
		name = texNameForTile(tile);
		break;
	case ObjType::Actor:
		if ((unsigned)tile < priv.uwefDoc->actors.size())
		{
			name = priv.uwefDoc->actors[tile].name;
		}
		break;
	}
	return name;
}

Img_t UwefPickerLib::Picker::getTileImg(int tile)
{
    Img_t img;

	lwlib_Zero(img);
	if (tile < 0)
	{
		return img;
	}

	const std::string texname = texNameForTile(tile);
	if (!texname.empty())
	{
		img = priv.resourceMgr->getTexture(texname);
	}

	return img;
}

void UwefPickerLib::Picker::drawTile(int tile, int cx, int cy, int sw, int sh)
{
    Gl *gl;
    Img_t img;

	gl = priv.gl;

	img = getTileImg(tile);
	if (img != NULL)
	{
		img->drawScaled(gl, cx, cy, sw, sh, false);
	}

	if (priv.showTileNames)
	{
		auto name = nameForTile(tile);
		if (!name.empty())
		{
			img = priv.resourceMgr->getCaption(name);
			if (img)
				img->drawScaled(gl, cx, cy, sw, sh, true);
		}
	}
}

PickerData::PickerData() :
	gl(0),
	font(0),
	edit(0),
	mouse(0),
	tileSelector(0),
	tilesAcross(0),
	tilesDown(0),
	showTileNames(true),
	objType(ObjType::Texture),
	curObjType(ObjType::Texture),
	tilePos(lwlib::vec2i_zero()),
	tileMove(lwlib::vec2f_zero()),
	tileMoveSensitivity(0.0),
	tileCursorSize(0.0),
	uwmfToolPending(false),
	uwefDoc(0),
	resourceMgr(0)
{
	lwlib_Zero(keys);
}

UwefPickerLib::Picker::Picker(
	lwlib_Keys_t keys,
	Gl *gl,
	Font *font,
	Edit *edit,
	Mouse_t mouse,
	UwefDoc::Document *uwefDoc,
	ResourceLib::ResourceMgr *resourceMgr
	) :
	m_lastEventedActiveTile(-1)
{
	lwlib_Zero(priv);

	priv.keys = keys;
	priv.gl = gl;
	priv.font = font;
	priv.edit = edit;
	priv.mouse = mouse;
	priv.tilesAcross = 4;
	priv.tilesDown = 1;
	priv.tileMoveSensitivity = 0.005;
	priv.tileCursorSize = 0.2;
	priv.commandSet.texture = new Command();
	vec_push(priv.commandSet.all, CommandPtr_t,
		priv.commandSet.texture);
	priv.commandSet.actor = new Command();
	vec_push(priv.commandSet.all, CommandPtr_t,
		priv.commandSet.actor);
	priv.commandSet.nextPage = new Command();
	vec_push(priv.commandSet.all, CommandPtr_t,
		priv.commandSet.nextPage);
	priv.commandSet.prevPage = new Command();
	vec_push(priv.commandSet.all, CommandPtr_t,
		priv.commandSet.prevPage);
	priv.commandSet.uwmfToolPending = new Command();
	vec_push(priv.commandSet.all, CommandPtr_t,
		priv.commandSet.uwmfToolPending);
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
	priv.commandSet.toggleTileNames = new Command();
	vec_push(priv.commandSet.all, CommandPtr_t,
		priv.commandSet.toggleTileNames);
	priv.uwefDoc = uwefDoc;
	priv.resourceMgr = resourceMgr;

	const WxCommandHandlerMap m =
	{
		{ int(WolfWxID::PICKER_ACTOR),
			[this]() { priv.commandSet.actor->trigger(); } },
		{ int(WolfWxID::PICKER_TEXTURE),
			[this]() { priv.commandSet.texture->trigger(); } },
		{ int(WolfWxID::NEXT),
			[this]() { priv.commandSet.nextPage->trigger(); } },
		{ int(WolfWxID::PREV),
			[this]() { priv.commandSet.prevPage->trigger(); } },
		{ wxID_EXIT,
			[this]() { priv.commandSet.uwmfToolPending->trigger(); } },
		{ int(WolfWxID::PASTETILE),
			[this]() { priv.commandSet.uwmfToolPending->trigger(); } },
	};
	m_wxCommandHandlers = m;
}

UwefPickerLib::Picker::~Picker()
{
	vec_repeat(priv.commandSet.all, CommandPtr_t, delete x);
	vec_free(priv.commandSet.all, CommandPtr_t);
}

void UwefPickerLib::Picker::addToEdit(Edit *edit)
{

	edit->addItem_int("tileSelector", &priv.tileSelector);
	edit->addItem_int("tilesAcross", &priv.tilesAcross);
	edit->addItem_int("tilesDown", &priv.tilesDown);
	edit->addItem_bool("showTileNames", &priv.showTileNames);
	edit->addItem_enum("objType", (int *)&priv.objType, ObjType_Str, NULL, ObjType_StrCount);
	edit->addItem_group("commandSet");
	lwlib_Edit_AddGroup(edit, "texture",
		priv.commandSet.texture->addToEdit(edit));
	lwlib_Edit_AddGroup(edit, "actor",
		priv.commandSet.actor->addToEdit(edit));
	lwlib_Edit_AddGroup(edit, "nextPage",
		priv.commandSet.nextPage->addToEdit(edit));
	lwlib_Edit_AddGroup(edit, "prevPage",
		priv.commandSet.prevPage->addToEdit(edit));
	lwlib_Edit_AddGroup(edit, "uwmfToolPending",
		priv.commandSet.uwmfToolPending->addToEdit(edit));
	lwlib_Edit_AddGroup(edit, "moveLeft",
		priv.commandSet.moveLeft->addToEdit(edit));
	lwlib_Edit_AddGroup(edit, "moveRight",
		priv.commandSet.moveRight->addToEdit(edit));
	lwlib_Edit_AddGroup(edit, "moveDown",
		priv.commandSet.moveDown->addToEdit(edit));
	lwlib_Edit_AddGroup(edit, "moveUp",
		priv.commandSet.moveUp->addToEdit(edit));
	lwlib_Edit_AddGroup(edit, "toggleTileNames",
		priv.commandSet.toggleTileNames->addToEdit(edit));
	edit->navigateBack();
}

void UwefPickerLib::Picker::updateEdit(Edit *edit)
{
}

void UwefPickerLib::Picker::updateFrame()
{
	int i;
	int goRight, goLeft, goUp, goDown;
	int tileSelector;
	int nw, nh;
	int tilesPerPage;
	int page, cell;
	Point2i mouseMove;

	if (priv.commandSet.texture->pending())
	{
		priv.objType = ObjType::Texture;
		enqWxEvent(int(WolfWxID::PICKER_TEXTURE));
	}
	if (priv.commandSet.actor->pending())
	{
		priv.objType = ObjType::Actor;
		enqWxEvent(int(WolfWxID::PICKER_ACTOR));
	}

	if (priv.curObjType != priv.objType)
	{
		m_lastTileSelectorMap[ priv.curObjType ] = priv.tileSelector;
		priv.curObjType = priv.objType;
		priv.tileSelector = m_lastTileSelectorMap[ priv.curObjType ];
	}

	if (!priv.edit->isActive())
	{
		vec_repeat(priv.commandSet.all, CommandPtr_t,
			x->processEvents(priv.keys, priv.mouse));

		mouseMove = priv.mouse->getMove();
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

	if (priv.commandSet.uwmfToolPending->pending())
	{
		priv.uwmfToolPending = true;
		enqWxEvent( int(WolfWxID::TILEMODE) );
		enqWxEvent( {int(WolfWxID::PICKER),
				     int(WolfWxID::YANKMODE),
				     wxID_EXIT,
					 int(WolfWxID::PICKER_TEXTURE),
					 int(WolfWxID::PICKER_ACTOR),
					 int(WolfWxID::NEXT),
					 int(WolfWxID::PREV)},
			        Tool::UI_ENABLED_EVT );
	}

	//Img_t img = getTileImg(tileSelector);
	//if (img != NULL)
	if (tileSelector >= 0)
	{
		priv.tileSelector = tileSelector;
	}

	if (priv.commandSet.toggleTileNames->pending())
	{
		priv.showTileNames = !priv.showTileNames;
	}

}

void UwefPickerLib::Picker::handleWxMouseMove(int mx, int my)
{
	int x, y;
	int sw, sh, cx, cy;
	int nw, nh;
	int bw, bh;
	int px, py;
	int tileStart;

	nw = lwlib_CLIP(priv.tilesAcross, 1, LWLIB_PICKER_MAXACROSS - 1);
	nh = lwlib_CLIP(priv.tilesDown, 1, LWLIB_PICKER_MAXDOWN - 1);

	sw = priv.gl->getWidth();
	sh = priv.gl->getHeight();

	bw = (int)(LWLIB_PICKER_BORDER * (double)sw);
	bh = (int)(LWLIB_PICKER_BORDER * (double)sh);

	cx = (sw / 2);
	cy = (sh / 2);

	sw = TEXTURESIZE;
	cx = cx - (sw + 2 * bw) * nw / 2;

	sh = TEXTURESIZE;
	cy = cy - (sh + 2 * bh) * nh / 2;

	tileStart = (priv.tileSelector / (nw * nh)) * (nw * nh);

	for (x = 0; x < nw; x++)
	{
		for (y = 0; y < nh; y++)
		{
			px = cx + (sw + 2 * bw) * x + bw;
			py = cy + (sh + 2 * bh) * y + bh;

			if (mx >= px && mx < px + sw &&
				my >= py && my < py + sh)
			{
				priv.tileSelector = tileStart + y * nw + x;
				priv.tileMove.v[0] = (mx - px) / double(sw);
				priv.tileMove.v[1] = (my - py) / double(sh);
				return;
			}
		}
	}
}

void UwefPickerLib::Picker::draw(Gl *gl)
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

	sw = TEXTURESIZE;
	cx = cx - (sw + 2 * bw) * nw / 2;

	sh = TEXTURESIZE;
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
					sh + 2 * bh, GAMEPAL_RGBA(LWLIB_PICKER_RED, 0), false);

				eventActiveTile(tileStart + tileRem);
			}

			drawTile(tileStart + y * nw + x, px, py, sw, sh);

			if (y * nw + x == tileRem)
			{
				priv.gl->drawBox(px - (bw/2) + (lwlib_X(priv.tileMove) * sw),
					py - (bh/2) + (lwlib_Y(priv.tileMove) * sh), 
					priv.tileCursorSize * sw, 
					priv.tileCursorSize * sh, 
					vec4b(0xff,0xff,0x00,0xff), false);
			}
		}
	}
}

void UwefPickerLib::Picker::eventActiveTile(int tile)
{
	if (tile != m_lastEventedActiveTile)
	{
		m_lastEventedActiveTile = tile;
		auto img = getTileImg(tile);

		updateEventedProperty( img );

		auto name = nameForTile(tile);
		updateEventedProperty( ToolProperty::TileName{ name } );
	}
}

bool UwefPickerLib::Picker::uwmfToolPending()
{
	bool pending;

	pending = priv.uwmfToolPending;
	if (pending)
	{
		priv.uwmfToolPending = false;
	}

	return pending;
}

ObjType::e UwefPickerLib::Picker::getObjType(std::string &name)
{
	name = nameForTile(priv.tileSelector);
	return priv.curObjType;
}

void UwefPickerLib::Picker::setObjType(ObjType::e objType, const std::string &name)
{
	if (objType == ObjType::Texture)
	{
		const auto &v = priv.uwefDoc->nativeTextures;
		auto it = std::find(v.begin(), v.end(), name);
		if (it != v.end())
		{
			priv.curObjType = objType;
			priv.tileSelector = it - v.begin();
		}
		else
		{
			const auto &v = priv.uwefDoc->extTextures;
			auto it = std::find(v.begin(), v.end(), name);
			if (it != v.end())
			{
				priv.curObjType = objType;
				priv.tileSelector = priv.uwefDoc->nativeTextures.size() + (it - v.begin());
			}
		}
	}
	else if (objType == ObjType::Actor)
	{
		// not implemented
	}
}
