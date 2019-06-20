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

#ifndef LWLIB_UWMFTOOL_H
#define LWLIB_UWMFTOOL_H

#include <map>
#include "lw_edit.h"
#include "lw_tool.h"
#include "lw_mouse.h"
#include "lw_keys.h"

namespace UwmfToolLib
{
	namespace YankMode
	{
		enum e
		{
			Tile,
			Thing,
			TileBox,
			Max,
		};
	}

	class CommandSet
	{
	public:
		Command *yankTile;
		Command *pasteTile;
		Command *zoomIn;
		Command *zoomOut;
		Command *toggleCeilingMode;
		Command *pushWall;
		Command *ambush;
		Command *toggleGrid;
		Command *saveMaps;
		Command *loadMaps;
		Command *removeTile;
		Command *nextDir;
		Command *nextSkill;
		Command *clearMap;
		Command *cutTile;
		Command *tileBox;
		Command *nextMap;
		Command *prevMap;
		Command *moveTileLeft;
		Command *moveTileRight;
		Command *moveTileUp;
		Command *moveTileDown;
		Command *moveViewLeft;
		Command *moveViewRight;
		Command *moveViewUp;
		Command *moveViewDown;
		Command *panView;
		CommandPtrVec_t all;
	};

	typedef UwmfDoc::Document Map;

	class Yank
	{
	public:
		YankMode::e mode;
		int wall;
		int actor;
		int wallPatch;
		int floorceil;
		bool tileBoxForming;
		Box2i tileBox;
		Map map;
	};

	class DrawCache
	{
	public:
		Map map;
	};

	class MapToolDisp
	{
	public:
		bool floor;
		bool ceil;

		MapToolDisp() : floor(true), ceil(false)
		{
		}
	};

	class UwmfTool : public Tool
	{
	public:
		int mapIndex;
		std::vector<Map> maps;
		bool loadMaps;
		bool saveMaps;
		Gl *gl;
		Point2i tilePos;
		Point2f tileMove;
		double tileMoveSensitivity;
		Point3f pan;
		Mouse_t mouse;
		lwlib_Keys_t keys;
		Edit *edit;
		Font *font;
		int grid;
		Yank yank;
		double tileCursorSize;
		bool ceilingMode;
		CommandSet commandSet;
		DrawCache drawCache;
		bool showGrid;
		MapToolDisp disp;

		Map &getMap(int mapIndex);

		void map_UpdateEdit(Edit *edit);

		void loadMaps();

		void saveMaps();

		void tilePosMotion();

		void panMotion();

		void setYankMode(YankMode::e yankMode);

		void yankTile();

		void pasteTileBox();

		void pasteTile();

		void removeTile();

		void tileManip();

		void drawTileInfo();

		void drawTileCursor();

		void drawTileBox();

		Img_t captionImg(const std::string &str);

		void drawTiles();

		void commandSet_AddToEdit(Edit *edit);

	public:
		UwmfTool(
			Gl *gl,
			Mouse_t mouse,
			lwlib_Keys_t keys,
			Edit *edit,
			Font *font
			);

		virtual ~MapTool();

		virtual void addToEdit(Edit *edit);

		virtual void updateEdit(Edit *edit);

		virtual void updateFrame();

		virtual void draw(Gl *gl);
	};
}

#endif
