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

#include "lw_vec.h"
#include <cstddef>
#include <string>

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
    tex_cultist_die1 = 15,
    tex_cultist_die2 = 16,
    tex_cultist_die3 = 17,
    tex_cultist_die4 = 18,
    tex_cultist_fireball = 19,
    tex_cultist_pain1 = 20,
    tex_cultist_pain2 = 21,
    tex_cultist_shoot1 = 22,
    tex_cultist_shoot2 = 23,
    tex_cultist_shoot3 = 24,
    tex_cultist_shoot4 = 25,
    tex_cultist_w1_1 = 26,
    tex_cultist_w1_2 = 27,
    tex_cultist_w1_3 = 28,
    tex_cultist_w1_4 = 29,
    tex_cultist_w1_5 = 30,
    tex_cultist_w2_1 = 31,
    tex_cultist_w2_2 = 32,
    tex_cultist_w2_3 = 33,
    tex_cultist_w2_4 = 34,
    tex_cultist_w2_5 = 35,
    tex_cultist_w3_1 = 36,
    tex_cultist_w3_2 = 37,
    tex_cultist_w3_3 = 38,
    tex_cultist_w3_4 = 39,
    tex_cultist_w3_5 = 40,
    tex_cultist_w4_1 = 41,
    tex_cultist_w4_2 = 42,
    tex_cultist_w4_3 = 43,
    tex_cultist_w4_4 = 44,
    tex_cultist_w4_5 = 45,
    tex_DialogBox = 46,
    tex_Door = 47,
    tex_doorTileOverlay = 48,
    tex_Exit1 = 49,
    tex_Explosion1 = 50,
    tex_Explosion2 = 51,
    tex_Explosion3 = 52,
    tex_extTileOverlay = 53,
    tex_Fence = 54,
    tex_filenameBg = 55,
    tex_floorTileOverlay = 56,
    tex_floortiles_rocky = 57,
    tex_floor_001 = 58,
    tex_floor_002 = 59,
    tex_floor_003 = 60,
    tex_floor_004 = 61,
    tex_floor_005 = 62,
    tex_floor_006 = 63,
    tex_floor_007 = 64,
    tex_font = 65,
    tex_foobar = 66,
    tex_Grenade1 = 67,
    tex_Grenade2 = 68,
    tex_Grenade3 = 69,
    tex_GrenadeProj = 70,
    tex_HalfGlassE = 71,
    tex_HalfGlassN = 72,
    tex_HalfGlassS = 73,
    tex_HalfGlassW = 74,
    tex_hdsky = 75,
    tex_hdsky2 = 76,
    tex_intTileOverlay = 77,
    tex_KeyDoorRed = 78,
    tex_Knife1 = 79,
    tex_Knife2 = 80,
    tex_Knife3 = 81,
    tex_Knife4 = 82,
    tex_Knife5 = 83,
    tex_MapDoorEW = 84,
    tex_MapDoorNS = 85,
    tex_MapNoWall = 86,
    tex_mapObjectSelectMarker = 87,
    tex_mapOverlayDoorEW = 88,
    tex_mapOverlayDoorNS = 89,
    tex_mapOverlayThinWallEW = 90,
    tex_mapOverlayThinWallNS = 91,
    tex_MapPlayerE = 92,
    tex_MapPlayerN = 93,
    tex_MapPlayerNE = 94,
    tex_MapPlayerNW = 95,
    tex_MapPlayerS = 96,
    tex_MapPlayerSE = 97,
    tex_MapPlayerSW = 98,
    tex_MapPlayerW = 99,
    tex_MapWall = 100,
    tex_MedkitPickup = 101,
    tex_MiniMapFrame = 102,
    tex_white = 103,
    tex_bitmap = 104,
    tex_NL2SKY01 = 105,
    tex_Pistol1 = 106,
    tex_Pistol2 = 107,
    tex_Pistol3 = 108,
    tex_Pistol4 = 109,
    tex_Pistol5 = 110,
    tex_PistolBulletsPickup = 111,
    tex_PistolReload1 = 112,
    tex_PlayerMapFrame = 113,
    tex_PlayerSpawnPoint = 114,
    tex_PLTSKY01 = 115,
    tex_Puff1 = 116,
    tex_Puff2 = 117,
    tex_Puff3 = 118,
    tex_Puff4 = 119,
    tex_PURPLSKY = 120,
    tex_pushWallTileOverlay = 121,
    tex_RedKeyPickup = 122,
    tex_revolver1 = 123,
    tex_revolver2 = 124,
    tex_revolver3 = 125,
    tex_revolver4 = 126,
    tex_revolver5 = 127,
    tex_rguard_die1 = 128,
    tex_rguard_die2 = 129,
    tex_rguard_die3 = 130,
    tex_rguard_die4 = 131,
    tex_rguard_pain1 = 132,
    tex_rguard_pain2 = 133,
    tex_rguard_shoot1 = 134,
    tex_rguard_shoot2 = 135,
    tex_rguard_shoot3 = 136,
    tex_rguard_w1_1 = 137,
    tex_rguard_w1_2 = 138,
    tex_rguard_w1_3 = 139,
    tex_rguard_w1_4 = 140,
    tex_rguard_w1_5 = 141,
    tex_rguard_w1_6 = 142,
    tex_rguard_w1_7 = 143,
    tex_rguard_w1_8 = 144,
    tex_rguard_w2_1 = 145,
    tex_rguard_w2_2 = 146,
    tex_rguard_w2_3 = 147,
    tex_rguard_w2_4 = 148,
    tex_rguard_w2_5 = 149,
    tex_rguard_w2_6 = 150,
    tex_rguard_w2_7 = 151,
    tex_rguard_w2_8 = 152,
    tex_rguard_w3_1 = 153,
    tex_rguard_w3_2 = 154,
    tex_rguard_w3_3 = 155,
    tex_rguard_w3_4 = 156,
    tex_rguard_w3_5 = 157,
    tex_rguard_w3_7 = 158,
    tex_rguard_w4_1 = 159,
    tex_rguard_w4_2 = 160,
    tex_rguard_w4_3 = 161,
    tex_rguard_w4_4 = 162,
    tex_rguard_w4_5 = 163,
    tex_rguard_w4_6 = 164,
    tex_rguard_w4_7 = 165,
    tex_rguard_w4_8 = 166,
    tex_rightBarBg = 167,
    tex_RocketLauncher1 = 168,
    tex_RocketLauncher2 = 169,
    tex_RocketLauncher3 = 170,
    tex_RocketLauncherPickup = 171,
    tex_RocketLauncherReload1 = 172,
    tex_RocketsPickup = 173,
    tex_Rocket_1 = 174,
    tex_Rocket_2 = 175,
    tex_Rocket_3 = 176,
    tex_Rocket_4 = 177,
    tex_Rocket_5 = 178,
    tex_rockwall = 179,
    tex_ShotgunPickup = 180,
    tex_ShotgunReload1 = 181,
    tex_ShotgunShellsPickup = 182,
    tex_SHTFA0 = 183,
    tex_SHTFB0 = 184,
    tex_SHTFC0 = 185,
    tex_SHTFD0 = 186,
    tex_SHTFE0 = 187,
    tex_skybox = 188,
    tex_Smg1 = 189,
    tex_Smg2 = 190,
    tex_Smg3 = 191,
    tex_Smg4 = 192,
    tex_Smg5 = 193,
    tex_SmgBulletsPickup = 194,
    tex_SmgPickup = 195,
    tex_smiley = 196,
    tex_Soldier_die1_0deg = 197,
    tex_Soldier_die1_135deg = 198,
    tex_Soldier_die1_180deg = 199,
    tex_Soldier_die1_45deg = 200,
    tex_Soldier_die1_90deg = 201,
    tex_Soldier_die2_0deg = 202,
    tex_Soldier_die2_135deg = 203,
    tex_Soldier_die2_180deg = 204,
    tex_Soldier_die2_45deg = 205,
    tex_Soldier_die2_90deg = 206,
    tex_Soldier_die3_0deg = 207,
    tex_Soldier_die3_135deg = 208,
    tex_Soldier_die3_180deg = 209,
    tex_Soldier_die3_45deg = 210,
    tex_Soldier_die3_90deg = 211,
    tex_Soldier_die4_0deg = 212,
    tex_Soldier_die4_135deg = 213,
    tex_Soldier_die4_180deg = 214,
    tex_Soldier_die4_45deg = 215,
    tex_Soldier_die4_90deg = 216,
    tex_Soldier_Pain1_0deg = 217,
    tex_Soldier_Pain1_135deg = 218,
    tex_Soldier_Pain1_180deg = 219,
    tex_Soldier_Pain1_45deg = 220,
    tex_Soldier_Pain1_90deg = 221,
    tex_Soldier_Pain2_0deg = 222,
    tex_Soldier_Pain2_135deg = 223,
    tex_Soldier_Pain2_180deg = 224,
    tex_Soldier_Pain2_45deg = 225,
    tex_Soldier_Pain2_90deg = 226,
    tex_Soldier_shoot1_0deg = 227,
    tex_Soldier_shoot1_135deg = 228,
    tex_Soldier_shoot1_180deg = 229,
    tex_Soldier_shoot1_45deg = 230,
    tex_Soldier_shoot1_90deg = 231,
    tex_Soldier_shoot2_0deg = 232,
    tex_Soldier_shoot2_135deg = 233,
    tex_Soldier_shoot2_180deg = 234,
    tex_Soldier_shoot2_45deg = 235,
    tex_Soldier_shoot2_90deg = 236,
    tex_Soldier_shoot3_0deg = 237,
    tex_Soldier_shoot3_135deg = 238,
    tex_Soldier_shoot3_180deg = 239,
    tex_Soldier_shoot3_45deg = 240,
    tex_Soldier_shoot3_90deg = 241,
    tex_Soldier_w1_0deg = 242,
    tex_Soldier_w1_135deg = 243,
    tex_Soldier_w1_180deg = 244,
    tex_Soldier_w1_45deg = 245,
    tex_Soldier_w1_90deg = 246,
    tex_Soldier_w2_0deg = 247,
    tex_Soldier_w2_135deg = 248,
    tex_Soldier_w2_180deg = 249,
    tex_Soldier_w2_45deg = 250,
    tex_Soldier_w2_90deg = 251,
    tex_Soldier_w3_0deg = 252,
    tex_Soldier_w3_135deg = 253,
    tex_Soldier_w3_180deg = 254,
    tex_Soldier_w3_45deg = 255,
    tex_Soldier_w3_90deg = 256,
    tex_Soldier_w4_0deg = 257,
    tex_Soldier_w4_135deg = 258,
    tex_Soldier_w4_180deg = 259,
    tex_Soldier_w4_45deg = 260,
    tex_Soldier_w4_90deg = 261,
    tex_SpaceCeilingDark = 262,
    tex_SpaceCeilingLight = 263,
    tex_SpaceComputerOff = 264,
    tex_SpaceComputerOn = 265,
    tex_SpaceDoor = 266,
    tex_SpaceDoorframe = 267,
    tex_SpaceFloor1 = 268,
    tex_SpaceSwitchDown = 269,
    tex_SpaceSwitchUp = 270,
    tex_SpaceWall = 271,
    tex_SpaceWindow = 272,
    tex_SpaceWindowBars = 273,
    tex_SpaceWindowBars2 = 274,
    tex_SpaceWindowBig = 275,
    tex_SpaceWindowBig2 = 276,
    tex_StarrySky = 277,
    tex_SwitchADown = 278,
    tex_SwitchAUp = 279,
    tex_SwitchDoorA = 280,
    tex_SwitchDoorB = 281,
    tex_TestPickup = 282,
    tex_TestSky = 283,
    tex_topBarBg = 284,
    tex_Transparent = 285,
    tex_wallTileOverlay = 286,
    tex_wall_001 = 287,
    tex_wall_002 = 288,
    tex_wall_003 = 289,
    tex_wall_004 = 290,
    tex_wall_005 = 291,
    tex_wall_006 = 292,
    tex_Window = 293,
    tex_WindowCeilingE = 294,
    tex_WindowCeilingN = 295,
    tex_WindowCeilingS = 296,
    tex_WindowCeilingW = 297,
    tex_WindowFloorE = 298,
    tex_WindowFloorN = 299,
    tex_WindowFloorS = 300,
    tex_WindowFloorW = 301,
    tex_COUNT = 302
};

enum SfxInfoId
{
    sfx_None = -1,
    sfx_Crit = 0,
    sfx_CultistFireballShot = 1,
    sfx_DialogReveal = 2,
    sfx_DoorClose = 3,
    sfx_DoorOpen = 4,
    sfx_Explosion = 5,
    sfx_KeyStroke1 = 6,
    sfx_KeyStroke2 = 7,
    sfx_KeyStroke3 = 8,
    sfx_KnifeAttack = 9,
    sfx_PickupClick = 10,
    sfx_PistolReload = 11,
    sfx_PistolShot = 12,
    sfx_PushWallOpen = 13,
    sfx_RocketLauncherReload = 14,
    sfx_RocketLauncherShot = 15,
    sfx_ShotgunCock = 16,
    sfx_ShotgunReload = 17,
    sfx_shotgunShot1 = 18,
    sfx_SmgShotFirst = 19,
    sfx_SmgShotFirst2 = 20,
    sfx_SmgShotRepeat = 21,
    sfx_SmgShotRepeat2 = 22,
    sfx_SmgShotTail = 23,
    sfx_SmgShotTail2 = 24,
    sfx_SwitchFlip = 25,
    sfx_testMobDie = 26,
    sfx_testMobPain = 27,
    sfx_COUNT = 28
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
    til_DoorTileNS = 3,
    til_DoorTileEW = 4,
    til_KeyDoorRedNS = 5,
    til_KeyDoorRedEW = 6,
    til_WallTile1 = 7,
    til_WallTile2 = 8,
    til_WallTile3 = 9,
    til_WallTile4 = 10,
    til_WallTile5 = 11,
    til_WallTile6 = 12,
    til_PushWallTile = 13,
    til_FenceTileNS = 14,
    til_FenceTileEW = 15,
    til_BarDoorTileNS = 16,
    til_BarDoorTileEW = 17,
    til_BarDoorTileExtNS = 18,
    til_BarDoorTileExtEW = 19,
    til_SwitchA = 20,
    til_SwitchDoorANSExt = 21,
    til_SwitchDoorAEWExt = 22,
    til_SwitchDoorANSInt = 23,
    til_SwitchDoorAEWInt = 24,
    til_Exit1 = 25,
    til_WindowTileN = 26,
    til_WindowTileS = 27,
    til_WindowTileE = 28,
    til_WindowTileW = 29,
    til_SpaceWall = 30,
    til_SpaceDoorNS = 31,
    til_SpaceDoorEW = 32,
    til_SpaceFloor = 33,
    til_SpaceWindowTileN = 34,
    til_SpaceWindowTileS = 35,
    til_SpaceWindowTileE = 36,
    til_SpaceWindowTileW = 37,
    til_Void = 38,
    til_SpaceComputerOn = 39,
    til_SpaceWindowBigTileN = 40,
    til_SpaceWindowBigTileS = 41,
    til_SpaceWindowBigTileE = 42,
    til_SpaceWindowBigTileW = 43,
    til_SpaceFloorDark = 44,
    til_SpaceFloorLight = 45,
    til_SpaceFloorGlass = 46,
    til_SwitchDoorBNSInt = 47,
    til_SwitchDoorBEWInt = 48,
    til_COUNT = 49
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
    mrk_Soldier = 3,
    mrk_Barrel = 4,
    mrk_SmgPickup = 5,
    mrk_ShotgunPickup = 6,
    mrk_RocketLauncherPickup = 7,
    mrk_PistolBulletsPickup = 8,
    mrk_SmgBulletsPickup = 9,
    mrk_ShotgunShellsPickup = 10,
    mrk_RocketsPickup = 11,
    mrk_MedkitPickup = 12,
    mrk_RedKeyPickup = 13,
    mrk_CultistTalker = 14,
    mrk_DeadSoldier = 15,
    mrk_BlasterPickup = 16,
    mrk_BlasterCellsPickup = 17,
    mrk_COUNT = 18,
    mrk_NONE = -1
};

enum SpriteInfoId
{
    spr_TestSprite = 0,
    spr_Cultist = 1,
    spr_Soldier = 2,
    spr_Barrel = 3,
    spr_Knife = 4,
    spr_Grenade = 5,
    spr_Pistol = 6,
    spr_Smg = 7,
    spr_Revolver = 8,
    spr_Shotgun = 9,
    spr_RocketLauncher = 10,
    spr_Puff = 11,
    spr_Blood = 12,
    spr_Bomb = 13,
    spr_GrenadeProj = 14,
    spr_Rocket = 15,
    spr_CultistFireball = 16,
    spr_Explosion = 17,
    spr_SmgPickup = 18,
    spr_ShotgunPickup = 19,
    spr_RocketLauncherPickup = 20,
    spr_PistolBulletsPickup = 21,
    spr_SmgBulletsPickup = 22,
    spr_ShotgunShellsPickup = 23,
    spr_RocketsPickup = 24,
    spr_MedkitPickup = 25,
    spr_RedKeyPickup = 26,
    spr_COUNT = 27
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
    seq_CultistIdle = 18,
    seq_CultistSee1 = 19,
    seq_CultistSee2 = 20,
    seq_CultistSee3 = 21,
    seq_CultistSee4 = 22,
    seq_CultistShoot1 = 23,
    seq_CultistShoot2 = 24,
    seq_CultistShoot3 = 25,
    seq_CultistShoot4 = 26,
    seq_CultistShoot5 = 27,
    seq_CultistPain1 = 28,
    seq_CultistPain2 = 29,
    seq_CultistDie1 = 30,
    seq_CultistDie2 = 31,
    seq_CultistDie3 = 32,
    seq_CultistDie4 = 33,
    seq_SoldierIdle = 34,
    seq_SoldierSee1 = 35,
    seq_SoldierSee2 = 36,
    seq_SoldierSee3 = 37,
    seq_SoldierSee4 = 38,
    seq_SoldierShoot1 = 39,
    seq_SoldierShoot2 = 40,
    seq_SoldierShoot3 = 41,
    seq_SoldierShoot4 = 42,
    seq_SoldierShoot5 = 43,
    seq_SoldierPain1 = 44,
    seq_SoldierPain2 = 45,
    seq_SoldierDie1 = 46,
    seq_SoldierDie2 = 47,
    seq_SoldierDie3 = 48,
    seq_SoldierDie4 = 49,
    seq_KnifeAttack1 = 50,
    seq_KnifeAttack2 = 51,
    seq_KnifeAttack3 = 52,
    seq_KnifeAttack4 = 53,
    seq_KnifeAttack5 = 54,
    seq_KnifeAttack6 = 55,
    seq_KnifeAttack7 = 56,
    seq_GrenadeHold = 57,
    seq_GrenadeAttack1 = 58,
    seq_GrenadeAttack2 = 59,
    seq_GrenadeAttack3 = 60,
    seq_GrenadeAttack4 = 61,
    seq_PistolReady = 62,
    seq_PistolRaise = 63,
    seq_PistolLower = 64,
    seq_PistolShoot1 = 65,
    seq_PistolShoot2 = 66,
    seq_PistolShoot3 = 67,
    seq_PistolShoot4 = 68,
    seq_PistolShoot5 = 69,
    seq_PistolReload1 = 70,
    seq_SmgReady = 71,
    seq_SmgRaise = 72,
    seq_SmgLower = 73,
    seq_SmgShoot1 = 74,
    seq_SmgShoot2 = 75,
    seq_SmgShoot3 = 76,
    seq_SmgShoot4 = 77,
    seq_SmgShoot5 = 78,
    seq_SmgReload1 = 79,
    seq_ShotgunReady = 80,
    seq_ShotgunRaise = 81,
    seq_ShotgunLower = 82,
    seq_ShotgunShoot1 = 83,
    seq_ShotgunShoot2 = 84,
    seq_ShotgunShoot3 = 85,
    seq_ShotgunShoot4 = 86,
    seq_ShotgunShoot5 = 87,
    seq_ShotgunShoot6 = 88,
    seq_ShotgunShoot7 = 89,
    seq_ShotgunReload1 = 90,
    seq_ShotgunReloadChainIf = 91,
    seq_ShotgunReloadChainEnd = 92,
    seq_RocketReady = 93,
    seq_RocketRaise = 94,
    seq_RocketLower = 95,
    seq_RocketShoot1 = 96,
    seq_RocketShoot2 = 97,
    seq_RocketReload1 = 98,
    seq_Puff1 = 99,
    seq_Puff2 = 100,
    seq_Puff3 = 101,
    seq_Puff4 = 102,
    seq_Blood1 = 103,
    seq_Blood2 = 104,
    seq_Blood3 = 105,
    seq_Explosion1 = 106,
    seq_Explosion2 = 107,
    seq_Explosion3 = 108,
    seq_Bomb1 = 109,
    seq_BombExplode1 = 110,
    seq_BombExplode2 = 111,
    seq_BombExplode3 = 112,
    seq_GrenadeProj1 = 113,
    seq_GrenadeExplode = 114,
    seq_Rocket1 = 115,
    seq_RocketExplode = 116,
    seq_CultistFireball1 = 117,
    seq_CultistFireballExplode1 = 118,
    seq_CultistFireballExplode2 = 119,
    seq_CultistFireballExplode3 = 120,
    seq_SmgPickup1 = 121,
    seq_ShotgunPickup1 = 122,
    seq_RocketLauncherPickup1 = 123,
    seq_PistolBulletsPickup1 = 124,
    seq_SmgBulletsPickup1 = 125,
    seq_ShotgunShellsPickup1 = 126,
    seq_RocketsPickup1 = 127,
    seq_MedkitPickup1 = 128,
    seq_RedKeyPickup1 = 129,
    seq_CultistTalkerIdle = 130,
    seq_COUNT = 131
};

enum ActorInfoId
{
    act_None = -1,
    act_Player = 0,
    act_TestMobObj = 1,
    act_Cultist = 2,
    act_Soldier = 3,
    act_Barrel = 4,
    act_Puff = 5,
    act_Blood = 6,
    act_Explosion = 7,
    act_Bomb = 8,
    act_GrenadeProj = 9,
    act_Rocket = 10,
    act_CultistFireball = 11,
    act_SmgPickup = 12,
    act_ShotgunPickup = 13,
    act_RocketLauncherPickup = 14,
    act_PistolBulletsPickup = 15,
    act_SmgBulletsPickup = 16,
    act_ShotgunShellsPickup = 17,
    act_RocketsPickup = 18,
    act_MedkitPickup = 19,
    act_RedKeyPickup = 20,
    act_CultistTalker = 21,
    act_DeadSoldier = 22,
    act_COUNT = 23
};

enum AmoInfoId
{
    amo_None = -1,
    amo_Pistol = 0,
    amo_Smg = 1,
    amo_Shotgun = 2,
    amo_Rocket = 3,
    amo_COUNT = 4
};

enum WepInfoId
{
    wep_None = -1,
    wep_Pistol = 0,
    wep_Shotgun = 1,
    wep_RocketLauncher = 2,
    wep_Smg = 3,
    wep_COUNT = 4
};

enum PickupType
{
    pup_None = -1,
    pup_TestPickup = 0,
    pup_Smg = 1,
    pup_Shotgun = 2,
    pup_RocketLauncher = 3,
    pup_PistolBullets = 4,
    pup_SmgBullets = 5,
    pup_ShotgunShells = 6,
    pup_Rockets = 7,
    pup_Medkit = 8,
    pup_RedKey = 9,
    pup_COUNT = 10
};

enum DialogInfoId
{
    dlg_None = -1,
    dlg_CultistTalker1 = 0,
    dlg_CultistTalker2 = 1,
    dlg_CultistTalker3 = 2,
    dlg_CultistTalker4 = 3,
    dlg_COUNT = 4
};

enum SpawnFlags {
  spf_None   = 0,
  spf_Easy   = 1 << 0,
  spf_Medium = 1 << 1,
  spf_Hard   = 1 << 2,
  // 3..8 reserved
  spf_Deaf   = 1 << 9,
};

enum SpawnDir {
    spd_E  = 0,
    spd_NE = 1,
    spd_N  = 2,
    spd_NW = 3,
    spd_W  = 4,
    spd_SW = 5,
    spd_S  = 6,
    spd_SE = 7,
};
} // namespace NbInfoEnums

class CNbMap
{
  public:
    using TTileInfo = NbInfoEnums::TileInfoId;
    using TTextureInfoId = NbInfoEnums::TextureInfoId;

    static constexpr auto MAP_WIDTH = 256;
    static constexpr auto MAP_HEIGHT = 256;
    static constexpr auto MAX_MARKER = 256;

    struct Marker
    {
        float x;
        float y;
        char infoId;
        uint32_t spawnFlags;
        char spawnDir;
    };

    struct Fog
    {
        uint32_t color;
        float strength;
    };

    struct MapOptions
    {
        Fog globalFog;
        TTextureInfoId skyboxTexId;
    };

    struct Map
    {
        char tile[MAP_WIDTH * MAP_HEIGHT];

        size_t markerCount;
        Marker marker[MAX_MARKER];
        char exitName1[128];
        char exitName2[128];
        MapOptions options;
    };

    explicit CNbMap(lwlib::Point2i originTilePos);

    Map &GetMap() { return m_map; }

    void StoreTileInfo(TTileInfo til, int x, int y);

    Marker &StoreMarker(int entry, float x, float y, NbInfoEnums::MarkerInfoId infoId);

    Marker &AddMarker(float x, float y, NbInfoEnums::MarkerInfoId infoId);

    bool WriteMapFile(const std::string &outPath) const;

    bool ReadMapFile(const std::string &path);

  private:
    Map m_map;
    lwlib::Point2i m_originTilePos = {};
};
} // namespace lwlib
