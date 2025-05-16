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
    tex_cultist_1_1 = 10,
    tex_cultist_1_2 = 11,
    tex_cultist_1_3 = 12,
    tex_cultist_1_4 = 13,
    tex_cultist_1_5 = 14,
    tex_Door = 15,
    tex_doorTileOverlay = 16,
    tex_Exit1 = 17,
    tex_Explosion1 = 18,
    tex_Explosion2 = 19,
    tex_Explosion3 = 20,
    tex_extTileOverlay = 21,
    tex_Fence = 22,
    tex_filenameBg = 23,
    tex_floorTileOverlay = 24,
    tex_floortiles_rocky = 25,
    tex_floor_001 = 26,
    tex_floor_002 = 27,
    tex_floor_003 = 28,
    tex_floor_004 = 29,
    tex_floor_005 = 30,
    tex_floor_006 = 31,
    tex_floor_007 = 32,
    tex_font = 33,
    tex_foobar = 34,
    tex_Grenade1 = 35,
    tex_Grenade2 = 36,
    tex_Grenade3 = 37,
    tex_GrenadeProj = 38,
    tex_hdsky = 39,
    tex_hdsky2 = 40,
    tex_intTileOverlay = 41,
    tex_KeyDoorRed = 42,
    tex_Knife1 = 43,
    tex_Knife2 = 44,
    tex_Knife3 = 45,
    tex_Knife4 = 46,
    tex_Knife5 = 47,
    tex_mapObjectSelectMarker = 48,
    tex_mapOverlayDoorEW = 49,
    tex_mapOverlayDoorNS = 50,
    tex_mapOverlayThinWallEW = 51,
    tex_mapOverlayThinWallNS = 52,
    tex_MedkitPickup = 53,
    tex_white = 54,
    tex_bitmap = 55,
    tex_Pistol1 = 56,
    tex_Pistol2 = 57,
    tex_Pistol3 = 58,
    tex_Pistol4 = 59,
    tex_Pistol5 = 60,
    tex_PistolBulletsPickup = 61,
    tex_PistolReload1 = 62,
    tex_PlayerSpawnPoint = 63,
    tex_PLTSKY01 = 64,
    tex_Puff1 = 65,
    tex_Puff2 = 66,
    tex_Puff3 = 67,
    tex_Puff4 = 68,
    tex_pushWallTileOverlay = 69,
    tex_RedKeyPickup = 70,
    tex_rguard_die1 = 71,
    tex_rguard_die2 = 72,
    tex_rguard_die3 = 73,
    tex_rguard_die4 = 74,
    tex_rguard_pain1 = 75,
    tex_rguard_pain2 = 76,
    tex_rguard_shoot1 = 77,
    tex_rguard_shoot2 = 78,
    tex_rguard_shoot3 = 79,
    tex_rguard_w1_1 = 80,
    tex_rguard_w1_2 = 81,
    tex_rguard_w1_3 = 82,
    tex_rguard_w1_4 = 83,
    tex_rguard_w1_5 = 84,
    tex_rguard_w1_6 = 85,
    tex_rguard_w1_7 = 86,
    tex_rguard_w1_8 = 87,
    tex_rguard_w2_1 = 88,
    tex_rguard_w2_2 = 89,
    tex_rguard_w2_3 = 90,
    tex_rguard_w2_4 = 91,
    tex_rguard_w2_5 = 92,
    tex_rguard_w2_6 = 93,
    tex_rguard_w2_7 = 94,
    tex_rguard_w2_8 = 95,
    tex_rguard_w3_1 = 96,
    tex_rguard_w3_2 = 97,
    tex_rguard_w3_3 = 98,
    tex_rguard_w3_4 = 99,
    tex_rguard_w3_5 = 100,
    tex_rguard_w3_7 = 101,
    tex_rguard_w4_1 = 102,
    tex_rguard_w4_2 = 103,
    tex_rguard_w4_3 = 104,
    tex_rguard_w4_4 = 105,
    tex_rguard_w4_5 = 106,
    tex_rguard_w4_6 = 107,
    tex_rguard_w4_7 = 108,
    tex_rguard_w4_8 = 109,
    tex_rightBarBg = 110,
    tex_RocketLauncher1 = 111,
    tex_RocketLauncher2 = 112,
    tex_RocketLauncher3 = 113,
    tex_RocketLauncherPickup = 114,
    tex_RocketLauncherReload1 = 115,
    tex_RocketsPickup = 116,
    tex_Rocket_1 = 117,
    tex_Rocket_2 = 118,
    tex_Rocket_3 = 119,
    tex_Rocket_4 = 120,
    tex_Rocket_5 = 121,
    tex_rockwall = 122,
    tex_ShotgunPickup = 123,
    tex_ShotgunReload1 = 124,
    tex_ShotgunShellsPickup = 125,
    tex_SHTFA0 = 126,
    tex_SHTFB0 = 127,
    tex_SHTFC0 = 128,
    tex_SHTFD0 = 129,
    tex_SHTFE0 = 130,
    tex_skybox = 131,
    tex_smiley = 132,
    tex_SwitchADown = 133,
    tex_SwitchAUp = 134,
    tex_SwitchDoorA = 135,
    tex_TestPickup = 136,
    tex_topBarBg = 137,
    tex_wallTileOverlay = 138,
    tex_wall_001 = 139,
    tex_wall_002 = 140,
    tex_wall_003 = 141,
    tex_wall_004 = 142,
    tex_wall_005 = 143,
    tex_wall_006 = 144,
    tex_COUNT = 145
};

enum SfxInfoId
{
    sfx_None = -1,
    sfx_Crit = 0,
    sfx_DoorClose = 1,
    sfx_DoorOpen = 2,
    sfx_Explosion = 3,
    sfx_KnifeAttack = 4,
    sfx_PickupClick = 5,
    sfx_PistolReload = 6,
    sfx_PistolShot = 7,
    sfx_PushWallOpen = 8,
    sfx_RocketLauncherReload = 9,
    sfx_RocketLauncherShot = 10,
    sfx_ShotgunCock = 11,
    sfx_ShotgunReload = 12,
    sfx_shotgunShot1 = 13,
    sfx_SwitchFlip = 14,
    sfx_testMobDie = 15,
    sfx_testMobPain = 16,
    sfx_COUNT = 17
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
    mrk_Cultist = 2,
    mrk_Barrel = 3,
    mrk_ShotgunPickup = 4,
    mrk_RocketLauncherPickup = 5,
    mrk_PistolBulletsPickup = 6,
    mrk_ShotgunShellsPickup = 7,
    mrk_RocketsPickup = 8,
    mrk_MedkitPickup = 9,
    mrk_RedKeyPickup = 10,
    mrk_COUNT = 11,
    mrk_NONE = -1,
};

enum SpriteInfoId
{
    spr_TestSprite = 0,
    spr_Cultist = 1,
    spr_Barrel = 2,
    spr_Knife = 3,
    spr_Grenade = 4,
    spr_Pistol = 5,
    spr_Shotgun = 6,
    spr_RocketLauncher = 7,
    spr_Puff = 8,
    spr_Blood = 9,
    spr_Bomb = 10,
    spr_GrenadeProj = 11,
    spr_Rocket = 12,
    spr_Explosion = 13,
    spr_ShotgunPickup = 14,
    spr_RocketLauncherPickup = 15,
    spr_PistolBulletsPickup = 16,
    spr_ShotgunShellsPickup = 17,
    spr_RocketsPickup = 18,
    spr_MedkitPickup = 19,
    spr_RedKeyPickup = 20,
    spr_COUNT = 21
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
    seq_Cultist1 = 18,
    seq_KnifeAttack1 = 19,
    seq_KnifeAttack2 = 20,
    seq_KnifeAttack3 = 21,
    seq_KnifeAttack4 = 22,
    seq_KnifeAttack5 = 23,
    seq_KnifeAttack6 = 24,
    seq_KnifeAttack7 = 25,
    seq_GrenadeHold = 26,
    seq_GrenadeAttack1 = 27,
    seq_GrenadeAttack2 = 28,
    seq_GrenadeAttack3 = 29,
    seq_GrenadeAttack4 = 30,
    seq_PistolReady = 31,
    seq_PistolRaise = 32,
    seq_PistolLower = 33,
    seq_PistolShoot1 = 34,
    seq_PistolShoot2 = 35,
    seq_PistolShoot3 = 36,
    seq_PistolShoot4 = 37,
    seq_PistolShoot5 = 38,
    seq_PistolReload1 = 39,
    seq_ShotgunReady = 40,
    seq_ShotgunRaise = 41,
    seq_ShotgunLower = 42,
    seq_ShotgunShoot1 = 43,
    seq_ShotgunShoot2 = 44,
    seq_ShotgunShoot3 = 45,
    seq_ShotgunShoot4 = 46,
    seq_ShotgunShoot5 = 47,
    seq_ShotgunShoot6 = 48,
    seq_ShotgunShoot7 = 49,
    seq_ShotgunReload1 = 50,
    seq_ShotgunReloadChainIf = 51,
    seq_ShotgunReloadChainEnd = 52,
    seq_RocketReady = 53,
    seq_RocketRaise = 54,
    seq_RocketLower = 55,
    seq_RocketShoot1 = 56,
    seq_RocketShoot2 = 57,
    seq_RocketReload1 = 58,
    seq_Puff1 = 59,
    seq_Puff2 = 60,
    seq_Puff3 = 61,
    seq_Puff4 = 62,
    seq_Blood1 = 63,
    seq_Blood2 = 64,
    seq_Blood3 = 65,
    seq_Explosion1 = 66,
    seq_Explosion2 = 67,
    seq_Explosion3 = 68,
    seq_Bomb1 = 69,
    seq_BombExplode1 = 70,
    seq_BombExplode2 = 71,
    seq_BombExplode3 = 72,
    seq_GrenadeProj1 = 73,
    seq_GrenadeExplode = 74,
    seq_Rocket1 = 75,
    seq_RocketExplode = 76,
    seq_ShotgunPickup1 = 77,
    seq_RocketLauncherPickup1 = 78,
    seq_PistolBulletsPickup1 = 79,
    seq_ShotgunShellsPickup1 = 80,
    seq_RocketsPickup1 = 81,
    seq_MedkitPickup1 = 82,
    seq_RedKeyPickup1 = 83,
    seq_COUNT = 84
};

enum ActorInfoId
{
    act_None = -1,
    act_Player = 0,
    act_TestMobObj = 1,
    act_Cultist = 2,
    act_Barrel = 3,
    act_Puff = 4,
    act_Blood = 5,
    act_Explosion = 6,
    act_Bomb = 7,
    act_GrenadeProj = 8,
    act_Rocket = 9,
    act_ShotgunPickup = 10,
    act_RocketLauncherPickup = 11,
    act_PistolBulletsPickup = 12,
    act_ShotgunShellsPickup = 13,
    act_RocketsPickup = 14,
    act_MedkitPickup = 15,
    act_RedKeyPickup = 16,
    act_COUNT = 17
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
}  // namespace NbInfoEnums

class CNbMap {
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

    struct Fog
    {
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

    Map& GetMap() { return m_map; }

    void StoreTileInfo(TTileInfo til, int x, int y);

    void StoreMarker(int entry, float x, float y, NbInfoEnums::MarkerInfoId infoId);

    void AddMarker(float x, float y, NbInfoEnums::MarkerInfoId infoId);

    bool WriteMapFile(const std::string& outPath) const;

    bool ReadMapFile(const std::string& path);

private:
    Map m_map;
    lwlib::Point2i m_originTilePos = {};
};
}  // namespace lwlib
