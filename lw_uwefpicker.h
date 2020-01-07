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

#ifndef LWLIB_UWEFPICKER_H
#define LWLIB_UWEFPICKER_H

#include <functional>
#include <map>
#include "lw_img.h"
#include "lw_font.h"
#include "lw_keys.h"
#include "lw_edit.h"
#include "lw_tool.h"
#include "lw_mouse.h"
#include "lw_misc.h"
#include "lw_gl.h"
#include "lw_command.h"
#include "lw_resourcelib.h"

namespace UwefPickerLib
{
	namespace ObjType
	{
		enum e
		{
			Texture,
			Actor,
		};

		inline bool isTexture(enum e x) { return x == Texture; }
		inline bool isActor(enum e x) { return x == Actor; }
	}

	class CommandSet
	{
    public:
		lwlib::Command *texture;
		lwlib::Command *actor;
		lwlib::Command *nextPage;
		lwlib::Command *prevPage;
		lwlib::Command *uwmfToolPending;
		lwlib::Command *moveLeft;
		lwlib::Command *moveRight;
		lwlib::Command *moveDown;
		lwlib::Command *moveUp;
		lwlib::Command *toggleTileNames;
		lwlib::CommandPtrVec_t all;
	};

	class PickerData
	{
	public:
		lwlib_Keys_t keys;
		lwlib::Gl *gl;
		lwlib::Font *font;
		lwlib::Edit *edit;
		lwlib::Mouse_t mouse;
		int tileSelector;
		int tilesAcross;
		int tilesDown;
		bool showTileNames;
		ObjType::e objType;
		ObjType::e curObjType;
		lwlib::Point2i tilePos;
		lwlib::Point2f tileMove;
		double tileMoveSensitivity;
		double tileCursorSize;
		CommandSet commandSet;
		bool uwmfToolPending;
		UwefDoc::Document *uwefDoc;
		ResourceLib::ResourceMgr *resourceMgr;

		PickerData();
	};

	class Picker : public lwlib::Tool
	{
		PickerData priv;

		using WxCommandHandler = std::function<void()>;
		using WxCommandHandlerMap = std::map<int, WxCommandHandler>;
		WxCommandHandlerMap m_wxCommandHandlers;

		std::map< ObjType::e, int > m_lastTileSelectorMap;
		int m_lastEventedActiveTile;

		lwlib::Img_t captionImg(const std::string &str);

		std::string texNameForTile(int tile);

		std::string nameForTile(int tile);

		lwlib::Img_t getTileImg(int tile);

		void drawTile(int tile, int cx, int cy, int sw, int sh);

		void eventActiveTile(int tile);

	public:
		Picker(
			lwlib_Keys_t keys,
			lwlib::Gl *gl,
			lwlib::Font *font,
			lwlib::Edit *edit,
			lwlib::Mouse_t mouse,
			UwefDoc::Document *uwefDoc,
			ResourceLib::ResourceMgr *resourceMgr
			);

		virtual ~Picker();

		virtual void addToEdit(lwlib::Edit *edit);

		virtual void updateEdit(lwlib::Edit *edit);

		virtual void updateFrame();

		virtual void draw(lwlib::Gl *gl);

		virtual void handleWxEvent(int id);

		virtual void handleWxMouseMove(int x, int y);

		bool uwmfToolPending();

		ObjType::e getObjType(std::string &name);

		void setObjType(ObjType::e objType, const std::string &name);
	};
}

#endif
