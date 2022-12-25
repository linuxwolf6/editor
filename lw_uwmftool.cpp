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

#include <map>
#include <string>
#include <sstream>
#include <iomanip>
#include <iostream>
#include <fstream>
#include <sys/types.h>
#if defined _WIN32
	#include <io.h>
#else
	#include <sys/uio.h>
	#include <unistd.h>
#endif
#include "lw_uwmftool.h"
#include "lw_timer.h"
#include "lw_command.h"
#include "wl_def.h"
using namespace UwmfToolLib;
using namespace lwlib;

#ifdef SDL_TRUE_COLOR
#define BOX_USE_LINES false
#else
#define BOX_USE_LINES true
#endif

#ifdef __BIG_ENDIAN__
#define BigShort(x) (x)
#define BigLong(x) (x)
#define LittleShort SwapShort
#define LittleLong SwapLong
#else
#define BigShort SwapShort
#define BigLong SwapLong
#define LittleShort(x) (x)
#define LittleLong(x) (x)
#endif

namespace UwmfToolLib
{
	static const lwlib::Point4b colRed = lwlib::vec4b(0xff,0x00,0x00,0xff);
	static const lwlib::Point4b colBlue = lwlib::vec4b(0x00,0x00,0xff,0xff);
	static const lwlib::Point4b colWhite = lwlib::vec4b(0xff,0xff,0xff,0xff);
	static const lwlib::Point4b colYellow = lwlib::vec4b(0xff,0xff,0x00,0xff);
	static const lwlib::Point4b colPurple = lwlib::vec4b(0x7f,0x00,0x7f,0xff);
	static const lwlib::Point4b colOrange = lwlib::vec4b(0xff,0xa5,0x00,0xff);

	inline lwlib::Point4b setBlend(lwlib::Point4b col, unsigned char blend)
	{
		col.v[3] = 0xff - blend;
		return col;
	}

	namespace YankMode
	{
		const char *strs[Max] =
		{
			"Tile",
			"Sector",
			"Zone",
			"Preview",
			"Picker",
			"TileBox",
			"Thing",
			"Trigger",
		};

		inline bool usesActorGrid(enum e x)
		{
			return x == Thing || x == Trigger;
		}
	}

	namespace TileMode
	{
		const char *strs[] =
		{
			"east",
			"north",
			"south",
			"west",
		};

		const std::vector<enum e> all = { east, north, south, west };
	}

	namespace TileSides
	{
		class East { };
		class North { };
		class South { };
		class West { };

		template <typename TileSide>
		std::string &AccessTexture(UwmfDoc::Tile &tile, TileSide tileSide);

		template <typename TileSide>
		std::string &AccessTexture(UwefDoc::SidePane::TileMode &tileMode, TileSide tileSide);

		template <typename TileSide>
		void PosOffset(TileSide tileSide, int &x, int &y);

		template <typename TileSide>
		lwlib::Point3i AdjacentPos(TileSide tileSide, lwlib::Point3i pos);

		template <>
		std::string &AccessTexture<East>(UwmfDoc::Tile &tile, East tileSide)
		{
			return tile.textureEast;
		}

		template <>
		std::string &AccessTexture<North>(UwmfDoc::Tile &tile, North tileSide)
		{
			return tile.textureNorth;
		}

		template <>
		std::string &AccessTexture<South>(UwmfDoc::Tile &tile, South tileSide)
		{
			return tile.textureSouth;
		}

		template <>
		std::string &AccessTexture<West>(UwmfDoc::Tile &tile, West tileSide)
		{
			return tile.textureWest;
		}

		template <>
		std::string &AccessTexture<East>(UwefDoc::SidePane::TileMode &tileMode, East tileSide)
		{
			return tileMode.textureEast;
		}

		template <>
		std::string &AccessTexture<North>(UwefDoc::SidePane::TileMode &tileMode, North tileSide)
		{
			return tileMode.textureNorth;
		}

		template <>
		std::string &AccessTexture<South>(UwefDoc::SidePane::TileMode &tileMode, South tileSide)
		{
			return tileMode.textureSouth;
		}

		template <>
		std::string &AccessTexture<West>(UwefDoc::SidePane::TileMode &tileMode, West tileSide)
		{
			return tileMode.textureWest;
		}

		template <>
		void PosOffset<East>(East tileSide, int &x, int &y)
		{
			x += 1;
		}

		template <>
		void PosOffset<North>(North tileSide, int &x, int &y)
		{
			y -= 1;
		}

		template <>
		void PosOffset<South>(South tileSide, int &x, int &y)
		{
			y += 1;
		}

		template <>
		void PosOffset<West>(West tileSide, int &x, int &y)
		{
			x -= 1;
		}

		template <>
		lwlib::Point3i AdjacentPos<East>(East tileSide, lwlib::Point3i pos)
		{
			pos.v[0] += 1;
			return pos;
		}

		template <>
		lwlib::Point3i AdjacentPos<North>(North tileSide, lwlib::Point3i pos)
		{
			pos.v[1] -= 1;
			return pos;
		}

		template <>
		lwlib::Point3i AdjacentPos<South>(South tileSide, lwlib::Point3i pos)
		{
			pos.v[1] += 1;
			return pos;
		}

		template <>
		lwlib::Point3i AdjacentPos<West>(West tileSide, lwlib::Point3i pos)
		{
			pos.v[0] -= 1;
			return pos;
		}

		Resolver::Resolver(bool east_, bool north_, bool south_, bool west_) :
			east(east_),
			north(north_),
			south(south_),
			west(west_)
		{
		}

		Resolver::Resolver(TileMode::e tileMode) :
			east(tileMode == TileMode::east),
			north(tileMode == TileMode::north),
			south(tileMode == TileMode::south),
			west(tileMode == TileMode::west)
		{
		}

		const Resolver Resolver::invert() const
		{
			Resolver flipped = *this;
			if(flipped.east || flipped.west)
			{
				flipped.east = !flipped.east;
				flipped.west = !flipped.west;
			}
			else if(flipped.north || flipped.south)
			{
				flipped.north = !flipped.north;
				flipped.south = !flipped.south;
			}
			return flipped;
		}

		std::string &AccessTexture(UwmfDoc::Tile &tile, Resolver resolver)
		{
			if (resolver.east)
				return AccessTexture(tile, East());
			if (resolver.north)
				return AccessTexture(tile, North());
			if (resolver.south)
				return AccessTexture(tile, South());
			if (resolver.west)
				return AccessTexture(tile, West());
			fprintf(stderr, "AccessTexture: Cannot resolve tile side\n");
			exit(1);
		}

		std::string &AccessTexture(UwefDoc::SidePane::TileMode &tileMode, Resolver resolver)
		{
			if (resolver.east)
				return AccessTexture(tileMode, East());
			if (resolver.north)
				return AccessTexture(tileMode, North());
			if (resolver.south)
				return AccessTexture(tileMode, South());
			if (resolver.west)
				return AccessTexture(tileMode, West());
			fprintf(stderr, "AccessTexture: Cannot resolve tile side\n");
			exit(1);
		}

		void PosOffset(Resolver resolver, int &x, int &y)
		{
			if (resolver.east)
			{
				PosOffset(East(), x, y);
				return;
			}
			if (resolver.north)
			{
				PosOffset(North(), x, y);
				return;
			}
			if (resolver.south)
			{
				PosOffset(South(), x, y);
				return;
			}
			if (resolver.west)
			{
				PosOffset(West(), x, y);
				return;
			}
			fprintf(stderr, "PosOffset: Cannot resolve tile side\n");
			exit(1);
		}
	}

}

namespace UwmfToolLib
{
	bool tileInMap(Map &map, int x, int y, int plane)
	{
		return (unsigned)plane < map.planemaps.size() &&
			(unsigned)x < (unsigned)map.globProp.width &&
			(unsigned)y < (unsigned)map.globProp.height;
	}

	bool tileInMap(Map &map, lwlib::Point3i tilePos)
	{
		return tileInMap(map, tilePos.v[0], tilePos.v[1], tilePos.v[2]);
	}
}

bool UwmfTool::curTileInMap(Map &map)
{
	return tileInMap(map, priv.tilePos.v[0], priv.tilePos.v[1], priv.plane);
}

namespace UwmfToolLib
{
	MapSpot &getMapSpot(Map &map, int x, int y, int plane)
	{
		if (!tileInMap(map,x,y,plane))
		{
			fprintf(stderr, "Invalid tile (%d,%d,%d)\n", x, y, plane);
			exit(1);
		}

		return map.planemaps[plane].spots[y * map.globProp.width + x];
	}

	MapSpot &getMapSpot(Map &map, lwlib::Point3i tilePos)
	{
		return getMapSpot(map, tilePos.v[0], tilePos.v[1], tilePos.v[2]);
	}
}

MapSpot &UwmfTool::curMapSpot(Map &map)
{
	return getMapSpot(map, priv.tilePos.v[0], priv.tilePos.v[1], priv.plane);
}

bool UwmfTool::mapSpotIsSolid(Map &map, const UwmfDoc::Planemap::Spot &spot)
{
	return (unsigned)spot.tileind < map.tiles.size();
}

Map &UwmfTool::getMap(int mapIndex)
{
    if ((unsigned)mapIndex >= priv.maps.size())
        priv.maps.resize(mapIndex+1);
    return priv.maps[mapIndex];
}

bool UwmfTool::mapSpotIsSolid(Map &map, int x, int y, int plane)
{
	return tileInMap(map, x, y, plane) && mapSpotIsSolid(map, getMapSpot(map, x, y, plane));
}

Img_t UwmfTool::getTexture(const std::string &name, ResourceLib::TexFormat::e texFormat)
{
	return priv.resourceMgr->getTexture(name, texFormat);
}

Img_t UwmfTool::getPalettizedTexture(const std::string &name)
{
	return priv.resourceMgr->getPalettizedTexture(name);
}

TileSides::Resolver UwmfTool::getTileSideToDraw(Map &map, int x, int y, int plane)
{
	if (x == priv.tilePos.v[0] && y == priv.tilePos.v[1] && plane == priv.plane)
	{
		return TileSides::Resolver(priv.tileMode);
	}

	MapSpot spot = getMapSpot(map, x, y, plane);
	UwmfDoc::Tile tile = map.tiles[spot.tileind];

	enum RequiresValidSector
	{
		reqSectorNo,
		reqSectorYes,
	};
	typedef std::pair<enum RequiresValidSector, TileMode::e> Pref;
	auto modes = TileMode::all;
	std::swap(modes[0], modes[priv.tileMode]);

	std::vector<Pref> prefs = {
		std::make_pair(reqSectorYes, modes[0]),
		std::make_pair(reqSectorNo, modes[0])
		};
	modes.erase(modes.begin());
	for (auto mode : modes)
		prefs.push_back(std::make_pair(reqSectorYes, mode));
	for (auto mode : modes)
		prefs.push_back(std::make_pair(reqSectorNo, mode));

	for (auto pref : prefs)
	{
		auto reqSector = pref.first;
		auto mode = pref.second;

		auto side = TileSides::Resolver(mode);
		int x2=x,y2=y;
		PosOffset(side, x2, y2);

		const bool foundSector = (reqSector == reqSectorYes &&
			tileInMap(map, x2, y2, plane) &&
			(unsigned)getMapSpot(map, x2, y2, plane).sectorind < map.sectors.size());

		if (!mapSpotIsSolid(map, x2, y2, plane) && (!reqSector || foundSector))
			return side;
	}

	return TileSides::Resolver(TileMode::east);
}

TileSides::Resolver UwmfTool::getCurTileSideToDraw(Map &map)
{
	return getTileSideToDraw(map, priv.tilePos.v[0], priv.tilePos.v[1], priv.plane);
}

Img_t UwmfTool::getTileTexture(Map &map, int x, int y, int plane)
{
	Img_t img;
	lwlib_Zero(img);

	auto side = getTileSideToDraw(map, x, y, plane);

	MapSpot spot = getMapSpot(map, x, y, plane);
	UwmfDoc::Tile tile = map.tiles[spot.tileind];

	img = getTexture(AccessTexture(tile, side));
	if (!img)
		img = getTexture("NOTILE");

	return img;
}

namespace UwmfToolLib
{
	namespace SpotContentTypes
	{
		struct Tile
		{
			using uwmftype = UwmfDoc::Tile;
			const YankMode::e yankMode = YankMode::Tile;
		};
		struct Sector
		{
			using uwmftype = UwmfDoc::Sector;
			const YankMode::e yankMode = YankMode::Sector;
		};
		struct Zone
		{
			using uwmftype = UwmfDoc::Zone;
			const YankMode::e yankMode = YankMode::Zone;
		};
		struct Tag        { };
	}

	template <typename T>
	class SpotContentVariant
	{
	public:
		T &tile, &sector, &zone;

		SpotContentVariant(T &tile_, T &sector_, T &zone_) :
			tile(tile_), sector(sector_), zone(zone_)
		{
		}

		T &resolve(SpotContentTypes::Tile x)
		{
			return tile;
		}

		T &resolve(SpotContentTypes::Sector x)
		{
			return sector;
		}

		T &resolve(SpotContentTypes::Zone x)
		{
			return zone;
		}
	};

	template <typename T>
	SpotContentVariant<T> MakeSpotContentVariant(T &tile, T &sector, T &zone)
	{
		return SpotContentVariant<T>(tile,sector,zone);
	}

	template <typename T1, typename T2, typename T3>
	class SpotContentVariant3
	{
	public:
		T1 &tile;
		T2 &sector;
		T3 &zone;

		SpotContentVariant3(T1 &tile_, T2 &sector_, T3 &zone_) :
			tile(tile_), sector(sector_), zone(zone_)
		{
		}

		T1 &resolve(SpotContentTypes::Tile x)
		{
			return tile;
		}

		T2 &resolve(SpotContentTypes::Sector x)
		{
			return sector;
		}

		T3 &resolve(SpotContentTypes::Zone x)
		{
			return zone;
		}
	};

	template <typename T1, typename T2, typename T3, typename T4>
	class SpotContentVariant4
	{
	public:
		T1 &tile;
		T2 &sector;
		T3 &zone;
		T4 &tag;

		SpotContentVariant4(T1 &tile_, T2 &sector_, T3 &zone_, T4 &tag_) :
			tile(tile_), sector(sector_), zone(zone_), tag(tag_)
		{
		}

		T1 &resolve(SpotContentTypes::Tile x)
		{
			return tile;
		}

		T2 &resolve(SpotContentTypes::Sector x)
		{
			return sector;
		}

		T3 &resolve(SpotContentTypes::Zone x)
		{
			return zone;
		}

		T4 &resolve(SpotContentTypes::Tag x)
		{
			return tag;
		}
	};

	template <typename T1, typename T2, typename T3>
	SpotContentVariant3<T1,T2,T3> MakeSpotContentVariant3(T1 &tile, T2 &sector, T3 &zone)
	{
		return SpotContentVariant3<T1,T2,T3>(tile,sector,zone);
	}

	typedef SpotContentVariant3<UwmfDoc::Tile, UwmfDoc::Sector, UwmfDoc::Zone> UwmfContent;

	template <typename T1, typename T2, typename T3, typename T4>
	SpotContentVariant4<T1,T2,T3,T4> MakeSpotContentVariant4(T1 &tile, T2 &sector, T3 &zone, T4 &tag)
	{
		return SpotContentVariant4<T1,T2,T3,T4>(tile,sector,zone,tag);
	}

	template <typename T>
	void addPropertyToEdit(const char *itemName, UwmfDoc::OptionalProperty<T> &prop, lwlib::Edit *edit)
	{
		edit->addItem_group(itemName);
		edit->addItem_bool("defined", &prop.aspair().first);
		addItem_generic("val", &prop.aspair().second, edit);
		edit->navigateBack();

		int flg = edit->getItemFlags(itemName);
		lwlib_SetBitLValue(flg, Edit_ItemFlag::GroupExpand, prop.aspair().first);
		edit->setItemFlags(itemName, flg);
	}

	template <typename UwmfContentType>
	void addTileToEdit(UwmfContentType &tile, lwlib::Edit *edit);

	template <>
	void addTileToEdit<UwmfDoc::Tile>(UwmfDoc::Tile &tile, lwlib::Edit *edit)
	{
		edit->addItem_string("textureEast", &tile.textureEast);
		edit->addItem_string("textureNorth", &tile.textureNorth);
		edit->addItem_string("textureSouth", &tile.textureSouth);
		edit->addItem_string("textureWest", &tile.textureWest);
		edit->addItem_bool("blockingEast", &tile.blockingEast);
		edit->addItem_bool("blockingNorth", &tile.blockingNorth);
		edit->addItem_bool("blockingSouth", &tile.blockingSouth);
		edit->addItem_bool("blockingWest", &tile.blockingWest);
		edit->addItem_bool("offsetVertical", &tile.offsetVertical);
		edit->addItem_bool("offsetHorizontal", &tile.offsetHorizontal);
		edit->addItem_bool("dontOverlay", &tile.dontOverlay);
		edit->addItem_bool("bright", &tile.bright);
		edit->addItem_bool("decal", &tile.decal);
		edit->addItem_bool("raypass", &tile.raypass);
		addPropertyToEdit("mapped", tile.mapped, edit);
		edit->addItem_string("comment", &tile.comment);
		addPropertyToEdit("soundSequence", tile.soundSequence, edit);
		addPropertyToEdit("textureOverhead", tile.textureOverhead, edit);
		edit->addItem_int("slideStyle", &tile.slideStyle);
		edit->addItem_bool("textureFlip", &tile.textureFlip);
	}

	template <>
	void addTileToEdit<UwmfDoc::Sector>(UwmfDoc::Sector &sector, lwlib::Edit *edit)
	{
		edit->addItem_string("textureCeiling", &sector.textureCeiling);
		edit->addItem_string("textureFloor", &sector.textureFloor);
	}

	template <>
	void addTileToEdit<UwmfDoc::Zone>(UwmfDoc::Zone &zone, lwlib::Edit *edit)
	{
		edit->addItem_string("comment", &zone.comment);
	}

	template <typename SpotContentType, typename ContentEdit>
	void handleMoveInTileEdit(SpotContentType contentType,
		ContentEdit &tileEdit, Map &map, lwlib::Point3i curTilePos,
		UseCountVec &tileUseCounts)
	{
		if (tileInMap(map, curTilePos))
		{
			auto curSpot = getMapSpot(map, curTilePos);

			auto content = MakeSpotContentVariant3(map.tiles, map.sectors, map.zones);
			auto &tiles = content.resolve(contentType);

			auto &te = tileEdit;

			if (curTilePos.v[0] != te.pos.v[0] || curTilePos.v[1] != te.pos.v[1] ||
				curTilePos.v[2] != te.plane)
			{
				te.starttile = te.tile = ContentEdit().tile;
				te.pos = lwlib::vec2i_zero();
				te.plane = 0;

				auto &spot = curSpot;
				auto spotcontentind = MakeSpotContentVariant3(spot.tileind, spot.sectorind, spot.zoneind);
				auto &spottileind = spotcontentind.resolve(contentType);

				if ((unsigned)spottileind < tiles.size())
				{
					te.starttile = te.tile = tiles[spottileind];
					te.pos = lwlib::vec2i(curTilePos.v[0], curTilePos.v[1]);
					te.plane = curTilePos.v[2];
				}
			}
		}
	}

	template <typename SpotContentType, typename ContentEdit>
	void tileEdit_UpdateEdit(SpotContentType contentType,
		ContentEdit &tileEdit, Map &map, lwlib::Point3i curTilePos,
		UseCountVec &tileUseCounts, lwlib::Edit *edit, const char *itemName)
	{
		lwlib_Edit_AddGroup(edit, itemName,
			addTileToEdit(tileEdit.tile, edit));

		auto contentexists = [&]() -> bool
		{
			if (tileInMap(map, curTilePos))
			{
				auto content = MakeSpotContentVariant3(map.tiles, map.sectors, map.zones);
				auto &tiles = content.resolve(contentType);

				auto spot = getMapSpot(map, curTilePos);
				auto spotcontentind = MakeSpotContentVariant3(spot.tileind, spot.sectorind, spot.zoneind);
				auto &spottileind = spotcontentind.resolve(contentType);

				return (unsigned)spottileind < tiles.size();
			}
			return false;
		};

		int flg = edit->getItemFlags(itemName);
		lwlib_SetBitLValue(flg, Edit_ItemFlag::GroupExpand, contentexists());
		edit->setItemFlags(itemName, flg);

		if (edit->isActive())
		{
			handleMoveInTileEdit(contentType, tileEdit, map,
				curTilePos, tileUseCounts);
		}
	}

	void addThingToEdit(UwmfDoc::Thing &thing, lwlib::Edit *edit)
	{
		edit->addItem_string("type", &thing.type);
		edit->addItem_double("x", &thing.x);
		edit->addItem_double("y", &thing.y);
		edit->addItem_double("z", &thing.z);
		edit->addItem_int("angle", &thing.angle);
		edit->addItem_bool("ambush", &thing.ambush);
		edit->addItem_bool("patrol", &thing.patrol);
		edit->addItem_bool("skill1", &thing.skill1);
		edit->addItem_bool("skill2", &thing.skill2);
		edit->addItem_bool("skill3", &thing.skill3);
		edit->addItem_bool("skill4", &thing.skill4);
		edit->addItem_string("comment", &thing.comment);
	}

	void thingEdit_UpdateEdit(ThingEdit &thingEdit, lwlib::Edit *edit,
		const char *itemName)
	{
		lwlib_Edit_AddGroup(edit, itemName,
			addThingToEdit(thingEdit.first, edit));

		int flg = edit->getItemFlags(itemName);
		lwlib_SetBitLValue(flg, Edit_ItemFlag::GroupExpand, thingEdit.second);
		edit->setItemFlags(itemName, flg);
	}

	void addTriggerToEdit(UwmfDoc::Trigger &trigger, lwlib::Edit *edit)
	{
		edit->addItem_string("action", &trigger.action);
		edit->addItem_int("arg0", &trigger.arg0);
		edit->addItem_int("arg1", &trigger.arg1);
		edit->addItem_int("arg2", &trigger.arg2);
		edit->addItem_int("arg3", &trigger.arg3);
		edit->addItem_int("arg4", &trigger.arg4);
		edit->addItem_bool("activateEast", &trigger.activateEast);
		edit->addItem_bool("activateNorth", &trigger.activateNorth);
		edit->addItem_bool("activateSouth", &trigger.activateSouth);
		edit->addItem_bool("activateWest", &trigger.activateWest);
		edit->addItem_bool("playerCross", &trigger.playerCross);
		edit->addItem_bool("playerUse", &trigger.playerUse);
		edit->addItem_bool("monsterUse", &trigger.monsterUse);
		edit->addItem_int("monsterUseFilter", &trigger.monsterUseFilter);
		edit->addItem_bool("repeatable", &trigger.repeatable);
		edit->addItem_bool("secret", &trigger.secret);
		edit->addItem_string("comment", &trigger.comment);
	}

	void triggerEdit_UpdateEdit(TriggerEdit &triggerEdit, lwlib::Edit *edit,
		const char *itemName)
	{
		lwlib_Edit_AddGroup(edit, itemName,
			addTriggerToEdit(triggerEdit.first, edit));

		int flg = edit->getItemFlags(itemName);
		lwlib_SetBitLValue(flg, Edit_ItemFlag::GroupExpand, triggerEdit.second);
		edit->setItemFlags(itemName, flg);
	}
}

void UwmfTool::map_UpdateEdit(lwlib::Edit *edit)
{
	Map &map = getMap(priv.mapIndex);

	edit->addItem_int("tilePos.x", &lwlib_X(priv.tilePos));
	edit->addItem_int("tilePos.y", &lwlib_Y(priv.tilePos));
	edit->addItem_int("width", &priv.globPropEdit.width);
	edit->addItem_int("height", &priv.globPropEdit.height);
	edit->addItem_string("name", &priv.globPropEdit.name);

	const auto curTilePos = lwlib::vec3i(priv.tilePos.v[0], priv.tilePos.v[1], priv.plane);
	tileEdit_UpdateEdit(SpotContentTypes::Tile(), priv.tileEdit, map, curTilePos,
		priv.tileUseCounts[priv.mapIndex], edit, "tile");
	tileEdit_UpdateEdit(SpotContentTypes::Sector(), priv.sectorEdit, map, curTilePos,
		priv.sectorUseCounts[priv.mapIndex], edit, "sector");
	tileEdit_UpdateEdit(SpotContentTypes::Zone(), priv.zoneEdit, map, curTilePos,
		priv.zoneUseCounts[priv.mapIndex], edit, "zone");
	edit->addItem_int("spot.tag", &priv.spotEdit.tag);
	
	thingEdit_UpdateEdit(priv.thingEdit, edit, "thing");
	triggerEdit_UpdateEdit(priv.triggerEdit, edit, "trigger");

	edit->addItem_bool("forceAddTile", &priv.tileEdit.forceAdd);
	edit->addItem_bool("forceAddSector", &priv.sectorEdit.forceAdd);
	edit->addItem_bool("forceAddZone", &priv.zoneEdit.forceAdd);
}

namespace UwmfToolLib
{
	template <typename SpotContentType>
	void resetTileUseCount(SpotContentType contentType, const Map &map, UseCountVec &v)
	{
		unsigned ntiles = map.tiles.size();
		unsigned nsectors = map.sectors.size();
		unsigned nzones = map.zones.size();
		unsigned int ncontent;
		{
			auto var = MakeSpotContentVariant(ntiles, nsectors, nzones);
			ncontent = var.resolve(contentType);
		}

		v.clear();
		v.resize(ncontent);

		for (const auto &planemap : map.planemaps)
		{
			for (const auto &spot : planemap.spots)
			{
				int contentind;
				{
					auto var = MakeSpotContentVariant(spot.tileind, spot.sectorind, spot.zoneind);
					contentind = var.resolve(contentType);
				}
				if ((unsigned)contentind < ncontent)
					v[contentind]++;
			}
		}
	}
}

namespace UwmfToolLib
{
	std::string MapFilePath(std::string dirPath, int mapind)
	{
		std::stringstream ss;
		ss << dirPath << "map" << std::hex << std::setw(2) << std::setfill('0') << (mapind + 1) << ".uwmf";
		return ss.str();
	}

	namespace EmitToPlainText
	{
		class Quoted
		{
		public:
			std::string content;

			explicit Quoted(std::string content_) : content(content_)
			{
			}
		};

		class Boolean
		{
		public:
			bool content;

			explicit Boolean(bool content_) : content(content_)
			{
			}
		};

		class PropertySpacer
		{
		public:
			std::string gap;

			static PropertySpacer &getInstance();
		};

		PropertySpacer &PropertySpacer::getInstance()
		{
			static PropertySpacer inst;
			return inst;
		}

		inline std::string &propGap()
		{
			return PropertySpacer::getInstance().gap;
		}

		template <typename T>
		class Property
		{
		public:
			std::string name;
			T v;
			bool hasDefault;
			T noemit;

			Property(std::string name_, T v_) : name(name_), v(v_), hasDefault(false)
			{
			}

			Property(std::string name_, T v_, T noemit_) : name(name_), v(v_), hasDefault(true), noemit(noemit_)
			{
			}
		};

		template <typename T>
		const Property<T> MakeProperty(std::string name, const T &v)
		{
			return Property<T>(name, v);
		}

		template <typename T>
		const Property<T> MakeProperty(std::string name, const T &v, const T &noemit)
		{
			return Property<T>(name, v, noemit);
		}

		std::ostream &operator<<(std::ostream &os, const Quoted &quoted)
		{
			os << '"' << quoted.content << '"';
			return os;
		}

		std::ostream &operator<<(std::ostream &os, const Boolean &boolean)
		{
			os << (boolean.content ? "true" : "false");
			return os;
		}

		template <typename T>
		std::ostream &operator<<(std::ostream &os, const Property<T> &property)
		{
			if (!(property.hasDefault && property.noemit == property.v))
				os << propGap() << property.name << " = " << property.v << ';' << std::endl;
			return os;
		}

		std::ostream &operator<<(std::ostream &os, const Property<std::string> &property)
		{
			if (!(property.hasDefault && property.noemit == property.v))
				os << propGap() << property.name << " = " << Quoted(property.v) << ';' << std::endl;
			return os;
		}

		std::ostream &operator<<(std::ostream &os, const Property<bool> &property)
		{
			if (!(property.hasDefault && property.noemit == property.v))
				os << propGap() << property.name << " = " << Boolean(property.v) << ';' << std::endl;
			return os;
		}

		template <typename T>
		std::ostream &operator<<(std::ostream &os, const Property<UwmfDoc::OptionalProperty<T> > &property)
		{
			if (!(property.hasDefault && property.noemit == property.v))
				os << Property<T>(property.name, property.v.val());
			return os;
		}

		void Emit(const Map &map, std::ostream &os)
		{
			const UwmfDoc::Tile dftTile;
			const UwmfDoc::Sector dftSector;
			const UwmfDoc::Zone dftZone;
			const UwmfDoc::Plane dftPlane;
			const UwmfDoc::Thing dftThing;
			const UwmfDoc::Trigger dftTrigger;

			propGap() = "";
			os << MakeProperty("namespace", map.globProp.ns);
			os << MakeProperty("name", map.globProp.name);
			os << MakeProperty("wadName", map.globProp.wadName);
			os << MakeProperty("tileSize", map.globProp.tileSize);
			os << MakeProperty("width", map.globProp.width);
			os << MakeProperty("height", map.globProp.height);
			os << std::endl;

			propGap() = "    ";
			auto emitTile = [&](const UwmfDoc::Tile &tile) {
				os << "tile" << std::endl;
				os << '{' << std::endl;
				os << MakeProperty("textureEast", tile.textureEast);
				os << MakeProperty("textureNorth", tile.textureNorth);
				os << MakeProperty("textureSouth", tile.textureSouth);
				os << MakeProperty("textureWest", tile.textureWest);
				os << MakeProperty("blockingEast", tile.blockingEast, dftTile.blockingEast);
				os << MakeProperty("blockingNorth", tile.blockingNorth, dftTile.blockingNorth);
				os << MakeProperty("blockingSouth", tile.blockingSouth, dftTile.blockingSouth);
				os << MakeProperty("blockingWest", tile.blockingWest, dftTile.blockingWest);
				os << MakeProperty("offsetVertical", tile.offsetVertical, dftTile.offsetVertical);
				os << MakeProperty("offsetHorizontal", tile.offsetHorizontal, dftTile.offsetHorizontal);
				os << MakeProperty("dontOverlay", tile.dontOverlay, dftTile.dontOverlay);
				os << MakeProperty("bright", tile.bright, dftTile.bright);
				os << MakeProperty("decal", tile.decal, dftTile.decal);
				os << MakeProperty("raypass", tile.raypass, dftTile.raypass);
				os << MakeProperty("mapped", tile.mapped, dftTile.mapped);
				os << MakeProperty("comment", tile.comment, dftTile.comment);
				os << MakeProperty("soundSequence", tile.soundSequence, dftTile.soundSequence);
				os << MakeProperty("textureOverhead", tile.textureOverhead, dftTile.textureOverhead);
				os << MakeProperty("slideStyle", tile.slideStyle, dftTile.slideStyle);
				os << MakeProperty("textureFlip", tile.textureFlip, dftTile.textureFlip);
				os << '}' << std::endl;
			};
			std::for_each(map.tiles.begin(), map.tiles.end(), emitTile);
			os << std::endl;

			auto emitSector = [&](const UwmfDoc::Sector &sector) {
				os << "sector" << std::endl;
				os << '{' << std::endl;
				os << MakeProperty("textureCeiling", sector.textureCeiling);
				os << MakeProperty("textureFloor", sector.textureFloor);
				os << MakeProperty("comment", sector.comment, dftSector.comment);
				os << '}' << std::endl;
			};
			std::for_each(map.sectors.begin(), map.sectors.end(), emitSector);
			os << std::endl;

			auto emitZone = [&](const UwmfDoc::Zone &zone) {
				os << "zone" << std::endl;
				os << '{' << std::endl;
				os << MakeProperty("comment", zone.comment, dftZone.comment);
				os << '}' << std::endl;
			};
			std::for_each(map.zones.begin(), map.zones.end(), emitZone);
			os << std::endl;

			auto emitPlane = [&](const UwmfDoc::Plane &plane) {
				os << "plane" << std::endl;
				os << '{' << std::endl;
				os << MakeProperty("depth", plane.depth);
				os << MakeProperty("comment", plane.comment, dftPlane.comment);
				os << '}' << std::endl;
			};
			std::for_each(map.planes.begin(), map.planes.end(), emitPlane);
			os << std::endl;

			auto emitPlanemap = [&](const UwmfDoc::Planemap &planemap) {
				unsigned nspots = 0;
				auto emitSpot = [&](const UwmfDoc::Planemap::Spot &spot) {
					os << "    " << '{' << spot.tileind << ',' << spot.sectorind << ',' << spot.zoneind;
					if (spot.tag != 0)
						os << ',' << spot.tag;
					os << '}';
					nspots++;
					if (nspots != planemap.spots.size())
						os << ',';
					os << std::endl;
				};
				os << "planeMap" << std::endl;
				os << '{' << std::endl;
				std::for_each(planemap.spots.begin(), planemap.spots.end(), emitSpot);
				os << '}' << std::endl;
			};
			std::for_each(map.planemaps.begin(), map.planemaps.end(), emitPlanemap);
			os << std::endl;

			auto emitThing = [&](const UwmfDoc::Thing &thing) {
				os << "thing" << std::endl;
				os << '{' << std::endl;
				os << MakeProperty("type", thing.type);
				os << MakeProperty("x", thing.x);
				os << MakeProperty("y", thing.y);
				os << MakeProperty("z", thing.z);
				os << MakeProperty("angle", thing.angle, dftThing.angle);
				os << MakeProperty("ambush", thing.ambush, dftThing.ambush);
				os << MakeProperty("patrol", thing.patrol, dftThing.patrol);
				os << MakeProperty("skill1", thing.skill1);
				os << MakeProperty("skill2", thing.skill2);
				os << MakeProperty("skill3", thing.skill3);
				os << MakeProperty("skill4", thing.skill4);
				os << MakeProperty("comment", thing.comment, dftThing.comment);
				os << '}' << std::endl;
			};
			std::for_each(map.things.begin(), map.things.end(), emitThing);
			os << std::endl;

			auto emitTrigger = [&](const UwmfDoc::Trigger &trigger) {
				os << "trigger" << std::endl;
				os << '{' << std::endl;
				os << MakeProperty("x", trigger.x);
				os << MakeProperty("y", trigger.y);
				os << MakeProperty("z", trigger.z);
				os << MakeProperty("action", trigger.action);
				os << MakeProperty("arg0", trigger.arg0, dftTrigger.arg0);
				os << MakeProperty("arg1", trigger.arg1, dftTrigger.arg1);
				os << MakeProperty("arg2", trigger.arg2, dftTrigger.arg2);
				os << MakeProperty("arg3", trigger.arg3, dftTrigger.arg3);
				os << MakeProperty("arg4", trigger.arg4, dftTrigger.arg4);
				os << MakeProperty("activateEast", trigger.activateEast, dftTrigger.activateEast);
				os << MakeProperty("activateNorth", trigger.activateNorth, dftTrigger.activateNorth);
				os << MakeProperty("activateSouth", trigger.activateSouth, dftTrigger.activateSouth);
				os << MakeProperty("activateWest", trigger.activateWest, dftTrigger.activateWest);
				os << MakeProperty("playerCross", trigger.playerCross, dftTrigger.playerCross);
				os << MakeProperty("playerUse", trigger.playerUse, dftTrigger.playerUse);
				os << MakeProperty("monsterUse", trigger.monsterUse, dftTrigger.monsterUse);
				os << MakeProperty("monsterUseFilter", trigger.monsterUseFilter, dftTrigger.monsterUseFilter);
				os << MakeProperty("repeatable", trigger.repeatable, dftTrigger.repeatable);
				os << MakeProperty("secret", trigger.secret, dftTrigger.secret);
				os << MakeProperty("comment", trigger.comment, dftTrigger.comment);
				os << '}' << std::endl;
			};
			std::for_each(map.triggers.begin(), map.triggers.end(), emitTrigger);
		}
	}
}

void UwmfTool::loadMaps()
{
	typedef std::vector<Map> MapVec;

	if (priv.uwefDoc->numMaps > 0)
		priv.mapIndex = std::min(priv.uwefDoc->numMaps - 1, priv.mapIndex);
	else
		priv.mapIndex = 0;

	priv.maps.clear();
	priv.maps.resize(priv.uwefDoc->numMaps);
	for (MapVec::iterator it = priv.maps.begin(); it != priv.maps.end(); ++it)
	{
		Map &map = *it;

		unsigned int mapInd = it - priv.maps.begin();
		priv.tileUseCounts[mapInd].clear();
		priv.sectorUseCounts[mapInd].clear();
		priv.zoneUseCounts[mapInd].clear();

		const std::string path = MapFilePath(priv.uwefDoc->mapPath, it - priv.maps.begin());

		FILE *fp = fopen(path.c_str(), "r");
		if (fp != NULL)
		{
			parse(fp, map);
			resetTileUseCounts(map, mapInd);
			fclose(fp);
		}
	}
}

void UwmfTool::resetTileUseCounts(Map &map, unsigned int mapInd)
{
	resetTileUseCount(SpotContentTypes::Tile(), map, priv.tileUseCounts[mapInd]);
	resetTileUseCount(SpotContentTypes::Sector(), map, priv.sectorUseCounts[mapInd]);
	resetTileUseCount(SpotContentTypes::Zone(), map, priv.zoneUseCounts[mapInd]);
}

namespace UwmfToWadWriter
{
#pragma pack(push,1)
	struct Header
	{
		char pwad[4];
		uint32_t numentries;
		uint32_t diroff;
	};

	struct Dirent
	{
		uint32_t lumpoff;
		uint32_t lumpsize;
		char name[8];
	};
#pragma pack(pop)

	std::string StringToUpper(std::string str)
	{
		std::for_each(str.begin(), str.end(), ::toupper);
		return str;
	}

	void Write(const Map &map, std::string wadname, std::string wadpath)
	{
		std::stringstream fp_ss;
		fp_ss << wadpath << wadname << ".wad";
		wadpath = fp_ss.str();
		FILE *fp = fopen(wadpath.c_str(), "wb");
		if (fp != NULL)
		{
			std::stringstream ss;
			EmitToPlainText::Emit(map, ss);
			const std::string textmap = ss.str();

			Header hdr;
			memcpy(hdr.pwad, "PWAD", 4);
			hdr.numentries = LittleLong(3);
			hdr.diroff = LittleLong(sizeof(Header) + textmap.size());

			Dirent dirent;
			memset(&dirent, 0, sizeof(dirent));

			fwrite(&hdr, sizeof(Header), 1, fp);
			fwrite(textmap.data(), textmap.size(), 1, fp);

			dirent.lumpoff = LittleLong(sizeof(Header));
			dirent.lumpsize = LittleLong(0);
			memset(dirent.name, '\0', 8);
			snprintf(dirent.name, 8, "%s", StringToUpper(wadname).c_str());
			fwrite(&dirent, sizeof(Dirent), 1, fp);

			dirent.lumpoff = LittleLong(sizeof(Header));
			dirent.lumpsize = LittleLong(textmap.size());
			memset(dirent.name, '\0', 8);
			snprintf(dirent.name, 8, "TEXTMAP");
			fwrite(&dirent, sizeof(Dirent), 1, fp);

			dirent.lumpoff = LittleLong(sizeof(Header) + textmap.size());
			dirent.lumpsize = LittleLong(0);
			memset(dirent.name, '\0', 8);
			snprintf(dirent.name, 8, "ENDMAP");
			fwrite(&dirent, sizeof(Dirent), 1, fp);

			fclose(fp);
		}
	}
}

void UwmfTool::saveMaps()
{
	typedef std::vector<Map> MapVec;

	for (MapVec::const_iterator it = priv.maps.begin(); it != priv.maps.end(); ++it)
	{
		const Map &map = *it;

		const std::string path = MapFilePath(priv.uwefDoc->mapPath, it - priv.maps.begin());

		std::fstream fs;
		fs.open(path, std::ios::out | std::ios::trunc);
		if (fs)
		{
			EmitToPlainText::Emit(map, fs);
			fs.close();
		}

		if (!map.globProp.wadName.empty())
		{
			UwmfToWadWriter::Write(map, map.globProp.wadName, priv.uwefDoc->wadPath);
		}
	}
}

void UwmfTool::tilePosMotion()
{
	int i;
	bool panning;
	Point2i mouseMove;

	const Map &map = getMap(priv.mapIndex);
	const auto maxpos = std::max(map.globProp.width, map.globProp.height);

	panning = priv.commandSet.panView->pending();

	mouseMove = priv.mouse->getMove();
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
			if (panning)
			{
				lwlib_C(priv.pan, i) -= priv.grid;
			}

			lwlib_C(priv.tileMove, i) -= 1.0;
		}
		while (lwlib_C(priv.tileMove, i) < 0.0)
		{
			lwlib_C(priv.tilePos, i)--;
			if (panning)
			{
				lwlib_C(priv.pan, i) += priv.grid;
			}

			lwlib_C(priv.tileMove, i) += 1.0;
		}

		if (priv.tilePos.v[i] < -maxpos)
			priv.tilePos.v[i] = -maxpos;
		if (priv.tilePos.v[i] > maxpos*2)
			priv.tilePos.v[i] = maxpos*2;
	}
}

void UwmfTool::panMotion()
{
	int i;
	Point2i glDims;

	glDims = mainWindowDims();

	if (view3DHasFocus())
	{
		priv.pan.v[0] = -priv.tilePos.v[0] * priv.grid + (glDims.v[0]/2);
		priv.pan.v[1] = -priv.tilePos.v[1] * priv.grid + (glDims.v[1]/2);
	}

	for (i = 0; i < 2; i++)
	{
		if (lwlib_C(priv.tilePos, i) * priv.grid < 
			-lwlib_C(priv.pan, i))
		{
			lwlib_C(priv.pan, i) = -lwlib_C(priv.tilePos, i) * 
				priv.grid;
		}
		else if ((lwlib_C(priv.tilePos, i) + 1) * priv.grid > 
			-lwlib_C(priv.pan, i) + lwlib_C(glDims, i))
		{
			lwlib_C(priv.pan, i) = lwlib_C(glDims, i) - 
				((lwlib_C(priv.tilePos, i) + 1) * priv.grid);
		}
	}

	if (priv.commandSet.zoomIn->pending())
	{
		priv.grid += 16;
		if (priv.grid > 128)
		{
			priv.grid = 128;
		}
	}

	if (priv.commandSet.zoomOut->pending())
	{
		priv.grid -= 16;
		if (priv.grid <= 0)
		{
			priv.grid = 16;
		}
	}

	if (usesActorGrid(priv.yank.mode))
	{
		auto clipLimits = [&]() {
			lwlib::clipl(priv.actorGridTiles, 1, 8);
		};

		if (priv.commandSet.actorGridZoomIn->pending())
		{
			priv.actorGridTiles <<= 1;
			clipLimits();
		}

		if (priv.commandSet.actorGridZoomOut->pending())
		{
			priv.actorGridTiles >>= 1;
			clipLimits();
		}
	}
}

void UwmfTool::setYankMode(YankMode::e yankMode)
{
	priv.yank.mode = yankMode;
	if (yankMode != YankMode::TileBox)
	{
		priv.yank.tileBoxForming = false;
		lwlib_Zero(priv.yank.tileBox);
	}
}

void UwmfTool::copyPlanes(Map &dst, int dx, int dy,
	const Map &src, int sx, int sy, int w, int h)
{
	int x, y;

	if ((unsigned)priv.plane >= src.planemaps.size())
		return;
	if ((unsigned)priv.plane >= dst.planemaps.size())
		return;

	auto &srcplane = src.planemaps[priv.plane];
	auto &dstplane = dst.planemaps[priv.plane];

	for (x = 0; x < w; x++)
	{
		for (y = 0; y < h; y++)
		{
			if ((unsigned)(sx+x) >= (unsigned)src.globProp.width)
				continue;
			if ((unsigned)(sy+y) >= (unsigned)src.globProp.height)
				continue;
			const int srctileind = src.globProp.width * (sy + y) + (sx + x);
			if ((unsigned)srctileind >= srcplane.spots.size())
				continue;

			if ((unsigned)(dx+x) >= (unsigned)dst.globProp.width)
				continue;
			if ((unsigned)(dy+y) >= (unsigned)dst.globProp.height)
				continue;
			const int dsttileind = dst.globProp.width * (dy + y) + (dx + x);
			if ((unsigned)dsttileind >= dstplane.spots.size())
				continue;

			dstplane.spots[dsttileind] = srcplane.spots[srctileind];
		}
	}
}

void UwmfTool::yankTile()
{
	Point2i pos;
	Vector2i span;
	Yank *yank;

	Map &map = getMap(priv.mapIndex);
	yank = &priv.yank;

	if (yank->mode == YankMode::TileBox)
	{
		if (yank->tileBoxForming)
		{
			lwlib_box_upper(yank->tileBox) = priv.tilePos;
			yank->tileBox = box_normalize(yank->tileBox);
			yank->tileBoxForming = false;
		}

		pos = lwlib_box_lower(yank->tileBox);
		span = box_span(yank->tileBox);

		yank->map = map;
		copyPlanes(yank->map, 0, 0, map, lwlib_X(pos), 
			lwlib_Y(pos), lwlib_X(span) + 1, lwlib_Y(span) + 1);

		// copy things
		auto box = vec_double(box_grow_upper(yank->tileBox,1));
		std::vector<UwmfDoc::Thing> things;
		std::copy_if(map.things.begin(), map.things.end(),
			std::back_inserter(things),
			[&](const UwmfDoc::Thing &t) -> bool {
				return box_test(box, lwlib::vec2f(t.x, t.y)) &&
					t.z >= priv.plane && t.z < priv.plane + 1;
			});
		for (auto &t : things)
		{
			const auto tpos = lwlib::vec2f(t.x, t.y) - box.p[0];
			vec2_get(tpos, t.x, t.y);
			t.z -= (double)priv.plane;
		}
		yank->things = things;

		// copy triggers
		std::vector<UwmfDoc::Trigger> triggers;
		std::copy_if(map.triggers.begin(), map.triggers.end(),
			std::back_inserter(triggers),
			[&](const UwmfDoc::Trigger &t) -> bool {
				return box_test(box, lwlib::vec2f(t.x + 0.5, t.y + 0.5)) &&
					t.z == priv.plane;
			});
		for (auto &t : triggers)
		{
			const auto tpos = lwlib::vec2i(t.x, t.y) - pos;
			vec2_get(tpos, t.x, t.y);
			t.z -= priv.plane;
		}
		yank->triggers = triggers;
	}
	else if (yank->mode == YankMode::Thing)
	{
		const double actorgridtiles = (double)priv.actorGridTiles;
		const auto tileMoveAdj = ((vec_double(vec_floorint(priv.tileMove * actorgridtiles)) + 0.5) / actorgridtiles);
		const auto pos = (vec_double(priv.tilePos) + tileMoveAdj) - ((1.0 / actorgridtiles) * 0.5);
		const auto box = vec_pair(pos, pos + (1.0 / actorgridtiles));

		std::vector<UwmfDoc::Thing> things;
		std::copy_if(map.things.begin(), map.things.end(),
			std::back_inserter(things),
			[&](const UwmfDoc::Thing &t) -> bool {
				return box_test(box, lwlib::vec2f(t.x, t.y)) &&
					t.z >= priv.plane && t.z < priv.plane + 1;
			});
		for (auto &t : things)
		{
			const auto tpos = (lwlib::vec2f(t.x, t.y) - pos) / (1.0 / actorgridtiles);
			vec2_get(tpos, t.x, t.y);
			t.z -= (double)priv.plane;
		}
		yank->things = things;
	}
	else if (yank->mode == YankMode::Trigger)
	{
		const double actorgridtiles = (double)priv.actorGridTiles;
		const auto tileMoveAdj = ((vec_double(vec_floorint(priv.tileMove * actorgridtiles)) + 0.5) / actorgridtiles);
		const int triggerInd = vec_dot(vec_floorint(tileMoveAdj / (1.0 / actorgridtiles)), lwlib::vec2i(1, priv.actorGridTiles));

		std::vector<UwmfDoc::Trigger> triggers;
		std::for_each(map.triggers.begin(), map.triggers.end(),
			[&](const UwmfDoc::Trigger &t) {
				if (t.x == priv.tilePos.v[0] && t.y == priv.tilePos.v[1] &&
					t.z == priv.plane)
				{
					triggers.push_back(t);
				}
			});
		yank->trigger = ((unsigned)triggerInd < triggers.size()) ? triggers[triggerInd] : UwmfDoc::Trigger();
	}
	else
	{
		priv.yank.spot = curMapSpot(map);

		// allow copying texture while in picker mode
		if (yank->mode == YankMode::Picker)
			copyTexture();
	}
}

namespace UwmfToolLib
{
	template <typename T>
	class SameTileProperties;

	template <>
	class SameTileProperties<UwmfDoc::Tile>
	{
		UwmfDoc::Tile tile;

	public:
		explicit SameTileProperties(UwmfDoc::Tile tile_) : tile(tile_)
		{
		}

		bool operator()(const UwmfDoc::Tile &t) const
		{
			return
				tile.textureEast == t.textureEast &&
				tile.textureNorth == t.textureNorth &&
				tile.textureSouth == t.textureSouth &&
				tile.textureWest == t.textureWest &&
				tile.blockingEast == t.blockingEast &&
				tile.blockingNorth == t.blockingNorth &&
				tile.blockingSouth == t.blockingSouth &&
				tile.blockingWest == t.blockingWest &&
				tile.offsetVertical == t.offsetVertical &&
				tile.offsetHorizontal == t.offsetHorizontal &&
				tile.dontOverlay == t.dontOverlay &&
				tile.bright == t.bright &&
				tile.decal == t.decal &&
				tile.raypass == t.raypass &&
				tile.mapped == t.mapped &&
				tile.comment == t.comment &&
				tile.soundSequence == t.soundSequence &&
				tile.textureOverhead == t.textureOverhead &&
				tile.slideStyle == t.slideStyle &&
				tile.textureFlip == t.textureFlip;
		}
	};

	template <>
	class SameTileProperties<UwmfDoc::Sector>
	{
		UwmfDoc::Sector sector;

	public:
		explicit SameTileProperties(UwmfDoc::Sector sector_) : sector(sector_)
		{
		}

		bool operator()(const UwmfDoc::Sector &t) const
		{
			return
				sector.textureCeiling == t.textureCeiling &&
				sector.textureFloor == t.textureFloor &&
				sector.comment == t.comment;
		}
	};

	template <>
	class SameTileProperties<UwmfDoc::Zone>
	{
		UwmfDoc::Zone zone;

	public:
		explicit SameTileProperties(UwmfDoc::Zone zone_) : zone(zone_)
		{
		}

		bool operator()(const UwmfDoc::Zone &t) const
		{
			return zone.comment == t.comment;
		}
	};

	template <typename T>
	SameTileProperties<T> MakeSameTileProperties(T x)
	{
		return SameTileProperties<T>(x);
	}

	namespace SectorSides
	{
		class Ceiling { };
		class Floor { };

		template <typename SectorSide>
		std::string &AccessTexture(UwmfDoc::Sector &sector, SectorSide sectorSide);

		template <>
		std::string &AccessTexture<Ceiling>(UwmfDoc::Sector &sector, Ceiling sectorSide)
		{
			return sector.textureCeiling;
		}

		template <>
		std::string &AccessTexture<Floor>(UwmfDoc::Sector &sector, Floor sectorSide)
		{
			return sector.textureFloor;
		}

		class Resolver
		{
		public:
			bool ceiling;
			bool floor;

			Resolver(bool ceiling_, bool floor_) :
				ceiling(ceiling_),
				floor(floor_)
			{
			}
		};

		std::string &AccessTexture(UwmfDoc::Sector &sector, Resolver resolver)
		{
			if (resolver.ceiling)
				return AccessTexture(sector, Ceiling());
			if (resolver.floor)
				return AccessTexture(sector, Floor());
			fprintf(stderr, "Cannot resolve sector side\n");
			exit(1);
		}
	}

	inline int &tileUseCount(int tileind, UseCountVec &v)
	{
		if ((unsigned)tileind >= v.size())
			v.resize(tileind + 1);
		return v[tileind];
	}

	namespace AddTileFlags
	{
		enum e
		{
			none = 0,
			forceAdd = 1,
		};

		inline bool isForceAdd(enum e x) { return x == forceAdd; }
	}

	template <typename SpotContentType>
	void addNewTile(SpotContentType contentType, Map &map, UwmfContent uwmfContent,
		int &tileind, UseCountVec &tileUseCounts, AddTileFlags::e flgs)
	{
		auto tile = uwmfContent.resolve(contentType);

		auto var = MakeSpotContentVariant3(map.tiles, map.sectors, map.zones);
		auto &tiles = var.resolve(contentType);

		auto it = isForceAdd(flgs) ? tiles.end() :
			std::find_if(tiles.begin(), tiles.end(), MakeSameTileProperties(tile));
		if (it != tiles.end())
		{
			tileind = it - tiles.begin();
			tileUseCount(tileind, tileUseCounts)++;
		}
		else
		{
			if ((unsigned)tileind < tiles.size())
				tileUseCount(tileind, tileUseCounts)--;
			tileind = -1;

			UseCountVec &v = tileUseCounts;

			UseCountVec::iterator it = std::find(v.begin(), v.end(), 0);
			if (it != v.end())
			{
				tileind = (int)(it - v.begin());
			}
			else
			{
				tiles.resize(tiles.size()+1);
				tileind = tiles.size() - 1;
			}

			tiles[tileind] = tile;
			tileUseCount(tileind, v)++;
		}
	}

	template <typename SpotContentType, typename UwmfTileType>
	void addNewTile(SpotContentType contentType, Map &map, UwmfTileType uwmfTile, int &tileind, UseCountVec &tileUseCounts, AddTileFlags::e flgs)
	{
		UwmfDoc::Tile tile;
		UwmfDoc::Sector sector;
		UwmfDoc::Zone zone;
		auto var = MakeSpotContentVariant3(tile,sector,zone);
		var.resolve(contentType) = uwmfTile;
		addNewTile(contentType, map, UwmfContent(tile,sector,zone), tileind,
			tileUseCounts, flgs);
	}

	class SameThingProperties
	{
		UwmfDoc::Thing thing;

	public:
		explicit SameThingProperties(UwmfDoc::Thing thing_) : thing(thing_)
		{
		}

		bool operator()(const UwmfDoc::Thing &t) const
		{
			const double eps = 0.01;
			return
				thing.type == t.type &&
				fabs(thing.x - t.x) < eps &&
				fabs(thing.y - t.y) < eps &&
				fabs(thing.z - t.z) < eps &&
				thing.angle == t.angle &&
				thing.ambush == t.ambush &&
				thing.patrol == t.patrol &&
				thing.skill1 == t.skill1 &&
				thing.skill2 == t.skill2 &&
				thing.skill3 == t.skill3 &&
				thing.skill4 == t.skill4 &&
				thing.comment == t.comment;
		}
	};

	class SameTriggerProperties
	{
		UwmfDoc::Trigger trigger;

	public:
		explicit SameTriggerProperties(UwmfDoc::Trigger trigger_) : trigger(trigger_)
		{
		}

		bool operator()(const UwmfDoc::Trigger &t) const
		{
			return
				trigger.x == t.x &&
				trigger.y == t.y &&
				trigger.z == t.z &&
				trigger.action == t.action &&
				trigger.arg0 == t.arg0 &&
				trigger.arg1 == t.arg1 &&
				trigger.arg2 == t.arg2 &&
				trigger.arg3 == t.arg3 &&
				trigger.arg4 == t.arg4 &&
				trigger.activateEast == t.activateEast &&
				trigger.activateNorth == t.activateNorth &&
				trigger.activateSouth == t.activateSouth &&
				trigger.activateWest == t.activateWest &&
				trigger.playerCross == t.playerCross &&
				trigger.playerUse == t.playerUse &&
				trigger.monsterUse == t.monsterUse &&
				trigger.monsterUseFilter == t.monsterUseFilter &&
				trigger.repeatable == t.repeatable &&
				trigger.secret == t.secret &&
				trigger.comment == t.comment;
		}
	};
}

void UwmfTool::copyTexture()
{
	Map &map = getMap(priv.mapIndex);
	const MapSpot &spot = curMapSpot(map);

	if ((unsigned)spot.tileind < map.tiles.size())
	{
		UwmfDoc::Tile tile = map.tiles[spot.tileind];
		auto side = getCurTileSideToDraw(map);
		auto texname = AccessTexture(tile, side);
		
		priv.picker->setObjType(UwefPickerLib::ObjType::Texture, texname);
	}
	else if ((unsigned)spot.sectorind < map.sectors.size())
	{
		UwmfDoc::Sector sector = map.sectors[spot.sectorind];
		auto side = SectorSides::Resolver(priv.ceilingMode, !priv.ceilingMode);
		auto texname = AccessTexture(sector, side);

		priv.picker->setObjType(UwefPickerLib::ObjType::Texture, texname);
	}
}

void UwmfTool::insertPicked()
{
	UwefPickerLib::ObjType::e pickerObjType;

	Map &map = getMap(priv.mapIndex);
	MapSpot &spot = curMapSpot(map);

	std::string name; // texture or actor name
	pickerObjType = priv.picker->getObjType(name);

	switch (pickerObjType)
	{
	case UwefPickerLib::ObjType::Texture:
		if ((unsigned)spot.tileind < map.tiles.size())
		{
			UwmfDoc::Tile tile = map.tiles[spot.tileind];
			auto side = getCurTileSideToDraw(map);
			AccessTexture(tile, side) = name;

			addNewTile(SpotContentTypes::Tile(), map,
				tile, spot.tileind, priv.tileUseCounts[priv.mapIndex],
				AddTileFlags::none);
		}
		else if ((unsigned)spot.sectorind < map.sectors.size())
		{
			UwmfDoc::Sector sector = map.sectors[spot.sectorind];
			auto side = SectorSides::Resolver(priv.ceilingMode, !priv.ceilingMode);
			AccessTexture(sector, side) = name;

			addNewTile(SpotContentTypes::Sector(), map,
				sector, spot.sectorind, priv.sectorUseCounts[priv.mapIndex],
				AddTileFlags::none);
		}
		break;
	// this case will not happen!
	case UwefPickerLib::ObjType::Actor:
		const double gridsz = (double)priv.actorGridTiles;
		const auto tileMoveAdj = ((vec_double(vec_floorint(priv.tileMove * gridsz)) + 0.5) / gridsz);
		const auto pos = vec_double(priv.tilePos) + tileMoveAdj;

		UwmfDoc::Thing thing;
		thing.type = name;
		vec2_get(pos, thing.x, thing.y);
		thing.z = (double)priv.plane;
		thing.angle = 0;
		thing.skill1 = true;
		thing.skill2 = true;
		thing.skill3 = true;
		thing.skill4 = true;

		auto it = std::find_if(map.things.begin(), map.things.end(), SameThingProperties(thing));
		if (it == map.things.end())
		{
			map.things.push_back(thing);
		}
		break;
	}
}

void UwmfTool::pasteTileBox()
{
	Point2i pos;
	Vector2i span;
	Yank *yank;

	Map &map = getMap(priv.mapIndex);
	yank = &priv.yank;

	if (yank->tileBoxForming)
	{
		return;
	}

	pos = priv.tilePos;
	span = box_span(yank->tileBox);

	copyPlanes(map, lwlib_X(pos), lwlib_Y(pos), yank->map, 
		0, 0, lwlib_X(span) + 1, lwlib_Y(span) + 1);
	resetTileUseCounts(map, priv.mapIndex);
	
	// paste things
	for (auto thing : priv.yank.things)
	{
		auto thingPos = vec_double(pos) + lwlib::vec2f(thing.x, thing.y);
		vec2_get(thingPos, thing.x, thing.y);
		thing.z += (double)priv.plane;

		auto it = std::find_if(map.things.begin(), map.things.end(), SameThingProperties(thing));
		if (it == map.things.end())
		{
			map.things.push_back(thing);
		}
	}

	// paste triggers
	for (auto trigger : priv.yank.triggers)
	{
		auto triggerPos = pos + lwlib::vec2i(trigger.x, trigger.y);
		vec2_get(triggerPos, trigger.x, trigger.y);
		trigger.z += priv.plane;

		auto it = std::find_if(map.triggers.begin(), map.triggers.end(), SameTriggerProperties(trigger));
		if (it == map.triggers.end())
		{
			map.triggers.push_back(trigger);
		}
	}
}

namespace UwmfToolLib
{
	template <typename SpotContentType>
	void pasteTileInd(SpotContentType contentType, Map &map,
		UwmfDoc::Planemap::Spot &spot, int tileind, UseCountVec &tileUseCounts)
	{
		auto content = MakeSpotContentVariant3(map.tiles, map.sectors, map.zones);
		auto &tiles = content.resolve(contentType);

		auto spotcontentind = MakeSpotContentVariant3(spot.tileind, spot.sectorind, spot.zoneind);
		auto &spottileind = spotcontentind.resolve(contentType);

		if ((unsigned)spottileind < tiles.size())
		{
			tileUseCount(spottileind, tileUseCounts)--;
			spottileind = -1;
		}
		spottileind = tileind;
		if ((unsigned)tileind < tiles.size())
			tileUseCount(tileind, tileUseCounts)++;
	}

	template <typename SpotContentType>
	bool removeTileInd(SpotContentType contentType, Map &map,
		UwmfDoc::Planemap::Spot &spot, UseCountVec &tileUseCounts)
	{
		auto content = MakeSpotContentVariant3(map.tiles, map.sectors, map.zones);
		auto &tiles = content.resolve(contentType);

		auto spotcontentind = MakeSpotContentVariant3(spot.tileind, spot.sectorind, spot.zoneind);
		auto &spottileind = spotcontentind.resolve(contentType);

		if ((unsigned)spottileind < tiles.size())
		{
			tileUseCount(spottileind, tileUseCounts)--;
			spottileind = -1;
			return true;
		}

		return false;
	}
}

void UwmfTool::pasteTile()
{
	Map &map = getMap(priv.mapIndex);

	if (!curTileInMap(map))
		return;
	auto &spot = curMapSpot(map);

	switch (priv.yank.mode)
	{
	case YankMode::Tile:
		pasteTileInd(SpotContentTypes::Tile(), map, spot,
			priv.yank.spot.tileind, priv.tileUseCounts[priv.mapIndex]);

		if (mapSpotIsSolid(map, spot))
		{
			removeTileInd(SpotContentTypes::Zone(), map, spot,
				priv.zoneUseCounts[priv.mapIndex]);
		}
		break;
	case YankMode::Sector:
		pasteTileInd(SpotContentTypes::Sector(), map, spot,
			priv.yank.spot.sectorind, priv.sectorUseCounts[priv.mapIndex]);
		break;
	case YankMode::Zone:
		pasteTileInd(SpotContentTypes::Zone(), map, spot,
			priv.yank.spot.zoneind, priv.zoneUseCounts[priv.mapIndex]);

		//if ((unsigned)spot.zoneind < map.zones.size() && mapSpotIsSolid(map, spot))
		//{
		//	removeTileInd(SpotContentTypes::Tile(), map, spot,
		//		priv.tileUseCounts[priv.mapIndex]);
		//}
		break;
	case YankMode::Preview:
		pasteTileInd(SpotContentTypes::Tile(), map, spot,
			priv.yank.spot.tileind, priv.tileUseCounts[priv.mapIndex]);
		pasteTileInd(SpotContentTypes::Sector(), map, spot,
			priv.yank.spot.sectorind, priv.sectorUseCounts[priv.mapIndex]);
		pasteTileInd(SpotContentTypes::Zone(), map, spot,
			priv.yank.spot.zoneind, priv.zoneUseCounts[priv.mapIndex]);
		break;
	case YankMode::Picker:
		insertPicked();
		break;
	case YankMode::TileBox:
		pasteTileBox();
		break;
	case YankMode::Thing:
		{
			const double actorgridtiles = (double)priv.actorGridTiles;
			const auto tileMoveAdj = ((vec_double(vec_floorint(priv.tileMove * actorgridtiles)) + 0.5) / actorgridtiles);
			const auto pos = (vec_double(priv.tilePos) + tileMoveAdj) - ((1.0 / actorgridtiles) * 0.5);

			for (auto thing : priv.yank.things)
			{
				auto thingPos = pos + (lwlib::vec2f(thing.x, thing.y) *
					(1.0 / actorgridtiles));
				vec2_get(thingPos, thing.x, thing.y);
				thing.z += (double)priv.plane;

				auto it = std::find_if(map.things.begin(), map.things.end(), SameThingProperties(thing));
				if (it == map.things.end())
				{
					map.things.push_back(thing);
				}
			}
		}
		break;
	case YankMode::Trigger:
		{
			const double actorgridtiles = (double)priv.actorGridTiles;
			const auto tileMoveAdj = ((vec_double(vec_floorint(priv.tileMove * actorgridtiles)) + 0.5) / actorgridtiles);
			const int triggerInd = vec_dot(vec_floorint(tileMoveAdj / (1.0 / actorgridtiles)), lwlib::vec2i(1, priv.actorGridTiles));

			std::vector<UwmfDoc::Trigger *> ptriggers;
			std::for_each(map.triggers.begin(), map.triggers.end(),
				[&](UwmfDoc::Trigger &t) {
					if (t.x == priv.tilePos.v[0] && t.y == priv.tilePos.v[1] &&
						t.z == priv.plane)
					{
						ptriggers.push_back(&t);
					}
				});
			if ((unsigned)triggerInd < ptriggers.size() && !priv.yank.trigger.action.empty())
			{
				auto *it = ptriggers[triggerInd];
				auto &dest = *it;
				dest = priv.yank.trigger;
				dest.x = priv.tilePos.v[0];
				dest.y = priv.tilePos.v[1];
				dest.z = priv.plane;
			}
			else if ((unsigned)triggerInd == ptriggers.size())
			{
				map.triggers.push_back(priv.yank.trigger);
				auto &dest = map.triggers.back();
				dest.x = priv.tilePos.v[0];
				dest.y = priv.tilePos.v[1];
				dest.z = priv.plane;
			}
		}
		break;
	default:
		break;
	}
}

namespace UwmfToolLib
{
	template <typename SpotContentType>
	void handleTileForceAdd(SpotContentType contentType,
		Map &map, UwmfDoc::Planemap::Spot &curSpot,
		lwlib::Point2i curTilePos, int curPlane,
		UseCountVec &tileUseCounts, YankMode::e yankMode)
	{
		if (yankMode != SpotContentType().yankMode)
			return;

		auto tile = typename SpotContentType::uwmftype();

		auto content = MakeSpotContentVariant3(map.tiles, map.sectors, map.zones);
		auto &tiles = content.resolve(contentType);

		{
			auto &spot = curSpot;
			auto spotcontentind = MakeSpotContentVariant3(spot.tileind, spot.sectorind, spot.zoneind);
			auto &spottileind = spotcontentind.resolve(contentType);

			if ((unsigned)spottileind < tiles.size())
			{
				tile = tiles[spottileind];
			}
		}

		{
			int x, y;
			vec2_get(curTilePos, x, y);

			if (tileInMap(map, x, y, curPlane))
			{
				MapSpot &spot = getMapSpot(map, x, y, curPlane);
				auto spotcontentind = MakeSpotContentVariant3(spot.tileind, spot.sectorind, spot.zoneind);
				auto &spottileind = spotcontentind.resolve(contentType);

				addNewTile(contentType, map, tile, spottileind, tileUseCounts,
					AddTileFlags::forceAdd);
			}
		}
	}
}

void UwmfTool::forceAddTile()
{
	Map &map = getMap(priv.mapIndex);

	if (curTileInMap(map))
	{
		auto spot = curMapSpot(map);
		handleTileForceAdd(SpotContentTypes::Tile(), map, spot,
			priv.tilePos, priv.plane,
			priv.tileUseCounts[priv.mapIndex], priv.yank.mode);
		handleTileForceAdd(SpotContentTypes::Sector(), map, spot,
			priv.tilePos, priv.plane,
			priv.sectorUseCounts[priv.mapIndex], priv.yank.mode);
		handleTileForceAdd(SpotContentTypes::Zone(), map, spot,
			priv.tilePos, priv.plane,
			priv.zoneUseCounts[priv.mapIndex], priv.yank.mode);
	}
}

void UwmfTool::removeTile()
{
	Map &map = getMap(priv.mapIndex);

	if (!curTileInMap(map))
		return;
	auto &spot = curMapSpot(map);

	switch (priv.yank.mode)
	{
	case YankMode::Tile:
		removeTileInd(SpotContentTypes::Tile(), map, spot,
			priv.tileUseCounts[priv.mapIndex]);
		break;
	case YankMode::Sector:
		removeTileInd(SpotContentTypes::Sector(), map, spot,
			priv.sectorUseCounts[priv.mapIndex]);
		break;
	case YankMode::Zone:
		removeTileInd(SpotContentTypes::Zone(), map, spot,
			priv.zoneUseCounts[priv.mapIndex]);
		break;
	case YankMode::Preview:
	case YankMode::Picker:
		removeTileInd(SpotContentTypes::Tile(), map, spot,
			priv.tileUseCounts[priv.mapIndex]);
		removeTileInd(SpotContentTypes::Sector(), map, spot,
			priv.sectorUseCounts[priv.mapIndex]);
		removeTileInd(SpotContentTypes::Zone(), map, spot,
			priv.zoneUseCounts[priv.mapIndex]);
		spot.tag = 0;
		break;
	case YankMode::TileBox:
		clearTileBox();
		break;
	case YankMode::Thing:
		{
			const double actorgridtiles = (double)priv.actorGridTiles;
			const auto tileMoveAdj = ((vec_double(vec_floorint(priv.tileMove * actorgridtiles)) + 0.5) / actorgridtiles);
			const auto pos = (vec_double(priv.tilePos) + tileMoveAdj) - ((1.0 / actorgridtiles) * 0.5);
			const auto box = vec_pair(pos, pos + (1.0 / actorgridtiles));

			std::vector<UwmfDoc::Thing> thingsLeft;
			std::copy_if(map.things.begin(), map.things.end(),
				std::back_inserter(thingsLeft),
				[&](const UwmfDoc::Thing &t) -> bool {
					return !(box_test(box, lwlib::vec2f(t.x, t.y)) &&
						t.z >= priv.plane && t.z < priv.plane + 1);
				});
			map.things = thingsLeft;
		}
		break;
	case YankMode::Trigger:
		{
			const int numactortiles = priv.actorGridTiles;
			const unsigned maxtriggers = (unsigned)(numactortiles*numactortiles);
			const double actorgridtiles = (double)priv.actorGridTiles;
			const auto tileMoveAdj = ((vec_double(vec_floorint(priv.tileMove * actorgridtiles)) + 0.5) / actorgridtiles);
			const int triggerInd = vec_dot(vec_floorint(tileMoveAdj / (1.0 / actorgridtiles)), lwlib::vec2i(1, priv.actorGridTiles));

			std::vector<UwmfDoc::Trigger *> ptriggers;
			std::for_each(map.triggers.begin(), map.triggers.end(),
				[&](UwmfDoc::Trigger &t) {
					if (t.x == priv.tilePos.v[0] && t.y == priv.tilePos.v[1] &&
						t.z == priv.plane)
					{
						ptriggers.push_back(&t);
					}
				});
			if ((unsigned)triggerInd < ptriggers.size() &&
				ptriggers.size() <= maxtriggers)
			{
				map.triggers.erase(map.triggers.begin() +
					(ptriggers[triggerInd] - &map.triggers[0]));

				if ((unsigned)triggerInd < maxtriggers - 1)
				{
					const int xa = (ptriggers.size() - 1) % numactortiles;
					const int ya = (ptriggers.size() - 1) / numactortiles;

					const double w = (1.0 / actorgridtiles);
					priv.tileMove = (lwlib::vec2f(xa, ya) + 0.5) * w;
				}
			}
		}
		break;
	default:
		break;
	}
}

void UwmfTool::modifyCurThings(std::function<void(UwmfDoc::Thing &)> fn)
{
	Map &map = getMap(priv.mapIndex);

	const double actorgridtiles = (double)priv.actorGridTiles;
	const auto tileMoveAdj = ((vec_double(vec_floorint(priv.tileMove * actorgridtiles)) + 0.5) / actorgridtiles);
	const auto pos = (vec_double(priv.tilePos) + tileMoveAdj) - ((1.0 / actorgridtiles) * 0.5);
	const auto box = vec_pair(pos, pos + (1.0 / actorgridtiles));

	std::for_each(map.things.begin(), map.things.end(),
		[&](UwmfDoc::Thing &t) {
			if (box_test(box, lwlib::vec2f(t.x, t.y)) &&
				t.z >= priv.plane && t.z < priv.plane + 1)
			{
				fn(t);
			}
		});
}

void UwmfTool::nextDir()
{
	auto fn = [](UwmfDoc::Thing &t) {
		t.angle = (t.angle + 45) % 360;
	};
	modifyCurThings(fn);
}

void UwmfTool::nextSkill()
{
	auto fn = [](UwmfDoc::Thing &t) {
		bool *flags[4] = { &t.skill1, &t.skill2, &t.skill3, &t.skill4 };

		int i;
		for (i = 0; i < 4; ++i)
		{
			if (*flags[i])
				break;
		}

		if (i != 4)
		{
			*flags[i] = false;
			if (i == 0)
				*flags[1] = false;
			if (i == 3)
				i = 4;
		}
		if (i == 4)
		{
			for (i = 0; i < 4; ++i)
				*flags[i] = true;
		}
	};
	modifyCurThings(fn);
}

void UwmfTool::tileManip()
{
	Map &map = getMap(priv.mapIndex);

	if (!tileInMap(map, priv.tilePos.v[0], priv.tilePos.v[1], priv.plane))
	{
		return;
	}

	if (priv.commandSet.yankTile->pending())
	{
		yankTile();
	}
	if (priv.commandSet.pasteTile->pending())
	{
		pasteTile();
	}
	if (priv.commandSet.pushWall->pending())
	{
	}
	if (priv.commandSet.ambush->pending())
	{
		modifyCurThings([](UwmfDoc::Thing &t) { t.ambush = !t.ambush; });
	}
	if (priv.commandSet.forceAddTile->pending())
	{
		forceAddTile();
	}
	if (priv.commandSet.fillZone->pending())
	{
		std::map<YankMode::e, std::function<void(void)>> m = {
			{ YankMode::Zone, [&]() { fillZone(); } },
			{ YankMode::Tile, [&]() { fillZoneWalls(); } },
			{ YankMode::Sector, [&]() { fillZoneSectors(); } },
		};
		auto it = m.find(priv.yank.mode);
		if (it != m.end())
			it->second();
	}
	if (priv.commandSet.flipXyTileBox->pending())
	{
		flipXyTileBox();
	}
}

namespace UwmfToolLib
{
	template <typename SpotContentType>
	bool ShowPreview(SpotContentType contentType, YankMode::e yankMode);
}

void UwmfTool::drawTileInfo()
{
	lwlib_String_t tmpStr;
	Point2i pos;

	if (priv.edit->isActive())
	{
		return;
	}

	Map &map = getMap(priv.mapIndex);
	if (!curTileInMap(map))
		return;

	MapSpot &spot = curMapSpot(map);

	pos = vec2i_zero();


	lwlib_Snprintf(tmpStr, "(%d,%d)\n", priv.tilePos.v[0], priv.tilePos.v[1]);
	pos = priv.font->printPosFit(pos, tmpStr);

	if (ShowPreview(SpotContentTypes::Tile(), priv.yank.mode) &&
		(unsigned)spot.tileind < map.tiles.size())
	{
		UwmfDoc::Tile tile = map.tiles[spot.tileind];
		auto side = getCurTileSideToDraw(map);
		auto name = AccessTexture(tile, side);

		lwlib_Snprintf(tmpStr, "texture: %s\n", name.c_str());
		pos = priv.font->printPosFit(pos, tmpStr);
	}

	if (ShowPreview(SpotContentTypes::Sector(), priv.yank.mode) &&
		(unsigned)spot.sectorind < map.sectors.size())
	{
		UwmfDoc::Sector sector = map.sectors[spot.sectorind];
		auto side = SectorSides::Resolver(priv.ceilingMode, !priv.ceilingMode);
		auto name = AccessTexture(sector, side);

		lwlib_Snprintf(tmpStr, "%s: %s\n", priv.ceilingMode ? "ceiling" : "floor",
			name.c_str());
		pos = priv.font->printPosFit(pos, tmpStr);

		if(spot.tag > 0)
		{
			lwlib_Snprintf(tmpStr, "tag: %d\n", spot.tag);
			pos = priv.font->printPosFit(pos, tmpStr);
		}
	}

	{
		const double actorgridtiles = (usesActorGrid(priv.yank.mode) ?
			(double)priv.actorGridTiles : 1.0);
		const auto tileMoveAdj = ((vec_double(vec_floorint(priv.tileMove * actorgridtiles)) + 0.5) / actorgridtiles);
		const auto cellpos = (vec_double(priv.tilePos) + tileMoveAdj) - ((1.0 / actorgridtiles) * 0.5);
		const auto box = vec_pair(cellpos, cellpos + (1.0 / actorgridtiles));

		std::vector<UwmfDoc::Thing> things;
		std::copy_if(map.things.begin(), map.things.end(),
			std::back_inserter(things),
			[&](const UwmfDoc::Thing &t) -> bool {
				return box_test(box, lwlib::vec2f(t.x, t.y)) &&
					t.z >= priv.plane && t.z < priv.plane + 1;
			});

		int cnt = 0;
		for (const auto &t : things)
		{
			lwlib_Snprintf(tmpStr, "actor: %s\n", t.type.c_str());
			pos = priv.font->printPosFit(pos, tmpStr);
			if (cnt++ >= 3)
				break;
		}
	}

	{
		const double actorgridtiles = (usesActorGrid(priv.yank.mode) ?
			(double)priv.actorGridTiles : 1.0);
		const auto tileMoveAdj = ((vec_double(vec_floorint(priv.tileMove * actorgridtiles)) + 0.5) / actorgridtiles);
		const int triggerInd = vec_dot(vec_floorint(tileMoveAdj / (1.0 / actorgridtiles)), lwlib::vec2i(1, priv.actorGridTiles));
		std::vector<UwmfDoc::Trigger> triggers;
		std::for_each(map.triggers.begin(), map.triggers.end(),
			[&](const UwmfDoc::Trigger &t) {
				if (t.x == priv.tilePos.v[0] && t.y == priv.tilePos.v[1] &&
					t.z == priv.plane)
				{
					triggers.push_back(t);
				}
			});
		if ((unsigned)triggerInd < triggers.size())
		{
			const auto &t = triggers[triggerInd];
			lwlib_Snprintf(tmpStr, "trigger: %s\n", t.action.c_str());
			pos = priv.font->printPosFit(pos, tmpStr);
		}
	}

	auto yank = &priv.yank;
	if (yank->mode == YankMode::TileBox)
	{
		auto span = box_span(yank->tileBox);
		const auto &p1 = yank->tileBoxForming ? yank->tileBox.p[0] : priv.tilePos;
		const auto &p2 = yank->tileBoxForming ? yank->tileBox.p[1] : (priv.tilePos + span);
		lwlib_Snprintf(tmpStr, "box %dx%d: (%d,%d) -> (%d,%d)\n",
				(span.v[0]+1), (span.v[1]+1), p1.v[0], p1.v[1], p2.v[0], p2.v[1]);
		pos = priv.font->printPosFit(pos, tmpStr);
	}
}

void UwmfTool::drawTileCursor()
{
	int i;
	Point2f pos;
	Point2f size;

	const int grid = priv.grid;

	for (i = 0; i < 2; i++)
	{
		lwlib_C(pos, i) = (lwlib_C(priv.tilePos, i) +
			lwlib_C(priv.tileMove, i) - 
			(priv.tileCursorSize / 2)) * grid;
		lwlib_C(size, i) = priv.tileCursorSize * grid;
	}

	auto posi = vec_floorint(pos);
	priv.gl->drawBox(posi.v[0],
		posi.v[1], (int)lwlib_X(size), (int)lwlib_Y(size), 
		setBlend(colYellow, 0), BOX_USE_LINES);
}

void UwmfTool::drawTileBox()
{
	int x, y, w, h;
	Box2i box;
	Point2i pos;
	Vector2i span;
	Yank *yank;

	yank = &priv.yank;
	const int grid = priv.grid;

	if (yank->mode != YankMode::TileBox)
	{
		return;
	}

	box = box_normalize(yank->tileBox);
	pos = lwlib_box_lower(box);
	span = box_span(box);

	if (yank->tileBoxForming)
	{
		x = lwlib_X(pos);
		y = lwlib_Y(pos);
	}
	else
	{
		x = lwlib_X(priv.tilePos);
		y = lwlib_Y(priv.tilePos);
	}
	w = lwlib_X(span) + 1;
	h = lwlib_Y(span) + 1;

#ifdef SDL_TRUE_COLOR
	priv.gl->drawBox(x * grid, 
		y * grid, w * grid, h * grid, setBlend(colWhite, 
		yank->tileBoxForming ? 128 : 192), false);
#endif
	priv.gl->drawBox(x * grid, 
		y * grid, w * grid, h * grid, setBlend(colWhite, 0),
		true);
}

namespace UwmfToolLib
{
	typedef std::vector<lwlib::PointPair2i> ZoneBoundaryRects;

	/*
		Zone boundary point numbering

		   12#---#8-------9#---#13
		     | 0 |    1    | 2 |
		    4#---#0-------1#---#5
		     |   |         |   |
		     |   |         |   |
		     | 3 |    4    | 5 |
		     |   |         |   |
		     |   |         |   |
		    6#---#2-------3#---#7
		     | 6 |    7    | 8 |
		   14#---#10-----11#---#15

	*/
	ZoneBoundaryRects zoneBoundaryRects(lwlib::Point2i tilePos, int grid, int gap)
	{
		const auto origin = tilePos * grid;
		const std::vector<lwlib::Point2i> pts = {
			// [0-3] corners with gap in x/y
			origin + lwlib::vec2i(gap, gap),
			origin + lwlib::vec2i(grid - gap, gap),
			origin + lwlib::vec2i(gap, grid - gap),
			origin + lwlib::vec2i(grid - gap, grid - gap),
			// [4-7] corners with gap in y only
			origin + lwlib::vec2i(0, gap),
			origin + lwlib::vec2i(grid, gap),
			origin + lwlib::vec2i(0, grid - gap),
			origin + lwlib::vec2i(grid, grid - gap),
			// [8-11] corners with gap in x only
			origin + lwlib::vec2i(gap, 0),
			origin + lwlib::vec2i(grid - gap, 0),
			origin + lwlib::vec2i(gap, grid),
			origin + lwlib::vec2i(grid - gap, grid),
			// [12-15] corners with no gap
			origin + lwlib::vec2i(0, 0),
			origin + lwlib::vec2i(grid, 0),
			origin + lwlib::vec2i(0, grid),
			origin + lwlib::vec2i(grid, grid),
		};
		const ZoneBoundaryRects rects = {
			vec_pair(pts[12], pts[0]),
			vec_pair(pts[8], pts[1]),
			vec_pair(pts[9], pts[5]),
			vec_pair(pts[4], pts[2]),
			vec_pair(pts[0], pts[3]),
			vec_pair(pts[1], pts[7]),
			vec_pair(pts[6], pts[10]),
			vec_pair(pts[2], pts[11]),
			vec_pair(pts[3], pts[15]),
		};
		return rects;
	}

	template <typename TileSide>
	void drawZoneBoundaryLines(TileSide tileSide, Map &map, lwlib::Point3i tilePos, lwlib::Gl *gl, const ZoneBoundaryRects &rects, lwlib::Point4b color);

	template <>
	void drawZoneBoundaryLines<TileSides::East>(TileSides::East tileSide, Map &map, lwlib::Point3i tilePos, lwlib::Gl *gl, const ZoneBoundaryRects &rects, lwlib::Point4b color)
	{
		auto spot = getMapSpot(map, tilePos);

		auto east = AdjacentPos(TileSides::East(), tilePos);
		auto northEast = AdjacentPos(TileSides::North(), east);
		auto north = AdjacentPos(TileSides::North(), tilePos);

		auto isOut = [&](const lwlib::Point3i &targetPos) -> bool
		{
			const auto &targetSpot = tileInMap(map, targetPos) ? getMapSpot(map, targetPos) : spot;
			return !tileInMap(map, targetPos) || targetSpot.zoneind != spot.zoneind;
		};

		if (isOut(east))
			gl->drawBox(rects[5], color, false);
		if (isOut(northEast) || isOut(north) || isOut(east))
			gl->drawBox(rects[2], color, false);
	}

	template <>
	void drawZoneBoundaryLines<TileSides::North>(TileSides::North tileSide, Map &map, lwlib::Point3i tilePos, lwlib::Gl *gl, const ZoneBoundaryRects &rects, lwlib::Point4b color)
	{
		auto spot = getMapSpot(map, tilePos);

		auto north = AdjacentPos(TileSides::North(), tilePos);
		auto northWest = AdjacentPos(TileSides::West(), north);
		auto west = AdjacentPos(TileSides::West(), tilePos);

		auto isOut = [&](const lwlib::Point3i &targetPos) -> bool
		{
			const auto &targetSpot = tileInMap(map, targetPos) ? getMapSpot(map, targetPos) : spot;
			return !tileInMap(map, targetPos) || targetSpot.zoneind != spot.zoneind;
		};

		if (isOut(north))
			gl->drawBox(rects[1], color, false);
		if (isOut(northWest) || isOut(west) || isOut(north))
			gl->drawBox(rects[0], color, false);
	}

	template <>
	void drawZoneBoundaryLines<TileSides::South>(TileSides::South tileSide, Map &map, lwlib::Point3i tilePos, lwlib::Gl *gl, const ZoneBoundaryRects &rects, lwlib::Point4b color)
	{
		auto spot = getMapSpot(map, tilePos);

		auto south = AdjacentPos(TileSides::South(), tilePos);
		auto southEast = AdjacentPos(TileSides::East(), south);
		auto east = AdjacentPos(TileSides::East(), tilePos);

		auto isOut = [&](const lwlib::Point3i &targetPos) -> bool
		{
			const auto &targetSpot = tileInMap(map, targetPos) ? getMapSpot(map, targetPos) : spot;
			return !tileInMap(map, targetPos) || targetSpot.zoneind != spot.zoneind;
		};

		if (isOut(south))
			gl->drawBox(rects[7], color, false);
		if (isOut(southEast) || isOut(east) || isOut(south))
			gl->drawBox(rects[8], color, false);
	}

	template <>
	void drawZoneBoundaryLines<TileSides::West>(TileSides::West tileSide, Map &map, lwlib::Point3i tilePos, lwlib::Gl *gl, const ZoneBoundaryRects &rects, lwlib::Point4b color)
	{
		auto spot = getMapSpot(map, tilePos);

		auto west = AdjacentPos(TileSides::West(), tilePos);
		auto southWest = AdjacentPos(TileSides::South(), west);
		auto south = AdjacentPos(TileSides::South(), tilePos);

		auto isOut = [&](const lwlib::Point3i &targetPos) -> bool
		{
			const auto &targetSpot = tileInMap(map, targetPos) ? getMapSpot(map, targetPos) : spot;
			return !tileInMap(map, targetPos) || targetSpot.zoneind != spot.zoneind;
		};

		if (isOut(west))
			gl->drawBox(rects[3], color, false);
		if (isOut(southWest) || isOut(south) || isOut(west))
			gl->drawBox(rects[6], color, false);
	}

	template <typename SpotContentType>
	YankMode::e YankModeFor(SpotContentType contentType);

	template <>
	YankMode::e YankModeFor<SpotContentTypes::Tile>(SpotContentTypes::Tile contentType)
	{
		return YankMode::Tile;
	}

	template <>
	YankMode::e YankModeFor<SpotContentTypes::Sector>(SpotContentTypes::Sector contentType)
	{
		return YankMode::Sector;
	}

	template <>
	YankMode::e YankModeFor<SpotContentTypes::Zone>(SpotContentTypes::Zone contentType)
	{
		return YankMode::Zone;
	}

	template <typename SpotContentType>
	bool ShowPreview(SpotContentType contentType, YankMode::e yankMode)
	{
		return (yankMode == YankMode::Preview || yankMode == YankMode::TileBox ||
			yankMode == YankMode::Picker || yankMode == YankMode::Thing) ||
			yankMode == YankModeFor(contentType);
	}

	bool ShowPreview(SpotContentTypes::Sector contentType, YankMode::e yankMode)
	{
		if (yankMode == YankMode::Zone)
		{
			return false;
		}
		if (yankMode == YankMode::Preview || yankMode == YankMode::TileBox ||
			yankMode == YankMode::Picker || yankMode == YankMode::Thing)
		{
			return true;
		}
		if (yankMode == YankModeFor(contentType))
		{
			return true;
		}
		if (yankMode == YankMode::Tile)
		{
			return true;
		}
		return false;
	}

	template <typename SpotContentType>
	bool ShowWireframe(SpotContentType contentType, YankMode::e yankMode)
	{
		return !ShowPreview(contentType, yankMode);
	}

	template <typename SpotContentType>
	bool ShowHighlighted(SpotContentType contentType, YankMode::e yankMode)
	{
		return yankMode == YankModeFor(contentType);
	}
}

void UwmfTool::drawTiles()
{
	int x, y;
	Img_t img;
	Gl *gl;
	Point2i pos;
	Vector2i span;
	Yank *yank;
	Point2i pan, p1, p2, glDims;

	Map &map = priv.drawCache;
	yank = &priv.yank;

	map = getMap(priv.mapIndex);

	if (yank->mode == YankMode::TileBox && 
		!yank->tileBoxForming)
	{
		pos = priv.tilePos;
		span = box_span(yank->tileBox);

		copyPlanes(map, lwlib_X(pos), lwlib_Y(pos), 
			yank->map, 0, 0, lwlib_X(span) + 1, lwlib_Y(span) + 1);

		// paste things into cache
		for (auto thing : yank->things)
		{
			auto thingPos = vec_double(pos) + lwlib::vec2f(thing.x, thing.y);
			vec2_get(thingPos, thing.x, thing.y);
			thing.z += (double)priv.plane;
			map.things.push_back(thing);
		}

		// paste triggers into cache
		for (auto trigger : yank->triggers)
		{
			auto triggerPos = pos + lwlib::vec2i(trigger.x, trigger.y);
			vec2_get(triggerPos, trigger.x, trigger.y);
			trigger.z += priv.plane;
			map.triggers.push_back(trigger);
		}
	}

	gl = priv.gl;

	const int grid = priv.grid;

	p1 = vec2i(0, 0);
	p2 = vec2i(map.globProp.width, map.globProp.height);
	if (grid != 0)
	{
		pan = vec2f_int(vec2f(lwlib_ExpandVector2(
			priv.pan)));
		pan = vec_divide(pan, grid);
		pan = vec_neg(pan);

		glDims = mainWindowDims();

		p1 = pan;
		p2 = vec_add(p1, vec_divide(glDims, grid));
		p2 = vec_add(p2, vec2i(2, 2));

		p1 = vec_clip_minmax(p1, vec2i(0, 0), 
			vec2i(map.globProp.width, map.globProp.height));
		p2 = vec_clip_minmax(p2, vec2i(0, 0),
			vec2i(map.globProp.width, map.globProp.height));
	}

	auto drawHlBox = [&]() {
		auto boxwhite = setBlend(colWhite, 64);
		gl->drawBox(x * grid, y * grid, grid, grid, boxwhite, true);
	};

	auto drawSaturate = [&]() {
		auto white = setBlend(colWhite, 0) / (unsigned char)5;
		white.v[3] = 255; // no transparency blending (using saturate)
		gl->enableSaturate();
		gl->drawBox(x * grid, y * grid, grid, grid, white, false);
		gl->disableSaturate();

		drawHlBox();
	};

	//
	// sectors
	//

	for (y = lwlib_Y(p1); y < lwlib_Y(p2); y++)
	{
		for (x = lwlib_X(p1); x < lwlib_X(p2); x++)
		{
			if (!tileInMap(map, x, y, priv.plane))
				continue;

			MapSpot spot = getMapSpot(map, x, y, priv.plane);

			if ((unsigned)spot.sectorind < map.sectors.size())
			{
				lwlib_Zero(img);
				UwmfDoc::Sector sector = map.sectors[spot.sectorind];

				auto side = SectorSides::Resolver(priv.ceilingMode, !priv.ceilingMode);
				img = getTexture(AccessTexture(sector, side));

				if (!img)
					img = getTexture("NOSECTOR");

				if (ShowPreview(SpotContentTypes::Sector(), priv.yank.mode))
				{
					if (!ShowHighlighted(SpotContentTypes::Sector(), priv.yank.mode))
						gl->setCurColor(vec4b(96, 96, 96, 255));
					img->drawScaled(gl, x * grid, y * grid, grid, 
						grid, false);
					if (ShowHighlighted(SpotContentTypes::Sector(), priv.yank.mode) ||
							spot.tag > 0)
					{
						drawHlBox();
					}
					else
						gl->resetCurColor();
				}
			}
		}
	}

	//
	// zones
	//

	auto zoneShade = setBlend(colWhite, 0);
	if (ShowWireframe(SpotContentTypes::Zone(), priv.yank.mode))
	{
		//zoneShade = zoneShade / (unsigned char)2;
		//zoneShade.v[3] /= 2;
		zoneShade = vec4b(0,0,0,0);
	}
	else if (ShowPreview(SpotContentTypes::Zone(), priv.yank.mode))
	{
		//zoneShade.v[3] = zoneShade.v[3] * 3 / 4;
		zoneShade = vec4b(0,0,0,0);
		if (ShowHighlighted(SpotContentTypes::Zone(), priv.yank.mode))
			zoneShade = colWhite;
	}
	else
		zoneShade = vec4b(0,0,0,0);

	if (zoneShade.v[3] != 0)
	{
		for (y = lwlib_Y(p1); y < lwlib_Y(p2); y++)
		{
			for (x = lwlib_X(p1); x < lwlib_X(p2); x++)
			{
				if (!tileInMap(map, x, y, priv.plane))
					continue;

				MapSpot spot = getMapSpot(map, x, y, priv.plane);

				if ((unsigned)spot.zoneind < map.zones.size())
				{
					const auto tilePos = lwlib::vec3i(x, y, priv.plane);
					const int gap = (grid / 4);
					const ZoneBoundaryRects rects = zoneBoundaryRects(vec2(tilePos), grid, gap);

					const unsigned area = spot.zoneind;
					const uint32_t col = ((NUMAREAS - area) * 0xFFFFFF / NUMAREAS) % 0x1000000;
					const auto areacol = lwlib::vec4b(col & 0xff, (col & 0xff00) >> 8, (col & 0xff0000) >> 16, 255);

					const auto zoneLineColor = vec_uc((vec_int(areacol) * vec_int(zoneShade)) / 255);
					
					drawZoneBoundaryLines(TileSides::East(), map, tilePos, gl, rects, zoneLineColor);
					drawZoneBoundaryLines(TileSides::North(), map, tilePos, gl, rects, zoneLineColor);
					drawZoneBoundaryLines(TileSides::South(), map, tilePos, gl, rects, zoneLineColor);
					drawZoneBoundaryLines(TileSides::West(), map, tilePos, gl, rects, zoneLineColor);

					if (ShowHighlighted(SpotContentTypes::Zone(), priv.yank.mode))
						drawHlBox();
				}
			}
		}
	}

	//
	// tiles
	//

	for (y = lwlib_Y(p1); y < lwlib_Y(p2); y++)
	{
		for (x = lwlib_X(p1); x < lwlib_X(p2); x++)
		{
			if (!tileInMap(map, x, y, priv.plane))
				continue;

			MapSpot spot = getMapSpot(map, x, y, priv.plane);

			if ((unsigned)spot.tileind < map.tiles.size())
			{
				if (ShowWireframe(SpotContentTypes::Tile(), priv.yank.mode))
				{
					auto blendCol = vec_uc(vec_int(colWhite) * 5 / 8);
					blendCol.v[3] = 128;
					gl->setCurColor(blendCol);
					img = getTileTexture(map, x, y, priv.plane);
					img->drawScaled(gl, x * grid, y * grid, grid, grid, true);
					gl->resetCurColor();
				}
				else if (ShowPreview(SpotContentTypes::Tile(), priv.yank.mode))
				{
					img = getTileTexture(map, x, y, priv.plane);
					img->drawScaled(gl, x * grid, y * grid, grid, grid, false);
					if (ShowHighlighted(SpotContentTypes::Tile(), priv.yank.mode))
						drawSaturate();
				}
			}
		}
	}

	//
	// things
	//

	std::multimap<double, UwmfDoc::Thing> yOrderedThingMap;
	std::for_each(map.things.begin(), map.things.end(),
		[&](const UwmfDoc::Thing &t) {
			const int x = (int)((t.x * grid - (grid/2))+0.5);
			const int y = (int)((t.y * grid - (grid/2))+0.5);
			if (x + grid >= lwlib_X(p1) * grid && x < (lwlib_X(p2) + 1) * grid &&
				y + grid >= lwlib_Y(p1) * grid && y < (lwlib_Y(p2) + 1) * grid)
			{
				yOrderedThingMap.insert(std::make_pair(t.y, t));
			}
		});
	for (const auto &ything : yOrderedThingMap)
	{
		const auto &thing = ything.second;
		if (priv.uwefActorMap.find(thing.type) != priv.uwefActorMap.end())
		{
			const auto &actor = priv.uwefActorMap[thing.type];
			const std::string texname = (thing.patrol ?
				actor.patrolSprite : actor.standSprite);

			img = getTexture(texname);
			if (!img)
				img = getTexture("NOACT");
		}
		else
		{
			img = getTexture(thing.type);
			if (!img)
				img = getTexture("NOTHING");
		}

		const int x = (int)((thing.x * grid - (grid/2))+0.5);
		const int y = (int)((thing.y * grid - (grid/2))+0.5);
		img->drawScaled(gl, x, y, grid, grid, true);

		if(thing.ambush)
		{
			gl->drawBox(x, y, grid, grid, setBlend(colOrange, 192), false);
		}

		// draw arrow on actor to indicate angle and skill
		auto uwefActorIt = priv.uwefActorMap.find(thing.type);
		if (uwefActorIt != priv.uwefActorMap.end() && uwefActorIt->second.rotations > 1)
		{
			auto getThingSkill = [](const UwmfDoc::Thing &t) -> int
			{
				if (t.skill1)
					return 0;
				if (t.skill2)
					return 1;
				if (t.skill3)
					return 2;
				if (t.skill4)
					return 3;
				return 0;
			};

			Point4b col = vec4b(0, 0xff, 0, 0xc0);
			const int skill = getThingSkill(thing);
			if (skill > 0 && skill < 4)
			{
				Point4b skillCols[4] =
				{
					vec4b(0, 0xff, 0, 0xc0), // baby
					vec4b(0, 0xff, 0, 0xc0), // easy
					vec4b(0xff, 0xa5, 0, 0xc0), // normal
					vec4b(0xff, 0, 0, 0xc0), // hard
				};
				col = skillCols[skill];
			}

			gl->drawBoxArrow(x + (grid / 2), 
				y + (grid / 2),
				grid / 4, grid / 8, grid / 4, 
				col, thing.angle / 90.0);
		}
	}

	//
	// triggers
	//

	for (y = lwlib_Y(p1); y < lwlib_Y(p2); y++)
	{
		for (x = lwlib_X(p1); x < lwlib_X(p2); x++)
		{
			if (!tileInMap(map, x, y, priv.plane))
				continue;

			const int numactortiles = (usesActorGrid(priv.yank.mode) ?
				priv.actorGridTiles : 1);
			const unsigned maxtriggers = (unsigned)(numactortiles*numactortiles);
			const int actorgrid = grid / numactortiles; 
			std::vector<UwmfDoc::Trigger> triggers;
			std::for_each(map.triggers.begin(), map.triggers.end(),
				[&](const UwmfDoc::Trigger &t) {
					if (t.x == x && t.y == y && t.z == priv.plane &&
						triggers.size() < maxtriggers)
					{
						triggers.push_back(t);
					}
				});
			for (auto it = triggers.begin(); it != triggers.end(); ++it)
			{
				const int triggerInd = it - triggers.begin();
				//const auto &trigger = *it;

				const int xa = triggerInd % numactortiles;
				const int ya = triggerInd / numactortiles;

				priv.gl->drawBox(x * grid + xa * actorgrid, 
					y * grid + ya * actorgrid, actorgrid, actorgrid,
					setBlend(colPurple, 128), false);
				if (priv.yank.mode == YankMode::Trigger)
				{
					priv.gl->drawBox(x * grid + xa * actorgrid, 
						y * grid + ya * actorgrid, actorgrid, actorgrid,
						setBlend(colPurple, 64), true);
				}
			}
		}
	}

	if (priv.showGrid)
	{
		for (x = lwlib_X(p1); x < lwlib_X(p2) + 1; x++)
		{
			priv.gl->drawLine(x * grid, lwlib_Y(p1) * grid, 
				x * grid, lwlib_Y(p2) * grid, 
				setBlend(colWhite, 128));
		}
		for (y = lwlib_Y(p1); y < lwlib_Y(p2) + 1; y++)
		{
			priv.gl->drawLine(lwlib_X(p1) * grid, y * grid, 
				lwlib_X(p2) * grid, y * grid, 
				setBlend(colWhite, 128));
		}
	}
}

void UwmfTool::drawSidePane()
{
	if (!priv.sidePane.active)
		return;

	auto bounds = sidePaneBounds();

	auto w = box_span(bounds).v[0];
	auto iconw = 80 * w / 100;
	auto iconbounds = bounds;
	auto gap = (w - iconw) / 2;
	iconbounds.p[0].v[0] += gap;
	iconbounds.p[1].v[0] -= gap;
	iconbounds.p[0].v[1] = gap;
	iconbounds.p[1].v[1] = gap + iconw;

	auto drawIcon = [&](Img *img) {
		int x, y;
		int w, h;
		vec2_get(iconbounds.p[0], x, y);
		vec2_get(box_span(iconbounds), w, h);
		img->drawScaled(priv.gl, x, y, w, h, true);
	};

	auto nextRow = [&]() {
		iconbounds.p[0].v[1] += iconw + gap;
		iconbounds.p[1].v[1] += iconw + gap;
	};

	auto side = TileSides::Resolver(priv.tileMode);
	auto img = getTexture(AccessTexture(priv.uwefDoc->tileMode, side));
	if (img)
		drawIcon(img);
	
	nextRow();

	{
		const std::map<YankMode::e, std::string> m =
		{
			{ YankMode::Tile,        priv.uwefDoc->yankMode.textureTile },
			{ YankMode::Sector,      priv.uwefDoc->yankMode.textureSector },
			{ YankMode::Zone,        priv.uwefDoc->yankMode.textureZone },
			{ YankMode::Preview,     priv.uwefDoc->yankMode.texturePreview },
			{ YankMode::Picker,      priv.uwefDoc->yankMode.texturePicker },
			{ YankMode::TileBox,     priv.uwefDoc->yankMode.textureTileBox },
			{ YankMode::Thing,       priv.uwefDoc->yankMode.textureThing },
			{ YankMode::Trigger,     priv.uwefDoc->yankMode.textureTrigger },
		};
		auto it = m.find(priv.yank.mode);
		if (it != m.end() && (img = getTexture(it->second)))
			drawIcon(img);
	}

	nextRow();

	{
		const std::map<bool, std::string> m =
		{
			{ false,        priv.uwefDoc->floorCeilingToggle.textureFloor },
			{ true,         priv.uwefDoc->floorCeilingToggle.textureCeiling },
		};
		auto it = m.find(priv.ceilingMode);
		if (it != m.end() && (img = getTexture(it->second)))
			drawIcon(img);
	}
}

void UwmfTool::commandSet_AddToEdit(Edit *edit)
{
	lwlib_Edit_AddGroup(edit, "yankTile",
		priv.commandSet.yankTile->addToEdit(edit));
	lwlib_Edit_AddGroup(edit, "pasteTile",
		priv.commandSet.pasteTile->addToEdit(edit));
	lwlib_Edit_AddGroup(edit, "forceAddTile",
		priv.commandSet.forceAddTile->addToEdit(edit));
	lwlib_Edit_AddGroup(edit, "flipXyTileBox",
		priv.commandSet.flipXyTileBox->addToEdit(edit));
	lwlib_Edit_AddGroup(edit, "fillZone",
		priv.commandSet.fillZone->addToEdit(edit));
	lwlib_Edit_AddGroup(edit, "zoomIn",
		priv.commandSet.zoomIn->addToEdit(edit));
	lwlib_Edit_AddGroup(edit, "zoomOut",
		priv.commandSet.zoomOut->addToEdit(edit));
	lwlib_Edit_AddGroup(edit, "toggleCeilingMode",
		priv.commandSet.toggleCeilingMode->addToEdit(edit));
	lwlib_Edit_AddGroup(edit, "pushWall",
		priv.commandSet.pushWall->addToEdit(edit));
	lwlib_Edit_AddGroup(edit, "ambush",
		priv.commandSet.ambush->addToEdit(edit));
	lwlib_Edit_AddGroup(edit, "toggleGrid",
		priv.commandSet.toggleGrid->addToEdit(edit));
	lwlib_Edit_AddGroup(edit, "saveMaps",
		priv.commandSet.saveMaps->addToEdit(edit));
	lwlib_Edit_AddGroup(edit, "loadMaps",
		priv.commandSet.loadMaps->addToEdit(edit));
	lwlib_Edit_AddGroup(edit, "picker",
		priv.commandSet.picker->addToEdit(edit));
	lwlib_Edit_AddGroup(edit, "removeTile",
		priv.commandSet.removeTile->addToEdit(edit));
	lwlib_Edit_AddGroup(edit, "nextDir",
		priv.commandSet.nextDir->addToEdit(edit));
	lwlib_Edit_AddGroup(edit, "nextSkill",
		priv.commandSet.nextSkill->addToEdit(edit));
	lwlib_Edit_AddGroup(edit, "clearMap",
		priv.commandSet.clearMap->addToEdit(edit));
	lwlib_Edit_AddGroup(edit, "clearSolid",
		priv.commandSet.clearSolid->addToEdit(edit));
	lwlib_Edit_AddGroup(edit, "cutTile",
		priv.commandSet.cutTile->addToEdit(edit));
	lwlib_Edit_AddGroup(edit, "tileBox",
		priv.commandSet.tileBox->addToEdit(edit));
	lwlib_Edit_AddGroup(edit, "nextMap",
		priv.commandSet.nextMap->addToEdit(edit));
	lwlib_Edit_AddGroup(edit, "prevMap",
		priv.commandSet.prevMap->addToEdit(edit));
	lwlib_Edit_AddGroup(edit, "moveTileLeft",
		priv.commandSet.moveTileLeft->addToEdit(edit));
	lwlib_Edit_AddGroup(edit, "moveTileRight",
		priv.commandSet.moveTileRight->addToEdit(edit));
	lwlib_Edit_AddGroup(edit, "moveTileUp",
		priv.commandSet.moveTileUp->addToEdit(edit));
	lwlib_Edit_AddGroup(edit, "moveTileDown",
		priv.commandSet.moveTileDown->addToEdit(edit));
	lwlib_Edit_AddGroup(edit, "moveViewLeft",
		priv.commandSet.moveViewLeft->addToEdit(edit));
	lwlib_Edit_AddGroup(edit, "moveViewRight",
		priv.commandSet.moveViewRight->addToEdit(edit));
	lwlib_Edit_AddGroup(edit, "moveViewUp",
		priv.commandSet.moveViewUp->addToEdit(edit));
	lwlib_Edit_AddGroup(edit, "moveViewDown",
		priv.commandSet.moveViewDown->addToEdit(edit));
	lwlib_Edit_AddGroup(edit, "panView",
		priv.commandSet.panView->addToEdit(edit));
	lwlib_Edit_AddGroup(edit, "yankModeTile",
		priv.commandSet.yankModeTile->addToEdit(edit));
	lwlib_Edit_AddGroup(edit, "yankModeSector",
		priv.commandSet.yankModeSector->addToEdit(edit));
	lwlib_Edit_AddGroup(edit, "yankModeZone",
		priv.commandSet.yankModeZone->addToEdit(edit));
	lwlib_Edit_AddGroup(edit, "yankModePreview",
		priv.commandSet.yankModePreview->addToEdit(edit));
	lwlib_Edit_AddGroup(edit, "yankModeThing",
		priv.commandSet.yankModeThing->addToEdit(edit));
	lwlib_Edit_AddGroup(edit, "yankModeTrigger",
		priv.commandSet.yankModeTrigger->addToEdit(edit));
	lwlib_Edit_AddGroup(edit, "tileModeEast",
		priv.commandSet.tileModeEast->addToEdit(edit));
	lwlib_Edit_AddGroup(edit, "tileModeNorth",
		priv.commandSet.tileModeNorth->addToEdit(edit));
	lwlib_Edit_AddGroup(edit, "tileModeSouth",
		priv.commandSet.tileModeSouth->addToEdit(edit));
	lwlib_Edit_AddGroup(edit, "tileModeWest",
		priv.commandSet.tileModeWest->addToEdit(edit));
	lwlib_Edit_AddGroup(edit, "actorGridZoomIn",
		priv.commandSet.actorGridZoomIn->addToEdit(edit));
	lwlib_Edit_AddGroup(edit, "actorGridZoomOut",
		priv.commandSet.actorGridZoomOut->addToEdit(edit));
	lwlib_Edit_AddGroup(edit, "toggle3DView",
		priv.commandSet.toggle3DView->addToEdit(edit));
	lwlib_Edit_AddGroup(edit, "toggle3DViewCaptureInput",
		priv.commandSet.toggle3DViewCaptureInput->addToEdit(edit));
}

void UwmfTool::view3D_AddToEdit(Edit *edit)
{
	edit->addItem_bool("activeDisplay", &priv.view3D.activeDisplay);
	edit->addItem_bool("captureInput", &priv.view3D.captureInput);
	edit->addItem_double("scale", &priv.view3D.scale);
}

lwlib::Point2i UwmfTool::mainWindowDims(void)
{
	Point2i glDims;

	glDims = priv.gl->getDims();
	if (priv.sidePane.active)
	{
		const int perc = lwlib::clip(priv.sidePane.percentWidth, 10, 50);
		glDims.v[0] -= (glDims.v[0] * perc) / 100;
	}

	if (activeView3DWindow.activeDisplay)
		glDims.v[0] -= activeView3DWindow.renderSurf->w;

	return glDims;
}

lwlib::Box2i UwmfTool::sidePaneBounds(void)
{
	Point2i spDims = priv.gl->getDims();
	if (priv.sidePane.active)
	{
		const int perc = lwlib::clip(priv.sidePane.percentWidth, 10, 50);
		spDims.v[0] = (spDims.v[0] * perc) / 100;
	}
	else
		spDims.v[0] = 0;

	auto spOrigin = priv.gl->getDims() - vec2i(spDims.v[0], 0);
	return box2i(spOrigin, spOrigin + spDims);
}

UwmfToolData::UwmfToolData(
	UwefDoc::Document *uwefDoc_,
	ResourceLib::ResourceMgr *resourceMgr_
) :
	mapIndex(0),
	plane(0),
	loadMaps(false),
	saveMaps(false),
	gl(NULL),
	tilePos(lwlib::vec2i_zero()),
	tileMove(lwlib::vec2f_zero()),
	tileMoveSensitivity(0.0),
	pan(lwlib::vec3f_zero()),
	mouse(NULL),
	edit(NULL),
	font(NULL),
	picker(NULL),
	grid(0),
	actorGridTiles(1),
	tileCursorSize(0.0),
	ceilingMode(false),
	pickerPending(false),
	showGrid(false),
	uwefDoc(uwefDoc_),
	resourceMgr(resourceMgr_),
	tileMode(TileMode::east)
{
	lwlib_Zero(keys);

	for (const auto &actor : uwefDoc->actors)
		uwefActorMap[actor.name] = actor;
}

UwmfTool::UwmfTool(
	Gl *gl,
	Mouse_t mouse,
	lwlib_Keys_t keys,
	Edit *edit,
	Font *font,
	UwefPickerLib::Picker *picker,
	UwefDoc::Document *uwefDoc,
	ResourceLib::ResourceMgr *resourceMgr,
	lwlib::Command *quitCommand
	) :
	priv(uwefDoc, resourceMgr)
{
	priv.gl = gl;
	priv.mouse = mouse;
	priv.keys = keys;
	priv.edit = edit;
	priv.font = font;
	priv.picker = picker;

	priv.commandSet.quit = quitCommand;

	priv.commandSet.yankTile = new Command();
	vec_push(priv.commandSet.all, CommandPtr_t,
		priv.commandSet.yankTile);
	priv.commandSet.pasteTile = new Command();
	vec_push(priv.commandSet.all, CommandPtr_t,
		priv.commandSet.pasteTile);
	priv.commandSet.forceAddTile = new Command();
	vec_push(priv.commandSet.all, CommandPtr_t,
		priv.commandSet.forceAddTile);
	priv.commandSet.flipXyTileBox = new Command();
	vec_push(priv.commandSet.all, CommandPtr_t,
		priv.commandSet.flipXyTileBox);
	priv.commandSet.fillZone = new Command();
	vec_push(priv.commandSet.all, CommandPtr_t,
		priv.commandSet.fillZone);
	priv.commandSet.zoomIn = new Command();
	vec_push(priv.commandSet.all, CommandPtr_t,
		priv.commandSet.zoomIn);
	priv.commandSet.zoomOut = new Command();
	vec_push(priv.commandSet.all, CommandPtr_t,
		priv.commandSet.zoomOut);
	priv.commandSet.toggleCeilingMode = new Command();
	vec_push(priv.commandSet.all, CommandPtr_t,
		priv.commandSet.toggleCeilingMode);
	priv.commandSet.pushWall = new Command();
	vec_push(priv.commandSet.all, CommandPtr_t,
		priv.commandSet.pushWall);
	priv.commandSet.ambush = new Command();
	vec_push(priv.commandSet.all, CommandPtr_t,
		priv.commandSet.ambush);
	priv.commandSet.toggleGrid = new Command();
	vec_push(priv.commandSet.all, CommandPtr_t,
		priv.commandSet.toggleGrid);
	priv.commandSet.saveMaps = new Command();
	vec_push(priv.commandSet.all, CommandPtr_t,
		priv.commandSet.saveMaps);
	priv.commandSet.loadMaps = new Command();
	vec_push(priv.commandSet.all, CommandPtr_t,
		priv.commandSet.loadMaps);
	priv.commandSet.picker = new Command();
	vec_push(priv.commandSet.all, CommandPtr_t,
		priv.commandSet.picker);
	priv.commandSet.removeTile = new Command();
	vec_push(priv.commandSet.all, CommandPtr_t,
		priv.commandSet.removeTile);
	priv.commandSet.nextDir = new Command();
	vec_push(priv.commandSet.all, CommandPtr_t,
		priv.commandSet.nextDir);
	priv.commandSet.nextSkill = new Command();
	vec_push(priv.commandSet.all, CommandPtr_t,
		priv.commandSet.nextSkill);
	priv.commandSet.clearMap = new Command();
	vec_push(priv.commandSet.all, CommandPtr_t,
		priv.commandSet.clearMap);
	priv.commandSet.clearSolid = new Command();
	vec_push(priv.commandSet.all, CommandPtr_t,
		priv.commandSet.clearSolid);
	priv.commandSet.cutTile = new Command();
	vec_push(priv.commandSet.all, CommandPtr_t,
		priv.commandSet.cutTile);
	priv.commandSet.tileBox = new Command();
	vec_push(priv.commandSet.all, CommandPtr_t,
		priv.commandSet.tileBox);
	priv.commandSet.nextMap = new Command();
	vec_push(priv.commandSet.all, CommandPtr_t,
		priv.commandSet.nextMap);
	priv.commandSet.prevMap = new Command();
	vec_push(priv.commandSet.all, CommandPtr_t,
		priv.commandSet.prevMap);
	priv.commandSet.moveTileLeft = new Command();
	vec_push(priv.commandSet.all, CommandPtr_t,
		priv.commandSet.moveTileLeft);
	priv.commandSet.moveTileRight = new Command();
	vec_push(priv.commandSet.all, CommandPtr_t,
		priv.commandSet.moveTileRight);
	priv.commandSet.moveTileUp = new Command();
	vec_push(priv.commandSet.all, CommandPtr_t,
		priv.commandSet.moveTileUp);
	priv.commandSet.moveTileDown = new Command();
	vec_push(priv.commandSet.all, CommandPtr_t,
		priv.commandSet.moveTileDown);
	priv.commandSet.moveViewLeft = new Command();
	vec_push(priv.commandSet.all, CommandPtr_t,
		priv.commandSet.moveViewLeft);
	priv.commandSet.moveViewRight = new Command();
	vec_push(priv.commandSet.all, CommandPtr_t,
		priv.commandSet.moveViewRight);
	priv.commandSet.moveViewUp = new Command();
	vec_push(priv.commandSet.all, CommandPtr_t,
		priv.commandSet.moveViewUp);
	priv.commandSet.moveViewDown = new Command();
	vec_push(priv.commandSet.all, CommandPtr_t,
		priv.commandSet.moveViewDown);
	priv.commandSet.panView = new Command();
	vec_push(priv.commandSet.all, CommandPtr_t,
		priv.commandSet.panView);
	priv.commandSet.yankModeTile = new Command();
	vec_push(priv.commandSet.all, CommandPtr_t,
		priv.commandSet.yankModeTile);
	priv.commandSet.yankModeSector = new Command();
	vec_push(priv.commandSet.all, CommandPtr_t,
		priv.commandSet.yankModeSector);
	priv.commandSet.yankModeZone = new Command();
	vec_push(priv.commandSet.all, CommandPtr_t,
		priv.commandSet.yankModeZone);
	priv.commandSet.yankModePreview = new Command();
	vec_push(priv.commandSet.all, CommandPtr_t,
		priv.commandSet.yankModePreview);
	priv.commandSet.yankModeThing = new Command();
	vec_push(priv.commandSet.all, CommandPtr_t,
		priv.commandSet.yankModeThing);
	priv.commandSet.yankModeTrigger = new Command();
	vec_push(priv.commandSet.all, CommandPtr_t,
		priv.commandSet.yankModeTrigger);
	priv.commandSet.tileModeEast = new Command();
	vec_push(priv.commandSet.all, CommandPtr_t,
		priv.commandSet.tileModeEast);
	priv.commandSet.tileModeNorth = new Command();
	vec_push(priv.commandSet.all, CommandPtr_t,
		priv.commandSet.tileModeNorth);
	priv.commandSet.tileModeSouth = new Command();
	vec_push(priv.commandSet.all, CommandPtr_t,
		priv.commandSet.tileModeSouth);
	priv.commandSet.tileModeWest = new Command();
	vec_push(priv.commandSet.all, CommandPtr_t,
		priv.commandSet.tileModeWest);
	priv.commandSet.actorGridZoomIn = new Command();
	vec_push(priv.commandSet.all, CommandPtr_t,
		priv.commandSet.actorGridZoomIn);
	priv.commandSet.actorGridZoomOut = new Command();
	vec_push(priv.commandSet.all, CommandPtr_t,
		priv.commandSet.actorGridZoomOut);
	priv.commandSet.toggle3DView = new Command();
	vec_push(priv.commandSet.all, CommandPtr_t,
		priv.commandSet.toggle3DView);
	priv.commandSet.toggle3DViewCaptureInput = new Command();
	vec_push(priv.commandSet.all, CommandPtr_t,
		priv.commandSet.toggle3DViewCaptureInput);
}

UwmfTool::~UwmfTool()
{
	vec_repeat(priv.commandSet.all, CommandPtr_t, delete x);
	vec_free(priv.commandSet.all, CommandPtr_t);
}

void UwmfTool::addToEdit(Edit *edit)
{
	edit->addItem_int("mapIndex", &priv.mapIndex);
	edit->addItem_int("tilePos.x", &lwlib_X(priv.tilePos));
	edit->addItem_int("tilePos.y", &lwlib_Y(priv.tilePos));
	edit->addItem_double("tileMoveSensitivity",
		&priv.tileMoveSensitivity);
	edit->addItem_int("grid", &priv.grid);
	edit->addItem_int("actorGridTiles", &priv.actorGridTiles);
	edit->addItem_double("tileCursorSize", &priv.tileCursorSize);
	edit->addItem_bool("ceilingMode", &priv.ceilingMode);
	lwlib_Edit_AddGroup(edit, "commandSet",
		commandSet_AddToEdit(edit));
	edit->addItem_bool("showGrid", &priv.showGrid);
	edit->addItem_enum("tileMode", (int *)&priv.tileMode,
		TileMode::strs, NULL, TileMode::max);
	edit->addItem_enum("yankMode", (int *)&priv.yank.mode,
		YankMode::strs, NULL, YankMode::Max);
	lwlib_Edit_AddGroup(edit, "sidePane", priv.sidePane.addToEdit(edit));
	lwlib_Edit_AddGroup(edit, "view3D", view3D_AddToEdit(edit));
}

void UwmfTool::updateEdit(Edit *edit)
{
	edit->addItem_group("map");
	map_UpdateEdit(edit);
	edit->navigateBack();
}

void UwmfTool::prepare3DView()
{
	if (activeView3DWindow.renderSurf!=NULL)
	{
		SDL_FreeSurface(activeView3DWindow.renderSurf);
		activeView3DWindow.renderSurf=0;
	}
	if (screenBuffer!=NULL)
	{
		SDL_FreeSurface(screenBuffer);
		screenBuffer=0;
	}

	auto widthNoSp = [&]() -> int
	{
		Point2i glDims;
		glDims = priv.gl->getDims();
		return glDims.v[0] - box_span(sidePaneBounds()).v[0];
	};

	if (priv.view3D.scale>0.1 && (int)(priv.view3D.scale*widthNoSp())>=320 && priv.view3D.scale < 0.75)
	{
		SetViewSize((int)(widthNoSp()*priv.view3D.scale), (int)(screenHeight*priv.view3D.scale));
	}
	else
	{
		// w = h*4/3
		// h = w*3/4
		const int w = (widthNoSp()/2);
		const int h = w * 3 / 4;
		SetViewSize(w, h);
	}
	viewscreenx = viewscreeny = screenofs = 0;

	activeView3DWindow.renderSurf=VL_CreateScreenSurfaceRGBA (viewwidth, viewheight);

	screenBuffer = SDL_CreateRGBSurface(SDL_SWSURFACE, viewwidth,
		viewheight, 8, 0, 0, 0, 0);
	if(!screenBuffer)
	{
		printf("Unable to create screen buffer surface: %s\n", SDL_GetError());
		exit(1);
	}
	SDL_SetColors(screenBuffer, gamepal, 0, 256);

	bufferPitch = screenBuffer->pitch;

	curSurface = screenBuffer;
	curPitch = bufferPitch;
}

void UwmfTool::updateView3D()
{
	PollControls ();
	ControlMovement (player);

	player->tilex = (short)(OB_GetX(player) >> TILESHIFT);
	player->tiley = (short)(OB_GetY(player) >> TILESHIFT);

	priv.tilePos.v[0]=player->tilex;
	priv.tilePos.v[1]=player->tiley;
	priv.tileMove.v[0]=fixedpt_toconst(player->x&(TILEGLOBAL-1));
	priv.tileMove.v[1]=fixedpt_toconst(player->y&(TILEGLOBAL-1));

	activeView3DWindow.playerPos=vec2f(fixedpt_toconst(player->x), fixedpt_toconst(player->y));
	activeView3DWindow.playerFineAngle=player->fineangle;
}

bool UwmfTool::view3DHasFocus() const
{
	return (activeView3DWindow.activeDisplay && priv.view3D.captureInput);
}

void UwmfTool::ignoreScansView3D(std::vector<SDLKey> &v) const
{
	int i;
	for (i=0; i < NUMBUTTONS; i++)
	{
		if (buttonscan[i][0] != sc_None)
			v.push_back((SDLKey)buttonscan[i][0]);
		if (buttonscan[i][1] != sc_None)
			v.push_back((SDLKey)buttonscan[i][1]);
	}
}

void UwmfTool::ignoreMButtonsView3D(std::vector<Mouse_Button::e> &v) const
{
	if (buttonmouse[0] != bt_nobutton)
		v.push_back(Mouse_Button::Left);
	if (buttonmouse[1] != bt_nobutton)
		v.push_back(Mouse_Button::Right);
	if (buttonmouse[2] != bt_nobutton)
		v.push_back(Mouse_Button::Middle);
}

namespace UwmfToolLib
{
	template <typename SpotContentType>
	void fillZone(SpotContentType contentType, Map &map, UseCountVec &zoneUseCounts, MapSpot curSpot, lwlib::Point3i curTilePos, MapSpot yankSpot)
	{
		// fill current zone with copied zone

		int from, to;

		std::function<void(const lwlib::Point3i &pos)> replaceZones;
		replaceZones = [&](const lwlib::Point3i &pos)
		{
			if (tileInMap(map, pos))
			{
				auto &spot = getMapSpot(map, pos);
				auto varzoneind = MakeSpotContentVariant(spot.tileind, spot.sectorind, spot.zoneind);
				auto &spotzoneind = varzoneind.resolve(contentType);
				if (spotzoneind == from)
				{
					spotzoneind = to;
					replaceZones(pos + lwlib::vec3i(-1, 0, 0));
					replaceZones(pos + lwlib::vec3i(1, 0, 0));
					replaceZones(pos + lwlib::vec3i(0, -1, 0));
					replaceZones(pos + lwlib::vec3i(0, 1, 0));
					replaceZones(pos + lwlib::vec3i(0, 0, -1));
					replaceZones(pos + lwlib::vec3i(0, 0, 1));
				}
			}
		};

		auto varcurspotzoneind = MakeSpotContentVariant(curSpot.tileind, curSpot.sectorind, curSpot.zoneind);
		const int curspotzoneind = varcurspotzoneind.resolve(contentType);

		auto varzones = MakeSpotContentVariant3(map.tiles, map.sectors, map.zones);
		auto &zones = varzones.resolve(contentType);

		auto varyankspotzoneind = MakeSpotContentVariant(yankSpot.tileind, yankSpot.sectorind, yankSpot.zoneind);
		const int yankspotzoneind = varyankspotzoneind.resolve(contentType);

		if ((unsigned)curspotzoneind < zones.size() &&
			curspotzoneind != yankspotzoneind)
		{
			from = curspotzoneind;
			to = yankspotzoneind;
			replaceZones(curTilePos);

			resetTileUseCount(SpotContentTypes::Zone(), map, zoneUseCounts);
		}
	}
}

/**
 *
 * fillZone
 *
 * This function will replace a zone with the yanked zone. The user is expected
 * to follow this procedure:
 *
 *   1. copy a zone
 *   2. move the tile cursor inside another zone
 *   3. issue the command
 *
 * If this is done correctly, the tiles inside that zone will be updated.
 *
 */
void UwmfTool::fillZone()
{
	Map &map = getMap(priv.mapIndex);

	UwmfToolLib::fillZone(SpotContentTypes::Zone(), map, priv.zoneUseCounts[priv.mapIndex], curMapSpot(map), curTilePos(), priv.yank.spot);
}

/**
 *
 * fillZoneWalls
 *
 * This function will replace tiles bounding a zone with the yanked tile. The
 * user is expected to follow this procedure:
 *
 *   1. copy a tile
 *   2. move the tile cursor inside a zone and next to a wall he wishes to replace
 *   3. issue the command
 *
 * If this is done correctly, the tiles surrounding that zone will be updated.
 * This function will also ensure tiles surrounding multiple zones are *not*
 * replaced.
 *
 */
void UwmfTool::fillZoneWalls()
{
	Map &map = getMap(priv.mapIndex);

	int fromZone;
	int fromTile, toTile;

	auto countWallZones = [&](const lwlib::Point3i &pos) -> int
	{
		std::map<int, bool> zoneinds;

		auto findZoneAt = [&](int xoff, int yoff)
		{
			auto pos2 = pos + lwlib::vec3i(xoff,yoff,0);
			if (tileInMap(map, pos2))
			{
				auto &spot = getMapSpot(map, pos2);
				if ((unsigned)spot.zoneind < map.zones.size())
				{
					zoneinds[spot.zoneind] = true;
				}
			}
		};
		findZoneAt(1, 0);
		findZoneAt(1, 1);
		findZoneAt(0, 1);
		findZoneAt(-1, 1);
		findZoneAt(-1, 0);
		findZoneAt(-1, -1);
		findZoneAt(0, -1);
		findZoneAt(1, -1);

		return zoneinds.size();
	};

	auto replaceWall = [&](const lwlib::Point3i &pos, TileSides::Resolver side)
	{
		if (tileInMap(map, pos))
		{
			auto &spot = getMapSpot(map, pos);
			if (spot.tileind == fromTile && (unsigned)spot.zoneind >= map.zones.size())
			{
				if(countWallZones(pos) <= 1)
				{
					spot.tileind = toTile;
				}
				else
				{
					UwmfDoc::Tile tile = map.tiles[fromTile];
					AccessTexture(tile, side.invert()) =
						AccessTexture(map.tiles[toTile], side);

					addNewTile(SpotContentTypes::Tile(), map,
						tile, spot.tileind, priv.tileUseCounts[priv.mapIndex],
						AddTileFlags::none);
				}
			}
		}
	};

	using Pos3 = std::tuple<int, int, int>;
	std::map<Pos3, bool> visited;

	std::function<void(const lwlib::Point3i &pos)> visitZones;
	visitZones = [&](const lwlib::Point3i &pos)
	{
		auto tpos = std::make_tuple(pos.v[0], pos.v[1], pos.v[2]);
		if (tileInMap(map, pos) && visited.find(tpos) == visited.end())
		{
			visited[tpos] = true;

			const auto &spot = getMapSpot(map, pos);
			if (spot.zoneind == fromZone)
			{
				visitZones(pos + lwlib::vec3i(-1, 0, 0));
				visitZones(pos + lwlib::vec3i(1, 0, 0));
				visitZones(pos + lwlib::vec3i(0, -1, 0));
				visitZones(pos + lwlib::vec3i(0, 1, 0));
				visitZones(pos + lwlib::vec3i(0, 0, -1));
				visitZones(pos + lwlib::vec3i(0, 0, 1));

				replaceWall(pos + lwlib::vec3i(1, 0, 0), TileSides::Resolver(TileMode::east));
				replaceWall(pos + lwlib::vec3i(0, 1, 0), TileSides::Resolver(TileMode::south));
				replaceWall(pos + lwlib::vec3i(-1, 0, 0), TileSides::Resolver(TileMode::west));
				replaceWall(pos + lwlib::vec3i(0, -1, 0), TileSides::Resolver(TileMode::north));
			}
		}
	};

	const auto &curSpot = curMapSpot(map);

	if ((unsigned)curSpot.zoneind < map.zones.size())
	{
		fromZone = curSpot.zoneind;

		for (auto mode : TileMode::all)
		{
			auto side = TileSides::Resolver(mode);
			auto wallPos = curTilePos();
			PosOffset(side, wallPos.v[0], wallPos.v[1]);

			const auto &wallSpot = getMapSpot(map, wallPos);

			if ((unsigned)wallSpot.tileind < map.tiles.size())
			{
				const auto &tile = map.tiles[wallSpot.tileind];
				const bool isdoor = (tile.offsetVertical || tile.offsetHorizontal);
				if(!isdoor)
				{
					fromTile = wallSpot.tileind;
					toTile = priv.yank.spot.tileind;

					visited.clear();
					visitZones(curTilePos());

					resetTileUseCount(SpotContentTypes::Tile(), map,
						priv.tileUseCounts[priv.mapIndex]);
				}
			}
		}
	}
}

/**
 *
 * fillZoneSectors
 *
 * This function will replace sectors inside, and on the boundary of, a zone
 * with the yanked sector. The user is expected to follow this procedure:
 *
 *   1. copy a sector
 *   2. move the tile cursor inside a zone (where a sector is also present)
 *   3. issue the command
 *
 * If this is done correctly, the sectors inside, and on the boundary of, that
 * zone will be updated.
 *
 */
void UwmfTool::fillZoneSectors()
{
	Map &map = getMap(priv.mapIndex);

	int fromZone;
	int fromSector, toSector;

	auto replaceSector = [&](const lwlib::Point3i &pos)
	{
		if (tileInMap(map, pos))
		{
			auto &spot = getMapSpot(map, pos);
			if (spot.sectorind == fromSector ||
					(unsigned)spot.sectorind >= map.sectors.size())
			{
				spot.sectorind = toSector;
			}
		}
	};

	using Pos3 = std::tuple<int, int, int>;
	std::map<Pos3, bool> visited;

	std::function<void(const lwlib::Point3i &pos)> visitZones;
	visitZones = [&](const lwlib::Point3i &pos)
	{
		auto tpos = std::make_tuple(pos.v[0], pos.v[1], pos.v[2]);
		if (tileInMap(map, pos) && visited.find(tpos) == visited.end())
		{
			visited[tpos] = true;

			const auto &spot = getMapSpot(map, pos);
			if (spot.zoneind == fromZone)
			{
				visitZones(pos + lwlib::vec3i(-1, 0, 0));
				visitZones(pos + lwlib::vec3i(1, 0, 0));
				visitZones(pos + lwlib::vec3i(0, -1, 0));
				visitZones(pos + lwlib::vec3i(0, 1, 0));
				visitZones(pos + lwlib::vec3i(0, 0, -1));
				visitZones(pos + lwlib::vec3i(0, 0, 1));

				replaceSector(pos + lwlib::vec3i(1, 0, 0));
				replaceSector(pos + lwlib::vec3i(1, 1, 0));
				replaceSector(pos + lwlib::vec3i(0, 1, 0));
				replaceSector(pos + lwlib::vec3i(-1, 1, 0));
				replaceSector(pos + lwlib::vec3i(-1, 0, 0));
				replaceSector(pos + lwlib::vec3i(-1, -1, 0));
				replaceSector(pos + lwlib::vec3i(0, -1, 0));
				replaceSector(pos + lwlib::vec3i(1, -1, 0));
			}
		}
	};

	const auto &curSpot = curMapSpot(map);

	if ((unsigned)curSpot.zoneind < map.zones.size() && (unsigned)curSpot.sectorind < map.sectors.size())
	{
		fromZone = curSpot.zoneind;

		fromSector = curSpot.sectorind;
		toSector = priv.yank.spot.sectorind;

		visited.clear();
		visitZones(curTilePos());

		resetTileUseCount(SpotContentTypes::Sector(), map,
			priv.sectorUseCounts[priv.mapIndex]);
	}
}

void UwmfTool::updateFrame()
{
	Yank *yank;

	yank = &priv.yank;

	if (priv.loadMaps)
	{
		priv.loadMaps = false;
		loadMaps();
	}

	if (priv.saveMaps)
	{
		priv.saveMaps = false;
		saveMaps();
	}

	if (!priv.edit->isActive())
	{
		std::vector<SDLKey> ignoreScans;
		std::vector<Mouse_Button::e> ignoreMButtons;
		if (view3DHasFocus())
		{
			ignoreScansView3D(ignoreScans);
			lwlib_Keys_SetIgnoreScans(priv.keys, &ignoreScans);

			ignoreMButtonsView3D(ignoreMButtons);
			priv.mouse->setIgnoreMButtons(&ignoreMButtons);
		}

		vec_repeat(priv.commandSet.all, CommandPtr_t,
			x->processEvents(priv.keys, priv.mouse));

		lwlib_Keys_SetIgnoreScans(priv.keys, NULL);
		priv.mouse->setIgnoreMButtons(NULL);
	}

	if (!view3DHasFocus())
		tilePosMotion();
	panMotion();
	tileManip();

	if (priv.commandSet.toggleCeilingMode->pending())
	{
		priv.ceilingMode = !priv.ceilingMode;
		if (priv.ceilingMode)
		{
			disp.ceil = true;
			disp.floor = false;
		}
		else
		{
			disp.ceil = false;
			disp.floor = true;
		}
	}
	if (priv.commandSet.saveMaps->pending())
	{
		priv.saveMaps = true;
	}
	if (priv.commandSet.loadMaps->pending())
	{
		priv.loadMaps = true;
	}
	if (priv.commandSet.picker->pending())
	{
		priv.pickerPending = true;
		setYankMode(YankMode::Picker);
	}

	if (priv.commandSet.removeTile->pending())
	{
		removeTile();
	}

	if (priv.commandSet.nextDir->pending())
	{
		nextDir();
	}

	if (priv.commandSet.nextSkill->pending())
	{
		nextSkill();
	}

	if (priv.commandSet.clearMap->pending())
	{
		Map &map = getMap(priv.mapIndex);
		typedef std::vector<UwmfDoc::Planemap> PlanemapVec;
		for (PlanemapVec::iterator it = map.planemaps.begin(); it != map.planemaps.end(); ++it)
		{
			UwmfDoc::Planemap &planemap = *it;
			std::fill(planemap.spots.begin(), planemap.spots.end(),
				UwmfDoc::Planemap::Spot());
		}
		map.things.clear();
		map.triggers.clear();
		resetTileUseCounts(map, priv.mapIndex);
	}

	if (priv.commandSet.clearSolid->pending())
	{
		clearSolid();
	}

	if (priv.commandSet.cutTile->pending())
	{
		yankTile();
		removeTile();
	}

	if (priv.commandSet.tileBox->pending())
	{
		setYankMode(YankMode::TileBox);
		lwlib_box_lower(yank->tileBox) = 
			lwlib_box_upper(yank->tileBox) = priv.tilePos;
		yank->tileBoxForming = true;
	}

	if (yank->tileBoxForming)
	{
		lwlib_box_upper(yank->tileBox) = priv.tilePos;
	}

	if (priv.commandSet.nextMap->pending() && priv.maps.size() > 0)
	{
		priv.mapIndex = (unsigned)(priv.mapIndex + 1) % priv.maps.size();
	}
	if (priv.commandSet.prevMap->pending() && priv.maps.size() > 0)
	{
		priv.mapIndex = (unsigned)(priv.mapIndex + priv.maps.size() - 1) % priv.maps.size();
	}

	const int actorgridtiles = (usesActorGrid(priv.yank.mode) ?
		priv.actorGridTiles : 1);
	const double movedist = (1.0 / actorgridtiles);
	auto tilePosf = vec_double(priv.tilePos) + priv.tileMove;
	auto move = lwlib::vec2f_zero();
	if (priv.commandSet.moveTileLeft->pending())
	{
		move += lwlib::vec2f(-movedist, 0);
	}
	if (priv.commandSet.moveTileRight->pending())
	{
		move += lwlib::vec2f(movedist, 0);
	}
	if (priv.commandSet.moveTileUp->pending())
	{
		move += lwlib::vec2f(0, -movedist);
	}
	if (priv.commandSet.moveTileDown->pending())
	{
		move += lwlib::vec2f(0, movedist);
	}

	bool doViewMove = false;
	if (priv.commandSet.moveViewLeft->pending())
	{
		move += lwlib::vec2f(-movedist, 0);
		doViewMove = true;
	}
	if (priv.commandSet.moveViewRight->pending())
	{
		move += lwlib::vec2f(movedist, 0);
		doViewMove = true;
	}
	if (priv.commandSet.moveViewUp->pending())
	{
		move += lwlib::vec2f(0, -movedist);
		doViewMove = true;
	}
	if (priv.commandSet.moveViewDown->pending())
	{
		move += lwlib::vec2f(0, movedist);
		doViewMove = true;
	}
	tilePosf += move;
	if (doViewMove && !vec_equal(vec_floorint(tilePosf), priv.tilePos, 0))
		priv.pan -= vec3(move * ((double)priv.grid / movedist));
	priv.tilePos = vec_floorint(tilePosf);
	priv.tileMove = tilePosf - vec_double(priv.tilePos);

	if (priv.commandSet.toggleGrid->pending())
	{
		priv.showGrid = !priv.showGrid;
	}

	if (priv.commandSet.yankModeTile->pending())
	{
		priv.yank.mode = YankMode::Tile;
	}
	if (priv.commandSet.yankModeSector->pending())
	{
		priv.yank.mode = YankMode::Sector;
	}
	if (priv.commandSet.yankModeZone->pending())
	{
		priv.yank.mode = YankMode::Zone;
	}
	if (priv.commandSet.yankModePreview->pending())
	{
		priv.yank.mode = YankMode::Preview;
	}
	if (priv.commandSet.yankModeThing->pending())
	{
		priv.yank.mode = YankMode::Thing;
	}
	if (priv.commandSet.yankModeTrigger->pending())
	{
		priv.yank.mode = YankMode::Trigger;
	}

	if (priv.commandSet.tileModeEast->pending())
	{
		priv.tileMode = TileMode::east;
	}
	if (priv.commandSet.tileModeNorth->pending())
	{
		priv.tileMode = TileMode::north;
	}
	if (priv.commandSet.tileModeSouth->pending())
	{
		priv.tileMode = TileMode::south;
	}
	if (priv.commandSet.tileModeWest->pending())
	{
		priv.tileMode = TileMode::west;
	}

	if (priv.commandSet.toggle3DView->pending() ||
		(priv.view3D.activeDisplay && priv.commandSet.quit->pending()))
	{
		priv.view3D.activeDisplay=!priv.view3D.activeDisplay;
		priv.view3D.captureInput=false;
	}

	if (priv.commandSet.toggle3DViewCaptureInput->pending() ||
		(priv.view3D.activeDisplay && priv.commandSet.quit->pending()))
	{
		priv.view3D.activeDisplay=!priv.view3D.activeDisplay;
		priv.view3D.captureInput=(priv.view3D.activeDisplay?true:false);
	}

	if (view3DHasFocus() && !priv.edit->isActive())
		updateView3D();

	if (priv.view3D.activeDisplay != activeView3DWindow.activeDisplay ||
		priv.view3D.scale != activeView3DWindow.scale)
	{
		// update player position only when activating 3d view
		if (priv.view3D.activeDisplay != activeView3DWindow.activeDisplay &&
			priv.view3D.activeDisplay)
		{
			int i;
			Point2f pos;
			for (i = 0; i < 2; i++)
			{
				lwlib_C(pos, i) = (lwlib_C(priv.tilePos, i) +
					lwlib_C(priv.tileMove, i));
			}
			activeView3DWindow.playerPos = pos;

			anglefrac = 0;
			memset (buttonstate, 0, sizeof (buttonstate));
		}

		activeView3DWindow.activeDisplay = priv.view3D.activeDisplay;
		activeView3DWindow.scale = priv.view3D.scale;
		prepare3DView();
	}
}

void UwmfTool::populateViewMap()
{
	Map &map = getMap(priv.mapIndex);

	if (map.globProp.width != uwmfmap.width || map.globProp.height != uwmfmap.height)
	{
		uwmfmap.width = map.globProp.width;
		uwmfmap.height = map.globProp.height;

		activeView3DWindow.tilemapvec.clear();
		activeView3DWindow.tilemapvec.resize(uwmfmap.width*uwmfmap.height);

		activeView3DWindow.spotvisvec.clear();
		activeView3DWindow.spotvisvec.resize(uwmfmap.width*uwmfmap.height);

		activeView3DWindow.flatmapvec.clear();
		activeView3DWindow.flatmapvec.resize(uwmfmap.width*uwmfmap.height);

		uwmfmap.tilemap = &activeView3DWindow.tilemapvec[0];
		uwmfmap.spotvis = &activeView3DWindow.spotvisvec[0];
		uwmfmap.flatmap = &activeView3DWindow.flatmapvec[0];
	}

	activeView3DWindow.flattexpages[0].clear();
	activeView3DWindow.flattexpages[1].clear();

	int x, y;
	Point2i p1, p2;

	memset(tilemaptm,0,mapareatm*sizeof(word));
	memset(flatmaptm,0,mapareatm*sizeof(word));

	if (map.tiles.size() + 1 != activeView3DWindow.numtiletexpages)
	{
		activeView3DWindow.numtiletexpages = map.tiles.size() + 1;

		const unsigned numpages = activeView3DWindow.numtiletexpages;
		auto &ttp = activeView3DWindow.tiletexpages;
		for (auto &tp : ttp)
		{
			tp.resize(numpages);
			tp[0] = PM_GetTexture(0);
		}
	}

	if (map.sectors.size() + 1 != activeView3DWindow.numflattexpages)
	{
		activeView3DWindow.numflattexpages = map.sectors.size() + 1;

		const unsigned numpages = activeView3DWindow.numflattexpages;
		auto &ftp = activeView3DWindow.flattexpages;
		for (auto &tp : ftp)
		{
			tp.resize(numpages);
			tp[0] = PM_GetTexture(0);
		}
	}

	p1 = vec2i(0, 0);
	p2 = vec2i(map.globProp.width, map.globProp.height);
	for (y = lwlib_Y(p1); y < lwlib_Y(p2); y++)
	{
		for (x = lwlib_X(p1); x < lwlib_X(p2); x++)
		{
			MapSpot spot = getMapSpot(map, x, y, priv.plane);

			if ((unsigned)spot.tileind < map.tiles.size() &&
				(unsigned)spot.tileind < 0x7fff)
			{
				const auto &tile = map.tiles[spot.tileind];
				const bool isdoor = (tile.offsetVertical || tile.offsetHorizontal);
				tilemaptm[x*mapheighttm+y] = (spot.tileind + 1) | (isdoor ? 0x8000 : 0);

				auto &ttp = activeView3DWindow.tiletexpages;
				ttp[0][spot.tileind + 1] = getVertTileTex(spot.tileind, -1);
				ttp[1][spot.tileind + 1] = getHorizTileTex(spot.tileind, 1);
				ttp[2][spot.tileind + 1] = getHorizTileTex(spot.tileind, -1);
				ttp[3][spot.tileind + 1] = getVertTileTex(spot.tileind, 1);
			}

			if ((unsigned)spot.sectorind < map.sectors.size() &&
				(unsigned)spot.sectorind < 0x7fff)
			{
				flatmaptm[x*mapheighttm+y] = (spot.sectorind + 1);

				auto &ftp = activeView3DWindow.flattexpages;
				ftp[0][spot.sectorind + 1] = getFlatTex(spot.sectorind, false);
				ftp[1][spot.sectorind + 1] = getFlatTex(spot.sectorind, true);
			}
		}
	}

	uwmfmap.tiletexpages[0] = &activeView3DWindow.tiletexpages[0][0];
	uwmfmap.tiletexpages[1] = &activeView3DWindow.tiletexpages[1][0];
	uwmfmap.tiletexpages[2] = &activeView3DWindow.tiletexpages[2][0];
	uwmfmap.tiletexpages[3] = &activeView3DWindow.tiletexpages[3][0];

	uwmfmap.flattexpages[0] = &activeView3DWindow.flattexpages[0][0];
	uwmfmap.flattexpages[1] = &activeView3DWindow.flattexpages[1][0];

	objlisttm.clear();
	objlisttm.reserve(map.things.size());

	auto addThing = [&](const UwmfDoc::Thing &thing) {
		// thing.x, thing.y, thing.angle
		UwmfMap::Object obj;
		obj.x = fixedpt_rconst(thing.x);
		obj.y = fixedpt_rconst(thing.y);
		obj.tilex = (obj.x >> TILESHIFT);
		obj.tiley = (obj.y >> TILESHIFT);
		obj.dir = nodir;
		obj.angle = thing.angle;
		obj.fineangle = obj.angle * FINEANGLES / ANGLES;

		if (priv.uwefActorMap.find(thing.type) != priv.uwefActorMap.end())
		{
			const auto &actor = priv.uwefActorMap[thing.type];
			const std::string texname = (thing.patrol ?
				actor.patrolSprite : actor.standSprite);

			ResourceLib::ResourceInfoMan::Record resourceInfo;
			if (priv.resourceMgr->getInfoman()->get(texname, resourceInfo))
			{
				obj.state->shapenum = resourceInfo.resId;
				if (actor.rotations > 1)
					obj.state->rotate = 1;
				objlisttm.push_back(obj);
			}
		}
	};
	std::for_each(map.things.begin(), map.things.end(), addThing);

	using namespace std::placeholders;
	uwmfmap.GetShapeTex = std::bind(&UwmfTool::getShapeTex, this, _1);
}

byte *UwmfTool::getVertTileTex(unsigned tileind, short xtilestep)
{
	Img_t img;
	lwlib_Zero(img);

	Map &map = getMap(priv.mapIndex);

	auto side = TileSides::Resolver(xtilestep < 0 ? TileMode::east : TileMode::west);

	namespace tf = ResourceLib::TexFormat;
	auto texFormat = tf::Palettized | tf::NoTranspose;

	UwmfDoc::Tile tile = map.tiles[tileind];
	img = getTexture(AccessTexture(tile, side), texFormat);
	if (!img)
		img = getTexture("NOTILE", texFormat);

	return img ? img->getData() : PM_GetTexture(0);
}

byte *UwmfTool::getHorizTileTex(unsigned tileind, short ytilestep)
{
	Img_t img;
	lwlib_Zero(img);

	Map &map = getMap(priv.mapIndex);

	auto side = TileSides::Resolver(ytilestep < 0 ? TileMode::south : TileMode::north);

	namespace tf = ResourceLib::TexFormat;
	auto texFormat = tf::Palettized | tf::NoTranspose;

	UwmfDoc::Tile tile = map.tiles[tileind];
	img = getTexture(AccessTexture(tile, side), texFormat);
	if (!img)
		img = getTexture("NOTILE", texFormat);

	return img ? img->getData() : PM_GetTexture(0);
}

byte *UwmfTool::getFlatTex(unsigned sectorind, bool ceil)
{
	Img_t img;
	lwlib_Zero(img);

	Map &map = getMap(priv.mapIndex);

	auto side = SectorSides::Resolver(ceil, !ceil);

	UwmfDoc::Sector sector = map.sectors[sectorind];
	img = getPalettizedTexture(AccessTexture(sector, side));
	if (!img)
		img = getPalettizedTexture("NOSECTOR");

	return img ? img->getData() : PM_GetTexture(0);
}

byte *UwmfTool::getShapeTex(unsigned shapenum)
{
	Img_t img;
	lwlib_Zero(img);

	{
		const auto &m = priv.resourceMgr->shapeM;
		auto it = m.find(shapenum);
		if (it != m.end())
			return it->second;
	}

	const auto &m = priv.resourceMgr->getInfoman()->resIdToNameMap;
	const auto texname = (m.find(shapenum) != m.end()) ? m.find(shapenum)->second : "NOSHAPE";

	img = getPalettizedTexture(texname);
	if (!img)
		img = getPalettizedTexture("NOSHAPE");

	SDL_Surface *surf = SDL_CreateRGBSurfaceFrom(img->getData(),
		img->getWidth(), img->getHeight(), img->getBpp()*8, img->getPitch(), 0, 0, 0, 0);
	SDL_SetColors(surf, gamepal, 0, 256);

	byte *shapetex = (byte *)PM_BuildSprite(surf);
	priv.resourceMgr->shapeM[shapenum] = shapetex;

	SDL_FreeSurface(surf);

	return shapetex;
}

void UwmfTool::drawView3D(Gl *gl)
{
	populateViewMap();

	InitActorList ();
	InitDoorList ();
	InitStaticList ();

	SpawnPlayer (0, 0, 0);

	player->x=fixedpt_rconst(activeView3DWindow.playerPos.v[0]);
	player->y=fixedpt_rconst(activeView3DWindow.playerPos.v[1]);
	player->tilex=(player->x>>TILESHIFT);
	player->tiley=(player->y>>TILESHIFT);
	player->fineangle = (int)activeView3DWindow.playerFineAngle;
	player->angle = player->fineangle * ANGLES / FINEANGLES;

	// show hands in capture input mode
	invisiblemode=(priv.view3D.captureInput?0:1);

	ThreeDRefresh ();

	SDL_BlitSurface(screenBuffer, NULL, activeView3DWindow.renderSurf, NULL);
	//SDL_UpdateRect(activeView3DWindow.renderSurf, 0, 0, 0, 0);

	auto widthNoSp = [&]() -> int
	{
		Point2i glDims;
		glDims = priv.gl->getDims();
		return glDims.v[0] - box_span(sidePaneBounds()).v[0];
	};

	gl->transferSurfPixels (activeView3DWindow.renderSurf,widthNoSp()-viewwidth,(screenHeight-viewheight)/2);
	//glRasterPos2i(screenWidth-viewwidth,(screenHeight-viewheight)/2);
	//glPixelZoom(1.0,-1.0);
	//glDrawPixels(activeView3DWindow.renderSurf->w, activeView3DWindow.renderSurf->h, GL_RGBA, GL_UNSIGNED_BYTE, (GLbyte*)activeView3DWindow.renderSurf->pixels);
}

void UwmfTool::draw(Gl *gl)
{
	gl->pushMatrix();

	gl->translateMatrix(lwlib_ExpandVector(priv.pan));

	const int grid = priv.grid;
	Map &map = getMap(priv.mapIndex);

	priv.gl->enableScissor(0, 0, mainWindowDims().v[0], priv.gl->getDims().v[1]);

	drawTiles();

	// map boundary
	priv.gl->drawBox(0, 0, map.globProp.width * grid, map.globProp.height * grid, 
		setBlend(colWhite / (unsigned char)2, 128), true);

	auto insertThingMode = [&]() -> bool
	{
		if (usesActorGrid(priv.yank.mode))
			return true;
		if (priv.yank.mode == YankMode::Picker)
		{
			std::string name;
			auto pickerObjType = priv.picker->getObjType(name);
			if (isActor(pickerObjType)) // this should never happen!
				return true;
		}
		return false;
	};

	// highlight tile under cursor
	if (insertThingMode())
	{
		const double actorgridtiles = (double)priv.actorGridTiles;
		const auto tileMoveAdj = ((vec_double(vec_floorint(priv.tileMove * actorgridtiles)) + 0.5) / actorgridtiles);
		const auto pos = (vec_double(priv.tilePos) + tileMoveAdj) - ((1.0 / actorgridtiles) * 0.5);
		const int actorgrid = grid / priv.actorGridTiles; 

		int i;
		for (i = 0; i < priv.actorGridTiles; i++)
		{
			{
				auto pos = vec_double(priv.tilePos);
				pos.v[0] += (i * (1.0 / actorgridtiles));
				priv.gl->drawBox(pos.v[0] * grid, pos.v[1] * grid, 
					actorgrid, grid, setBlend(colWhite, 128), true);
			}
			{
				auto pos = vec_double(priv.tilePos);
				pos.v[1] += (i * (1.0 / actorgridtiles));
				priv.gl->drawBox(pos.v[0] * grid, pos.v[1] * grid, 
					grid, actorgrid, setBlend(colWhite, 128), true);
			}
		}

		priv.gl->drawBox(lwlib_X(pos) * grid, 
			lwlib_Y(pos) * grid, actorgrid, actorgrid, setBlend(
			colRed, 192), BOX_USE_LINES);
		priv.gl->drawBox(lwlib_X(pos) * grid, 
			lwlib_Y(pos) * grid, actorgrid, actorgrid, setBlend(
			colRed, 64), true);
	}
	else
	{
		priv.gl->drawBox(lwlib_X(priv.tilePos) * grid, 
			lwlib_Y(priv.tilePos) * grid, grid, grid, setBlend(
			colRed, 192), BOX_USE_LINES);
		priv.gl->drawBox(lwlib_X(priv.tilePos) * grid, 
			lwlib_Y(priv.tilePos) * grid, grid, grid, setBlend(
			colRed, 64), true);
	}

	drawTileCursor();
	drawTileBox();

	gl->popMatrix();

	priv.gl->disableScissor();

	if (activeView3DWindow.activeDisplay)
		drawView3D(gl);

	drawTileInfo();

	drawSidePane();
}

void UwmfTool::startup()
{
	Tool::startup();
	priv.loadMaps = true;
}

bool UwmfTool::requestsDefaultRun() const
{
	return false;
	//return priv.uwefDoc && priv.uwefDoc->numMaps > 0;
}

namespace UwmfToolLib
{
	template <typename SpotContentType, typename ContentEdit>
	void handleTileEdit(SpotContentType contentType,
		ContentEdit &tileEdit, Map &map, UwmfDoc::Planemap::Spot &curSpot,
		lwlib::Point2i curTilePos, int curPlane,
		UseCountVec &tileUseCounts, bool editActive)
	{
		auto content = MakeSpotContentVariant3(map.tiles, map.sectors, map.zones);
		auto &tiles = content.resolve(contentType);

		auto &te = tileEdit;

		if (editActive)
		{
			te.starttile = te.tile = ContentEdit().tile;
			te.pos = curTilePos;
			te.plane = curPlane;
			te.forceAdd = false;

			auto &spot = curSpot;
			auto spotcontentind = MakeSpotContentVariant3(spot.tileind, spot.sectorind, spot.zoneind);
			auto &spottileind = spotcontentind.resolve(contentType);

			if ((unsigned)spottileind < tiles.size())
			{
				te.starttile = te.tile = tiles[spottileind];
			}
		}
		else if (!editActive)
		{
			int x, y, plane;
			x = te.pos.v[0];
			y = te.pos.v[1];
			plane = te.plane;

			auto sameProp = MakeSameTileProperties(te.starttile);

			if ((te.forceAdd || !sameProp(te.tile)) && tileInMap(map, x, y, plane))
			{
				MapSpot &spot = getMapSpot(map, x, y, plane);
				auto spotcontentind = MakeSpotContentVariant3(spot.tileind, spot.sectorind, spot.zoneind);
				auto &spottileind = spotcontentind.resolve(contentType);

				addNewTile(contentType, map,
					te.tile, spottileind, tileUseCounts,
					te.forceAdd ? AddTileFlags::forceAdd : AddTileFlags::none);
			}
		}
	}

	template <typename SpotContentType>
	void handleSpotEdit(SpotContentType contentType,
		MapSpot &spotEdit, Map &map, MapSpot &curSpot,
		lwlib::Point2i curTilePos, int curPlane, bool editActive)
	{
		auto spotEditContent = MakeSpotContentVariant4(spotEdit.tileind, spotEdit.sectorind, spotEdit.zoneind, spotEdit.tag);
		auto &te = spotEditContent.resolve(contentType);

		if (editActive)
		{
			auto curSpotContent = MakeSpotContentVariant4(curSpot.tileind, curSpot.sectorind, curSpot.zoneind, curSpot.tag);
			te = curSpotContent.resolve(contentType);
		}
		else if (!editActive)
		{
			int x, y, plane;
			x = curTilePos.v[0];
			y = curTilePos.v[1];
			plane = curPlane;

			if (tileInMap(map, x, y, plane))
			{
				MapSpot &spot = getMapSpot(map, x, y, plane);
				auto spotContent = MakeSpotContentVariant4(spot.tileind, spot.sectorind, spot.zoneind, spot.tag);
				spotContent.resolve(contentType) = te;
			}
		}
	}

	template <typename SpotContentType>
	void RemoveTileOutOfBounds(SpotContentType contentType, Map &map, int width,
		int height, UseCountVec &tileUseCounts)
	{
		for (auto &planemap : map.planemaps)
		{
			for (auto it = planemap.spots.begin(); it != planemap.spots.end(); ++it)
			{
				const unsigned ind = it - planemap.spots.begin();
				const unsigned y = ind / map.globProp.width;
				const unsigned x = ind - y * map.globProp.width;

				if (x >= (unsigned)width || y >= (unsigned)height)
				{
					auto &spot = *it;
					removeTileInd(contentType, map, spot, tileUseCounts);
				}
			}
		}
	}

	void ResizeMap(Map &map, int width, int height)
	{
		Map newMap = map;
		newMap.globProp.width = width;
		newMap.globProp.height = height;

		for (auto it = map.planemaps.begin(); it != map.planemaps.end(); ++it)
		{
			const auto &planemap = *it;
			auto &newPlanemap = *(newMap.planemaps.begin() +
				(it - map.planemaps.begin()));

			newPlanemap.spots.clear();
			newPlanemap.spots.resize(width * height);
			for (auto it = planemap.spots.begin(); it != planemap.spots.end(); ++it)
			{
				const unsigned ind = it - planemap.spots.begin();
				const unsigned y = ind / map.globProp.width;
				const unsigned x = ind - y * map.globProp.width;

				if (x < (unsigned)width && y < (unsigned)height)
					newPlanemap.spots[y * width + x] = *it;
			}
		}

		decltype(map.things) things;
		std::copy_if(map.things.begin(), map.things.end(),
			std::back_inserter(things),
			[&](const UwmfDoc::Thing &thing) -> bool {
				return (thing.x < width && thing.y < height);
			});
		newMap.things = things;

		decltype(map.triggers) triggers;
		std::copy_if(map.triggers.begin(), map.triggers.end(),
			std::back_inserter(triggers),
			[&](const UwmfDoc::Trigger &trigger) -> bool {
				return (trigger.x < width && trigger.y < height);
			});
		newMap.triggers = triggers;

		map = newMap;
	}
}

void UwmfTool::handleEditActivation(lwlib::Edit *edit)
{
	Map &map = getMap(priv.mapIndex);

	//
	// spot content editing
	//

	if (curTileInMap(map))
	{
		auto spot = curMapSpot(map);
		handleTileEdit(SpotContentTypes::Tile(), priv.tileEdit, map, spot,
			priv.tilePos, priv.plane,
			priv.tileUseCounts[priv.mapIndex], edit->isActive());
		handleTileEdit(SpotContentTypes::Sector(), priv.sectorEdit, map, spot,
			priv.tilePos, priv.plane,
			priv.sectorUseCounts[priv.mapIndex], edit->isActive());
		handleTileEdit(SpotContentTypes::Zone(), priv.zoneEdit, map, spot,
			priv.tilePos, priv.plane,
			priv.zoneUseCounts[priv.mapIndex], edit->isActive());
		handleSpotEdit(SpotContentTypes::Tag(), priv.spotEdit, map, spot,
			priv.tilePos, priv.plane, edit->isActive());
	}

	//
	// map resize
	//

	if (edit->isActive())
	{
		priv.globPropEdit = map.globProp;
	}
	else
	{
		if (map.globProp.width != priv.globPropEdit.width ||
			map.globProp.height != priv.globPropEdit.height)
		{
			const int width = lwlib::clip(priv.globPropEdit.width, 4, 256);
			const int height = lwlib::clip(priv.globPropEdit.height, 4, 256);
			RemoveTileOutOfBounds(SpotContentTypes::Tile(), map, width, height, 
				priv.tileUseCounts[priv.mapIndex]);
			RemoveTileOutOfBounds(SpotContentTypes::Sector(), map, width, height, 
				priv.sectorUseCounts[priv.mapIndex]);
			RemoveTileOutOfBounds(SpotContentTypes::Zone(), map, width, height, 
				priv.zoneUseCounts[priv.mapIndex]);

			ResizeMap(map, width, height);
		}
	}

	//
	// thing
	//

	if (priv.yank.mode == YankMode::Thing)
	{
		const double actorgridtiles = (double)priv.actorGridTiles;
		const auto tileMoveAdj = ((vec_double(vec_floorint(priv.tileMove * actorgridtiles)) + 0.5) / actorgridtiles);
		const auto pos = (vec_double(priv.tilePos) + tileMoveAdj) - ((1.0 / actorgridtiles) * 0.5);
		const auto box = vec_pair(pos, pos + (1.0 / actorgridtiles));

		auto it = std::find_if(map.things.begin(), map.things.end(),
			[&](const UwmfDoc::Thing &t) -> bool {
				return box_test(box, lwlib::vec2f(t.x, t.y)) &&
					t.z >= priv.plane && t.z < priv.plane + 1;
			});
		if (it != map.things.end())
		{
			if (edit->isActive())
			{
				priv.thingEdit = std::make_pair(*it, true);
				auto &src = priv.thingEdit.first;
				src.x = src.x - priv.tilePos.v[0];
				src.y = src.y - priv.tilePos.v[1];
				src.z = src.z - priv.plane;
			}
			else if (priv.thingEdit.second)
			{
				auto &dest = *it;
				const auto &src = priv.thingEdit.first;
				dest = src;
				dest.x = priv.tilePos.v[0] + src.x;
				dest.y = priv.tilePos.v[1] + src.y;
				dest.z = priv.plane + src.z;
			}
		}
		else
		{
			priv.thingEdit = std::make_pair(UwmfDoc::Thing(), false);
		}
	}
	else
	{
		priv.thingEdit = std::make_pair(UwmfDoc::Thing(), false);
	}

	//
	// trigger
	//

	if (priv.yank.mode == YankMode::Trigger)
	{
		const double actorgridtiles = (double)priv.actorGridTiles;
		const auto tileMoveAdj = ((vec_double(vec_floorint(priv.tileMove * actorgridtiles)) + 0.5) / actorgridtiles);
		const int triggerInd = vec_dot(vec_floorint(tileMoveAdj / (1.0 / actorgridtiles)), lwlib::vec2i(1, priv.actorGridTiles));

		std::vector<UwmfDoc::Trigger *> ptriggers;
		std::for_each(map.triggers.begin(), map.triggers.end(),
			[&](UwmfDoc::Trigger &t) {
				if (t.x == priv.tilePos.v[0] && t.y == priv.tilePos.v[1] &&
					t.z == priv.plane)
				{
					ptriggers.push_back(&t);
				}
			});
		if ((unsigned)triggerInd < ptriggers.size())
		{
			auto *it = ptriggers[triggerInd];
			if (edit->isActive())
			{
				priv.triggerEdit = std::make_pair(*it, true);
			}
			else if (priv.triggerEdit.second)
			{
				auto &dest = *it;
				const auto &src = priv.triggerEdit.first;
				dest = src;
				dest.x = priv.tilePos.v[0];
				dest.y = priv.tilePos.v[1];
				dest.z = priv.plane;
			}
		}
		else
		{
			priv.triggerEdit = std::make_pair(UwmfDoc::Trigger(), false);
		}
	}
	else
	{
		priv.triggerEdit = std::make_pair(UwmfDoc::Trigger(), false);
	}
}

void UwmfTool::entered()
{
	if (priv.yank.mode == YankMode::Picker)
	{
		std::string name;
		auto pickerObjType = priv.picker->getObjType(name);
		if (isActor(pickerObjType))
		{
			setYankMode(YankMode::Thing);
			std::vector<UwmfDoc::Thing> things;
			things.push_back(UwmfDoc::Thing());
			auto &t = things.back();
			t.type = name;
			t.x = 0.5;
			t.y = 0.5;
			t.z = 0.0;
			priv.yank.things = things;
		}
	}
}

bool UwmfTool::pickerPending()
{
	bool pending;

	pending = priv.pickerPending;
	if (pending)
	{
		priv.pickerPending = false;
	}

	return pending;
}

void UwmfTool::flipXyTileBox()
{
	if(priv.tileMode < 2)
	{
		return invertTileBox(priv.tileMode);
	}

	Yank *yank;

	yank = &priv.yank;
	if (yank->mode != YankMode::TileBox)
		return;
	Map& yankmap = yank->map;
	auto &yankplane = yankmap.planemaps[0];

	// flip tiles
	Map flipmap = yank->map;
	ResizeMap(flipmap, yankmap.globProp.height, yankmap.globProp.width);
	auto &flipplane = flipmap.planemaps[0];

	int x, y;

	for (x = 0; x < yankmap.globProp.width; x++)
	{
		for (y = 0; y < yankmap.globProp.height; y++)
		{
			const int srctileind = yankmap.globProp.width * y + x;
			const int dsttileind = flipmap.globProp.width * x + y;

			flipplane.spots[dsttileind] = yankplane.spots[srctileind];

			//const auto& spot = flipplane.spots[dsttileind];
			//if((unsigned)spot.tileind < flipmap.tiles.size())
			//{
			//	auto& tile = flipmap.tiles[spot.tileind];
			//	if(tile.offsetVertical || tile.offsetHorizontal)
			//	{
			//		tile.offsetVertical = !tile.offsetVertical;
			//		tile.offsetHorizontal = !tile.offsetHorizontal;
			//	}

			//	std::swap(tile.textureEast, tile.textureNorth);
			//	std::swap(tile.textureSouth, tile.textureWest);

			//	std::swap(tile.blockingEast, tile.blockingNorth);
			//	std::swap(tile.blockingSouth, tile.blockingWest);
			//}
		}
	}

	yankmap = flipmap;

	// flip things
	for (auto& thing : priv.yank.things)
	{
		thing.angle = normalize_angle(-(thing.angle - 135.0) + 135.0);
		std::swap(thing.x, thing.y);
	}

	// flip triggers
	for (auto& trigger : priv.yank.triggers)
	{
		std::swap(trigger.x, trigger.y);
		std::swap(trigger.activateEast, trigger.activateNorth);
		std::swap(trigger.activateSouth, trigger.activateWest);

		if(trigger.action == "Door_Open")
			trigger.arg4 = !trigger.arg4;
	}

	Vector2i span;
	span = box_span(yank->tileBox);
	std::swap(span.v[0], span.v[1]);
	yank->tileBox.p[1] = vec_add(yank->tileBox.p[0], span);
}

void UwmfTool::invertTileBox(int axis)
{
	Yank *yank;
	assert(axis == 0 || axis == 1);

	yank = &priv.yank;
	if (yank->mode != YankMode::TileBox)
		return;
	Map& yankmap = yank->map;
	auto &yankplane = yankmap.planemaps[0];

	Vector2i span;
	span = box_span(box_grow_upper(yank->tileBox,1));

	int w,h;
	vec2_get(span, w, h);

	// invert tiles
	int x, y;

	for (x = 0; x < w / (axis == 0 ? 2 : 1); x++)
	{
		for (y = 0; y < h / (axis == 1 ? 2 : 1); y++)
		{
			const int srctileind = yankmap.globProp.width * y + x;
			const int dsttileind = yankmap.globProp.width *
				(axis == 1 ? (h - y - 1) : y) +
				(axis == 0 ? (w - x - 1) : x);
			std::swap(yankplane.spots[dsttileind], yankplane.spots[srctileind]);
		}
	}

	// invert things
	for (auto& thing : priv.yank.things)
	{
		if(axis == 0)
		{
			thing.x = w - thing.x;
			thing.angle = normalize_angle(180 - thing.angle);
		}
		else
		{
			thing.y = h - thing.y;
			thing.angle = normalize_angle(-thing.angle);
		}
	}

	// invert triggers
	for (auto& trigger : priv.yank.triggers)
	{
		if(axis == 0)
			trigger.x = w - trigger.x - 1;
		else
			trigger.y = h - trigger.y - 1;
	}
}

void UwmfTool::clearTileBox()
{
	Yank *yank;

	yank = &priv.yank;
	if (yank->mode != YankMode::TileBox)
		return;

	Map &map = getMap(priv.mapIndex);

	Vector2i span;
	span = box_span(yank->tileBox);

	// delete tiles
	int x, y;

	for (x = 0; x <= span.v[0]; x++)
	{
		for (y = 0; y <= span.v[1]; y++)
		{
			auto pos = lwlib_box_lower(yank->tileBox) + vec2i(x,y);
			auto& spot = getMapSpot(map, vec3(pos));
			removeTileInd(SpotContentTypes::Tile(), map, spot,
				priv.tileUseCounts[priv.mapIndex]);
			removeTileInd(SpotContentTypes::Sector(), map, spot,
				priv.sectorUseCounts[priv.mapIndex]);
			removeTileInd(SpotContentTypes::Zone(), map, spot,
				priv.zoneUseCounts[priv.mapIndex]);
			spot.tag = 0;
		}
	}

	auto box = vec_double(box_grow_upper(yank->tileBox,1));

	// delete things
	decltype(map.things) things;
	std::copy_if(map.things.begin(), map.things.end(),
		std::back_inserter(things),
		[&](const UwmfDoc::Thing &thing) -> bool {
			return !box_test(box, vec2f(thing.x, thing.y));
		});
	map.things = things;

	// delete triggers
	decltype(map.triggers) triggers;
	std::copy_if(map.triggers.begin(), map.triggers.end(),
		std::back_inserter(triggers),
		[&](const UwmfDoc::Trigger &trigger) -> bool {
			return !box_test(box, vec2f(trigger.x, trigger.y));
		});
	map.triggers = triggers;
}

void UwmfTool::clearSolid()
{
	Map &map = getMap(priv.mapIndex);
	for (auto it = std::begin( map.planemaps );
			it != std::end( map.planemaps ); ++it)
	{
		auto &planemap = *it;
		auto newspots = planemap.spots;
		int spotind = 0;
		std::for_each(std::begin( planemap.spots ), std::end( planemap.spots ),
				[&,this]( const auto& spot ) {
					int x,y;
					x = spotind % map.globProp.width;
					y = spotind / map.globProp.width;
					int i;
					for(i = 0; i < 9; i++)
					{
						const int dx = (i % 3) - 1;
						const int dy = (i / 3) - 1;
						if(i != 4 && tileInMap(map, x+dx,y+dy,0) &&
								!this->mapSpotIsSolid(map, x+dx, y+dy, 0))
						{
							break;
						}
					}
					if(i == 9)
					{
						newspots[y * map.globProp.width + x] = UwmfDoc::Planemap::Spot();
					}
					spotind++;
				} );
		planemap.spots = newspots;
	}
	resetTileUseCounts(map, priv.mapIndex);
}
