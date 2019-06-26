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
#include "lw_command.h"
#include "uwmfdoc.h"
#include "uwefdoc.h"
#include "lw_uwefpicker.h"

namespace UwmfToolLib
{
	namespace YankMode
	{
		enum e
		{
			Tile,
			Sector,
			Zone,
			Picker,
			TileBox,
			Max,
		};
	}

	class CommandSet
	{
	public:
		lwlib::Command *yankTile;
		lwlib::Command *pasteTile;
		lwlib::Command *zoomIn;
		lwlib::Command *zoomOut;
		lwlib::Command *toggleCeilingMode;
		lwlib::Command *pushWall;
		lwlib::Command *ambush;
		lwlib::Command *toggleGrid;
		lwlib::Command *saveMaps;
		lwlib::Command *loadMaps;
		lwlib::Command *picker;
		lwlib::Command *removeTile;
		lwlib::Command *nextDir;
		lwlib::Command *nextSkill;
		lwlib::Command *clearMap;
		lwlib::Command *cutTile;
		lwlib::Command *tileBox;
		lwlib::Command *nextMap;
		lwlib::Command *prevMap;
		lwlib::Command *moveTileLeft;
		lwlib::Command *moveTileRight;
		lwlib::Command *moveTileUp;
		lwlib::Command *moveTileDown;
		lwlib::Command *moveViewLeft;
		lwlib::Command *moveViewRight;
		lwlib::Command *moveViewUp;
		lwlib::Command *moveViewDown;
		lwlib::Command *panView;
		lwlib::CommandPtrVec_t all;
	};

	typedef UwmfDoc::Document Map;
	typedef UwmfDoc::Planemap::Spot MapSpot;

	class Yank
	{
	public:
		YankMode::e mode;
		MapSpot spot;
		bool tileBoxForming;
		lwlib::Box2i tileBox;
		Map map;

		Yank() :
			mode(YankMode::Tile),
			tileBoxForming(false)
		{
			lwlib_Zero(tileBox);
		}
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

	class ResourceInfoMan
	{
	public:
		class Record
		{
		public:
			enum Type
			{
				none,
				texture,
				sprite,
			};

			std::string path;
			enum Type type;
			int nativeInd; // index to wall or sprite in native vswap

			Record() :
				type(none),
				nativeInd(-1)
			{
			}
		};
		std::map<std::string, Record> m;

		explicit ResourceInfoMan(const UwefDoc::Document &uwefDoc);

		bool get(std::string name, Record &rec) const;

	private:
		void addNativeToIndex(const std::vector<std::string> &names, Record::Type type);

		void addExtToIndex(std::string path, const std::vector<std::string> &names, Record::Type type);
	};

	class UwmfToolData
	{
	public:
		int mapIndex;
		int plane;
		std::vector<Map> maps;
		bool loadMaps;
		bool saveMaps;
		lwlib::Gl *gl;
		lwlib::Point2i tilePos;
		lwlib::Point2f tileMove;
		double tileMoveSensitivity;
		lwlib::Point3f pan;
		lwlib::Mouse_t mouse;
		lwlib_Keys_t keys;
		lwlib::Edit *edit;
		lwlib::Font *font;
		lwlib::Picker *picker;
		int grid;
		Yank yank;
		double tileCursorSize;
		bool ceilingMode;
		CommandSet commandSet;
		bool pickerPending;
		Map drawCache;
		bool showGrid;
		UwefDoc::Document *uwefDoc;
		ResourceInfoMan resourceInfoMan;

		explicit UwmfToolData(
			UwefDoc::Document *uwefDoc
			);
	};

	class UwmfTool : public lwlib::Tool
	{
		UwmfToolData priv;
		MapToolDisp disp;

		bool tileInMap(Map &map, int x, int y, int plane);

		MapSpot &getMapSpot(Map &map, int x, int y, int plane);

		MapSpot &curMapSpot(Map &map);

		bool curMapSpotIsSolid(Map &map);

		Map &getMap(int mapIndex);

		bool mapSpotIsSolid(Map &map, int x, int y, int plane);

		bool pathForTexture(std::string name, std::string &path);

		lwlib::Img_t getTexture(const std::string &name);

		lwlib::Img_t getTileTexture(Map &map, int x, int y, int plane);

		void map_UpdateEdit(lwlib::Edit *edit);

		void loadMaps();

		void saveMaps();

		void tilePosMotion();

		void panMotion();

		void setYankMode(YankMode::e yankMode);

		void copyPlanes(Map &dst, int dx, int dy, const Map &src, int sx,
			int sy, int w, int h);

		void yankTile();

		void insertPicked();

		void pasteTileBox();

		void pasteTile();

		void removeTile();

		void tileManip();

		void drawTileInfo();

		void drawTileCursor();

		void drawTileBox();

		lwlib::Img_t captionImg(const std::string &str);

		void drawTiles();

		void commandSet_AddToEdit(lwlib::Edit *edit);

	public:
		UwmfTool(
			lwlib::Gl *gl,
			lwlib::Mouse_t mouse,
			lwlib_Keys_t keys,
			lwlib::Edit *edit,
			lwlib::Font *font,
			UwefPickerLib::Picker *picker,
			UwefDoc::Document *uwefDoc
			);

		virtual ~UwmfTool();

		virtual void addToEdit(lwlib::Edit *edit);

		virtual void updateEdit(lwlib::Edit *edit);

		virtual void updateFrame();

		virtual void draw(lwlib::Gl *gl);

		bool pickerPending();
	};
}

#endif
