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
#include "lw_resourcelib.h"

namespace UwmfToolLib
{
	namespace YankMode
	{
		enum e
		{
			Tile,
			Sector,
			Zone,
			Preview,
			Picker,
			TileBox,
			Thing,
			Trigger,
			Max,
		};

		extern const char *strs[Max];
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
		lwlib::Command *yankModeTile;
		lwlib::Command *yankModeSector;
		lwlib::Command *yankModeZone;
		lwlib::Command *yankModePreview;
		lwlib::Command *yankModeThing;
		lwlib::Command *yankModeTrigger;
		lwlib::Command *tileModeEast;
		lwlib::Command *tileModeNorth;
		lwlib::Command *tileModeSouth;
		lwlib::Command *tileModeWest;
		lwlib::Command *actorGridZoomIn;
		lwlib::Command *actorGridZoomOut;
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
		std::vector<UwmfDoc::Thing> things;
		UwmfDoc::Trigger trigger;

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

	namespace TileMode
	{
		enum e
		{
			east,
			north,
			south,
			west,
			max,
		};
	}

	typedef std::vector<int> UseCountVec;

	namespace TileSides
	{
		class Resolver
		{
		public:
			bool east;
			bool north;
			bool south;
			bool west;

			Resolver(bool east, bool north, bool south, bool west);

			explicit Resolver(TileMode::e tileMode);
		};
	}

	template <typename T>
	class TileEdit
	{
	public:
		T starttile;
		T tile;
		lwlib::Point2i pos;
		int plane;
		bool forceAdd;

		TileEdit() : pos(lwlib::vec2i_zero()), plane(0), forceAdd(false)
		{
		}
	};

	class SidePane
	{
	public:
		bool active;
		int percentWidth;

		SidePane() : active(true), percentWidth(20)
		{
		}

		void addToEdit(lwlib::Edit *edit)
		{
			addItem_generic("active", &active, edit);
			addItem_generic("percentWidth", &percentWidth, edit);
		}
	};

	typedef std::pair<UwmfDoc::Thing, bool> ThingEdit;
	typedef std::pair<UwmfDoc::Trigger, bool> TriggerEdit;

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
		UwefPickerLib::Picker *picker;
		int grid;
		int actorGridTiles;
		Yank yank;
		double tileCursorSize;
		bool ceilingMode;
		CommandSet commandSet;
		bool pickerPending;
		Map drawCache;
		bool showGrid;
		UwefDoc::Document *uwefDoc;
		ResourceLib::ResourceMgr *resourceMgr;
		TileMode::e tileMode;
		std::map<int, UseCountVec> tileUseCounts;
		std::map<int, UseCountVec> sectorUseCounts;
		std::map<int, UseCountVec> zoneUseCounts;
		TileEdit<UwmfDoc::Tile> tileEdit;
		TileEdit<UwmfDoc::Sector> sectorEdit;
		TileEdit<UwmfDoc::Zone> zoneEdit;
		int tagEdit;
		UwmfDoc::GlobalProperties globPropEdit;
		ThingEdit thingEdit;
		TriggerEdit triggerEdit;
		std::map<std::string, UwefDoc::Actor> uwefActorMap;
		SidePane sidePane;

		explicit UwmfToolData(
			UwefDoc::Document *uwefDoc,
			ResourceLib::ResourceMgr *resourceMgr
			);
	};

	class UwmfTool : public lwlib::Tool
	{
		UwmfToolData priv;
		MapToolDisp disp;

		bool curTileInMap(Map &map);

		MapSpot &curMapSpot(Map &map);

		bool mapSpotIsSolid(Map &map, const UwmfDoc::Planemap::Spot &spot);

		Map &getMap(int mapIndex);

		bool mapSpotIsSolid(Map &map, int x, int y, int plane);

		bool pathForTexture(std::string name, std::string &path);

		lwlib::Img_t getTexture(const std::string &name);

		lwlib::Img_t getTileTexture(Map &map, int x, int y, int plane);

		TileSides::Resolver getTileSideToDraw(Map &map, int x, int y, int plane);

		TileSides::Resolver getCurTileSideToDraw(Map &map);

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

		void drawTiles();

		void drawSidePane();

		void commandSet_AddToEdit(lwlib::Edit *edit);

		lwlib::Point2i mainWindowDims();

		lwlib::Box2i sidePaneBounds();

	public:
		UwmfTool(
			lwlib::Gl *gl,
			lwlib::Mouse_t mouse,
			lwlib_Keys_t keys,
			lwlib::Edit *edit,
			lwlib::Font *font,
			UwefPickerLib::Picker *picker,
			UwefDoc::Document *uwefDoc,
			ResourceLib::ResourceMgr *resourceMgr
			);

		virtual ~UwmfTool();

		virtual void addToEdit(lwlib::Edit *edit);

		virtual void updateEdit(lwlib::Edit *edit);

		virtual void updateFrame();

		virtual void draw(lwlib::Gl *gl);

		virtual void startup();

		virtual bool requestsDefaultRun() const;

		virtual void handleEditActivation(lwlib::Edit *edit);

		virtual void entered();

		bool pickerPending();
	};
}

#endif
