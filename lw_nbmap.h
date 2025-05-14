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

#pragma once

#include <cstddef>
#include <string>
#include "lw_vec.h"

namespace lwlib
{
namespace NbInfoEnums
{
enum TextureInfoId
{
    tex_barDoor = 0,
    tex_Barrel = 1,
    tex_Blood1 = 2,
    tex_Blood2 = 3,
    tex_Blood3 = 4,
    tex_BlueSky = 5,
    tex_Boards = 6,
    tex_Bomb1 = 7,
    tex_bos_mountaingreen = 8,
    tex_CTYSKY03 = 9,
    tex_Door = 10,
    tex_doorTileOverlay = 11,
    tex_Exit1 = 12,
    tex_Explosion1 = 13,
    tex_Explosion2 = 14,
    tex_Explosion3 = 15,
    tex_extTileOverlay = 16,
    tex_Fence = 17,
    tex_filenameBg = 18,
    tex_floorTileOverlay = 19,
    tex_floortiles_rocky = 20,
    tex_floor_001 = 21,
    tex_floor_002 = 22,
    tex_floor_003 = 23,
    tex_floor_004 = 24,
    tex_floor_005 = 25,
    tex_floor_006 = 26,
    tex_floor_007 = 27,
    tex_font = 28,
    tex_foobar = 29,
    tex_Grenade1 = 30,
    tex_Grenade2 = 31,
    tex_Grenade3 = 32,
    tex_GrenadeProj = 33,
    tex_hdsky = 34,
    tex_hdsky2 = 35,
    tex_intTileOverlay = 36,
    tex_KeyDoorRed = 37,
    tex_Knife1 = 38,
    tex_Knife2 = 39,
    tex_Knife3 = 40,
    tex_Knife4 = 41,
    tex_Knife5 = 42,
    tex_mapObjectSelectMarker = 43,
    tex_mapOverlayDoorEW = 44,
    tex_mapOverlayDoorNS = 45,
    tex_mapOverlayThinWallEW = 46,
    tex_mapOverlayThinWallNS = 47,
    tex_MedkitPickup = 48,
    tex_white = 49,
    tex_bitmap = 50,
    tex_Pistol1 = 51,
    tex_Pistol2 = 52,
    tex_Pistol3 = 53,
    tex_Pistol4 = 54,
    tex_Pistol5 = 55,
    tex_PistolBulletsPickup = 56,
    tex_PistolReload1 = 57,
    tex_PlayerSpawnPoint = 58,
    tex_PLTSKY01 = 59,
    tex_Puff1 = 60,
    tex_Puff2 = 61,
    tex_Puff3 = 62,
    tex_Puff4 = 63,
    tex_pushWallTileOverlay = 64,
    tex_RedKeyPickup = 65,
    tex_rguard_die1 = 66,
    tex_rguard_die2 = 67,
    tex_rguard_die3 = 68,
    tex_rguard_die4 = 69,
    tex_rguard_pain1 = 70,
    tex_rguard_pain2 = 71,
    tex_rguard_shoot1 = 72,
    tex_rguard_shoot2 = 73,
    tex_rguard_shoot3 = 74,
    tex_rguard_w1_1 = 75,
    tex_rguard_w1_2 = 76,
    tex_rguard_w1_3 = 77,
    tex_rguard_w1_4 = 78,
    tex_rguard_w1_5 = 79,
    tex_rguard_w1_6 = 80,
    tex_rguard_w1_7 = 81,
    tex_rguard_w1_8 = 82,
    tex_rguard_w2_1 = 83,
    tex_rguard_w2_2 = 84,
    tex_rguard_w2_3 = 85,
    tex_rguard_w2_4 = 86,
    tex_rguard_w2_5 = 87,
    tex_rguard_w2_6 = 88,
    tex_rguard_w2_7 = 89,
    tex_rguard_w2_8 = 90,
    tex_rguard_w3_1 = 91,
    tex_rguard_w3_2 = 92,
    tex_rguard_w3_3 = 93,
    tex_rguard_w3_4 = 94,
    tex_rguard_w3_5 = 95,
    tex_rguard_w3_7 = 96,
    tex_rguard_w4_1 = 97,
    tex_rguard_w4_2 = 98,
    tex_rguard_w4_3 = 99,
    tex_rguard_w4_4 = 100,
    tex_rguard_w4_5 = 101,
    tex_rguard_w4_6 = 102,
    tex_rguard_w4_7 = 103,
    tex_rguard_w4_8 = 104,
    tex_rightBarBg = 105,
    tex_RocketLauncher1 = 106,
    tex_RocketLauncher2 = 107,
    tex_RocketLauncher3 = 108,
    tex_RocketLauncherPickup = 109,
    tex_RocketLauncherReload1 = 110,
    tex_RocketsPickup = 111,
    tex_Rocket_1 = 112,
    tex_Rocket_2 = 113,
    tex_Rocket_3 = 114,
    tex_Rocket_4 = 115,
    tex_Rocket_5 = 116,
    tex_rockwall = 117,
    tex_ShotgunPickup = 118,
    tex_ShotgunReload1 = 119,
    tex_ShotgunShellsPickup = 120,
    tex_SHTFA0 = 121,
    tex_SHTFB0 = 122,
    tex_SHTFC0 = 123,
    tex_SHTFD0 = 124,
    tex_SHTFE0 = 125,
    tex_skybox = 126,
    tex_smiley = 127,
    tex_SwitchADown = 128,
    tex_SwitchAUp = 129,
    tex_SwitchDoorA = 130,
    tex_TestPickup = 131,
    tex_topBarBg = 132,
    tex_wallTileOverlay = 133,
    tex_wall_001 = 134,
    tex_wall_002 = 135,
    tex_wall_003 = 136,
    tex_wall_004 = 137,
    tex_wall_005 = 138,
    tex_wall_006 = 139,
    tex_COUNT = 140
};

enum SfxInfoId
{
    sfx_None = -1,
    sfx_DoorClose = 0,
    sfx_DoorOpen = 1,
    sfx_Explosion = 2,
    sfx_KnifeAttack = 3,
    sfx_PickupClick = 4,
    sfx_PistolReload = 5,
    sfx_PistolShot = 6,
    sfx_PushWallOpen = 7,
    sfx_RocketLauncherReload = 8,
    sfx_RocketLauncherShot = 9,
    sfx_ShotgunCock = 10,
    sfx_ShotgunReload = 11,
    sfx_shotgunShot1 = 12,
    sfx_SwitchFlip = 13,
    sfx_testMobDie = 14,
    sfx_testMobPain = 15,
    sfx_COUNT = 16
};

enum TileType
{
    tlt_Floor = 0,
    tlt_Wall = 1,
    tlt_ThinWallNS = 2,
    tlt_ThinWallEW = 3,
    tlt_PushWall = 4,
    tlt_DoorNS = 5,
    tlt_DoorEW = 6,
    tlt_KeyDoorRedNS = 7,
    tlt_KeyDoorRedEW = 8,
    tlt_SwitchA = 9,
    tlt_SwitchDoorANS = 10,
    tlt_SwitchDoorAEW = 11,
    tlt_Exit1 = 12,
    tlt_Exit2 = 13,
    tlt_COUNT = 14
};

enum TileInfoId
{
    til_FloorTile1 = 0,
    til_FloorTile1B = 1,
    til_FloorTile1C = 2,
    til_FloorTile2 = 3,
    til_FloorTile3 = 4,
    til_FloorTile4 = 5,
    til_FloorTile5 = 6,
    til_FloorTile6 = 7,
    til_FloorTile7 = 8,
    til_DoorTileNS = 9,
    til_DoorTileEW = 10,
    til_KeyDoorRedNS = 11,
    til_KeyDoorRedEW = 12,
    til_WallTile1 = 13,
    til_WallTile2 = 14,
    til_WallTile3 = 15,
    til_WallTile4 = 16,
    til_WallTile5 = 17,
    til_WallTile6 = 18,
    til_PushWallTile = 19,
    til_FenceTileNS = 20,
    til_FenceTileEW = 21,
    til_BarDoorTileNS = 22,
    til_BarDoorTileEW = 23,
    til_BarDoorTileExtNS = 24,
    til_BarDoorTileExtEW = 25,
    til_SwitchA = 26,
    til_SwitchDoorANSExt = 27,
    til_SwitchDoorAEWExt = 28,
    til_SwitchDoorANSInt = 29,
    til_SwitchDoorAEWInt = 30,
    til_Exit1 = 31,
    til_COUNT = 32
};

enum MarkerType
{
    mkt_PlayerSpawnPoint = 0,
    mkt_ActorSpawn = 1,
    mkt_COUNT = 2
};

enum MarkerInfoId
{
    mrk_PlayerSpawnPoint = 0,
    mrk_TestMobObj = 1,
    mrk_Barrel = 2,
    mrk_ShotgunPickup = 3,
    mrk_RocketLauncherPickup = 4,
    mrk_PistolBulletsPickup = 5,
    mrk_ShotgunShellsPickup = 6,
    mrk_RocketsPickup = 7,
    mrk_MedkitPickup = 8,
    mrk_RedKeyPickup = 9,
    mrk_COUNT = 10,
    mrk_NONE = -1,
};

enum SpriteInfoId
{
    spr_TestSprite = 0,
    spr_Barrel = 1,
    spr_Knife = 2,
    spr_Grenade = 3,
    spr_Pistol = 4,
    spr_Shotgun = 5,
    spr_RocketLauncher = 6,
    spr_Puff = 7,
    spr_Blood = 8,
    spr_Bomb = 9,
    spr_GrenadeProj = 10,
    spr_Rocket = 11,
    spr_Explosion = 12,
    spr_ShotgunPickup = 13,
    spr_RocketLauncherPickup = 14,
    spr_PistolBulletsPickup = 15,
    spr_ShotgunShellsPickup = 16,
    spr_RocketsPickup = 17,
    spr_MedkitPickup = 18,
    spr_RedKeyPickup = 19,
    spr_COUNT = 20
};

enum SequenceInfoId
{
    seq_None = -1,
    seq_TestMobObjIdle = 0,
    seq_TestMobObjSee1 = 1,
    seq_TestMobObjSee2 = 2,
    seq_TestMobObjSee3 = 3,
    seq_TestMobObjSee4 = 4,
    seq_TestMobObjShoot1 = 5,
    seq_TestMobObjShoot2 = 6,
    seq_TestMobObjShoot3 = 7,
    seq_TestMobObjShoot4 = 8,
    seq_TestMobObjShoot5 = 9,
    seq_TestMobObjPain1 = 10,
    seq_TestMobObjPain2 = 11,
    seq_TestMobObjDie1 = 12,
    seq_TestMobObjDie2 = 13,
    seq_TestMobObjDie3 = 14,
    seq_TestMobObjDie4 = 15,
    seq_Barrel1 = 16,
    seq_BarrelExplode = 17,
    seq_KnifeAttack1 = 18,
    seq_KnifeAttack2 = 19,
    seq_KnifeAttack3 = 20,
    seq_KnifeAttack4 = 21,
    seq_KnifeAttack5 = 22,
    seq_KnifeAttack6 = 23,
    seq_KnifeAttack7 = 24,
    seq_GrenadeHold = 25,
    seq_GrenadeAttack1 = 26,
    seq_GrenadeAttack2 = 27,
    seq_GrenadeAttack3 = 28,
    seq_GrenadeAttack4 = 29,
    seq_PistolReady = 30,
    seq_PistolRaise = 31,
    seq_PistolLower = 32,
    seq_PistolShoot1 = 33,
    seq_PistolShoot2 = 34,
    seq_PistolShoot3 = 35,
    seq_PistolShoot4 = 36,
    seq_PistolShoot5 = 37,
    seq_PistolReload1 = 38,
    seq_ShotgunReady = 39,
    seq_ShotgunRaise = 40,
    seq_ShotgunLower = 41,
    seq_ShotgunShoot1 = 42,
    seq_ShotgunShoot2 = 43,
    seq_ShotgunShoot3 = 44,
    seq_ShotgunShoot4 = 45,
    seq_ShotgunShoot5 = 46,
    seq_ShotgunShoot6 = 47,
    seq_ShotgunShoot7 = 48,
    seq_ShotgunReload1 = 49,
    seq_ShotgunReloadChainIf = 50,
    seq_ShotgunReloadChainEnd = 51,
    seq_RocketReady = 52,
    seq_RocketRaise = 53,
    seq_RocketLower = 54,
    seq_RocketShoot1 = 55,
    seq_RocketShoot2 = 56,
    seq_RocketReload1 = 57,
    seq_Puff1 = 58,
    seq_Puff2 = 59,
    seq_Puff3 = 60,
    seq_Puff4 = 61,
    seq_Blood1 = 62,
    seq_Blood2 = 63,
    seq_Blood3 = 64,
    seq_Explosion1 = 65,
    seq_Explosion2 = 66,
    seq_Explosion3 = 67,
    seq_Bomb1 = 68,
    seq_BombExplode1 = 69,
    seq_BombExplode2 = 70,
    seq_BombExplode3 = 71,
    seq_GrenadeProj1 = 72,
    seq_GrenadeExplode = 73,
    seq_Rocket1 = 74,
    seq_RocketExplode = 75,
    seq_ShotgunPickup1 = 76,
    seq_RocketLauncherPickup1 = 77,
    seq_PistolBulletsPickup1 = 78,
    seq_ShotgunShellsPickup1 = 79,
    seq_RocketsPickup1 = 80,
    seq_MedkitPickup1 = 81,
    seq_RedKeyPickup1 = 82,
    seq_COUNT = 83
};

enum ActorInfoId
{
    act_None = -1,
    act_Player = 0,
    act_TestMobObj = 1,
    act_Barrel = 2,
    act_Puff = 3,
    act_Blood = 4,
    act_Explosion = 5,
    act_Bomb = 6,
    act_GrenadeProj = 7,
    act_Rocket = 8,
    act_ShotgunPickup = 9,
    act_RocketLauncherPickup = 10,
    act_PistolBulletsPickup = 11,
    act_ShotgunShellsPickup = 12,
    act_RocketsPickup = 13,
    act_MedkitPickup = 14,
    act_RedKeyPickup = 15,
    act_COUNT = 16
};

enum AmoInfoId
{
    amo_None = -1,
    amo_Pistol = 0,
    amo_Shotgun = 1,
    amo_Rocket = 2,
    amo_COUNT = 3
};

enum WepInfoId
{
    wep_None = -1,
    wep_Pistol = 0,
    wep_Shotgun = 1,
    wep_RocketLauncher = 2,
    wep_COUNT = 3
};

enum PickupType
{
    pup_None = -1,
    pup_TestPickup = 0,
    pup_Shotgun = 1,
    pup_RocketLauncher = 2,
    pup_PistolBullets = 3,
    pup_ShotgunShells = 4,
    pup_Rockets = 5,
    pup_Medkit = 6,
    pup_RedKey = 7,
    pup_COUNT = 8
};
} // namespace NbInfoEnums

class CNbMap
{
public:
    using TTileInfo = NbInfoEnums::TileInfoId;

    static constexpr auto MAP_WIDTH = 256;
    static constexpr auto MAP_HEIGHT = 256;
    static constexpr auto MAX_MARKER = 256;

    struct Marker
    {
        float x;
        float y;
        char infoId;
    };

    struct Fog {
        uint32_t color;
        float strength;
    };

    struct Map
    {
        char tile[MAP_WIDTH * MAP_HEIGHT];

        size_t markerCount;
        Marker marker[MAX_MARKER];
        char exitName1[128];
        char exitName2[128];
        Fog globalFog;
    };

    explicit CNbMap(lwlib::Point2i originTilePos);

    Map &GetMap() { return m_map; }

    void StoreTileInfo(TTileInfo til, int x, int y);

    void StoreMarker(int entry, float x, float y, NbInfoEnums::MarkerInfoId infoId);

    void AddMarker(float x, float y, NbInfoEnums::MarkerInfoId infoId);

    bool WriteMapFile(const std::string& outPath) const;

    bool ReadMapFile(const std::string& path);

private:
    Map m_map;
    lwlib::Point2i m_originTilePos = {};
};
}
