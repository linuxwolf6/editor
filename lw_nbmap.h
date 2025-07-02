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
    tex_Blaster1 = 2,
    tex_Blaster2 = 3,
    tex_Blaster3 = 4,
    tex_BlasterCellsPickup = 5,
    tex_BlasterPickup = 6,
    tex_Blood1 = 7,
    tex_Blood2 = 8,
    tex_Blood3 = 9,
    tex_BlueSky = 10,
    tex_Boards = 11,
    tex_Bomb1 = 12,
    tex_bos_mountaingreen = 13,
    tex_CTYSKY03 = 14,
    tex_cultist_1_1 = 15,
    tex_cultist_1_2 = 16,
    tex_cultist_1_3 = 17,
    tex_cultist_1_4 = 18,
    tex_cultist_1_5 = 19,
    tex_cultist_die1 = 20,
    tex_cultist_die2 = 21,
    tex_cultist_die3 = 22,
    tex_cultist_die4 = 23,
    tex_cultist_fireball = 24,
    tex_cultist_pain1 = 25,
    tex_cultist_pain2 = 26,
    tex_cultist_shoot1 = 27,
    tex_cultist_shoot2 = 28,
    tex_cultist_shoot3 = 29,
    tex_cultist_shoot4 = 30,
    tex_cultist_w1_1 = 31,
    tex_cultist_w1_2 = 32,
    tex_cultist_w1_3 = 33,
    tex_cultist_w1_4 = 34,
    tex_cultist_w1_5 = 35,
    tex_cultist_w2_1 = 36,
    tex_cultist_w2_2 = 37,
    tex_cultist_w2_3 = 38,
    tex_cultist_w2_4 = 39,
    tex_cultist_w2_5 = 40,
    tex_cultist_w3_1 = 41,
    tex_cultist_w3_2 = 42,
    tex_cultist_w3_3 = 43,
    tex_cultist_w3_4 = 44,
    tex_cultist_w3_5 = 45,
    tex_cultist_w4_1 = 46,
    tex_cultist_w4_2 = 47,
    tex_cultist_w4_3 = 48,
    tex_cultist_w4_4 = 49,
    tex_cultist_w4_5 = 50,
    tex_CutSceneE1M1Start = 51,
    tex_DiaglogFullScreenBox = 52,
    tex_DialogBox = 53,
    tex_DialogFullscreenBox = 54,
    tex_Door = 55,
    tex_doorTileOverlay = 56,
    tex_Exit1 = 57,
    tex_Explosion1 = 58,
    tex_Explosion2 = 59,
    tex_Explosion3 = 60,
    tex_ExplosionSmall1 = 61,
    tex_ExplosionSmall2 = 62,
    tex_ExplosionSmall3 = 63,
    tex_extTileOverlay = 64,
    tex_Fence = 65,
    tex_filenameBg = 66,
    tex_floorTileOverlay = 67,
    tex_floortiles_rocky = 68,
    tex_floor_001 = 69,
    tex_floor_002 = 70,
    tex_floor_003 = 71,
    tex_floor_004 = 72,
    tex_floor_005 = 73,
    tex_floor_006 = 74,
    tex_floor_007 = 75,
    tex_font = 76,
    tex_font2X = 77,
    tex_foobar = 78,
    tex_Grenade1 = 79,
    tex_Grenade2 = 80,
    tex_Grenade3 = 81,
    tex_GrenadeProj = 82,
    tex_HalfGlassE = 83,
    tex_HalfGlassN = 84,
    tex_HalfGlassS = 85,
    tex_HalfGlassW = 86,
    tex_hdsky = 87,
    tex_hdsky2 = 88,
    tex_intTileOverlay = 89,
    tex_KeyDoorRed = 90,
    tex_Knife1 = 91,
    tex_Knife2 = 92,
    tex_Knife3 = 93,
    tex_Knife4 = 94,
    tex_Knife5 = 95,
    tex_MainMenuCursor = 96,
    tex_MainMenuTitle = 97,
    tex_MapDoorEW = 98,
    tex_MapDoorNS = 99,
    tex_MapNoWall = 100,
    tex_mapObjectSelectMarker = 101,
    tex_mapOverlayDoorEW = 102,
    tex_mapOverlayDoorNS = 103,
    tex_mapOverlayThinWallEW = 104,
    tex_mapOverlayThinWallNS = 105,
    tex_MapPlayerE = 106,
    tex_MapPlayerN = 107,
    tex_MapPlayerNE = 108,
    tex_MapPlayerNW = 109,
    tex_MapPlayerS = 110,
    tex_MapPlayerSE = 111,
    tex_MapPlayerSW = 112,
    tex_MapPlayerW = 113,
    tex_MapWall = 114,
    tex_MedkitPickup = 115,
    tex_MiniMapFrame = 116,
    tex_x = 117,
    tex_white = 118,
    tex_bitmap = 119,
    tex_NL2SKY01 = 120,
    tex_Pistol1 = 121,
    tex_Pistol2 = 122,
    tex_Pistol3 = 123,
    tex_Pistol4 = 124,
    tex_Pistol5 = 125,
    tex_PistolBulletsPickup = 126,
    tex_PistolReload1 = 127,
    tex_PlayerMapFrame = 128,
    tex_PlayerSpawnPoint = 129,
    tex_PLTSKY01 = 130,
    tex_Puff1 = 131,
    tex_Puff2 = 132,
    tex_Puff3 = 133,
    tex_Puff4 = 134,
    tex_Pump1 = 135,
    tex_Pump2 = 136,
    tex_Pump3 = 137,
    tex_Pump4 = 138,
    tex_Pump5 = 139,
    tex_PumpReload1 = 140,
    tex_PumpReload2 = 141,
    tex_PURPLSKY = 142,
    tex_pushWallTileOverlay = 143,
    tex_RedKeyPickup = 144,
    tex_revolver1 = 145,
    tex_revolver2 = 146,
    tex_revolver3 = 147,
    tex_revolver4 = 148,
    tex_revolver5 = 149,
    tex_rguard_die1 = 150,
    tex_rguard_die2 = 151,
    tex_rguard_die3 = 152,
    tex_rguard_die4 = 153,
    tex_rguard_pain1 = 154,
    tex_rguard_pain2 = 155,
    tex_rguard_shoot1 = 156,
    tex_rguard_shoot2 = 157,
    tex_rguard_shoot3 = 158,
    tex_rguard_w1_1 = 159,
    tex_rguard_w1_2 = 160,
    tex_rguard_w1_3 = 161,
    tex_rguard_w1_4 = 162,
    tex_rguard_w1_5 = 163,
    tex_rguard_w1_6 = 164,
    tex_rguard_w1_7 = 165,
    tex_rguard_w1_8 = 166,
    tex_rguard_w2_1 = 167,
    tex_rguard_w2_2 = 168,
    tex_rguard_w2_3 = 169,
    tex_rguard_w2_4 = 170,
    tex_rguard_w2_5 = 171,
    tex_rguard_w2_6 = 172,
    tex_rguard_w2_7 = 173,
    tex_rguard_w2_8 = 174,
    tex_rguard_w3_1 = 175,
    tex_rguard_w3_2 = 176,
    tex_rguard_w3_3 = 177,
    tex_rguard_w3_4 = 178,
    tex_rguard_w3_5 = 179,
    tex_rguard_w3_7 = 180,
    tex_rguard_w4_1 = 181,
    tex_rguard_w4_2 = 182,
    tex_rguard_w4_3 = 183,
    tex_rguard_w4_4 = 184,
    tex_rguard_w4_5 = 185,
    tex_rguard_w4_6 = 186,
    tex_rguard_w4_7 = 187,
    tex_rguard_w4_8 = 188,
    tex_rightBarBg = 189,
    tex_RocketLauncher1 = 190,
    tex_RocketLauncher2 = 191,
    tex_RocketLauncher3 = 192,
    tex_RocketLauncherPickup = 193,
    tex_RocketLauncherReload1 = 194,
    tex_RocketsPickup = 195,
    tex_Rocket_1 = 196,
    tex_Rocket_2 = 197,
    tex_Rocket_3 = 198,
    tex_Rocket_4 = 199,
    tex_Rocket_5 = 200,
    tex_rockwall = 201,
    tex_ShotgunPickup = 202,
    tex_ShotgunReload1 = 203,
    tex_ShotgunShellsPickup = 204,
    tex_SHTFA0 = 205,
    tex_SHTFB0 = 206,
    tex_SHTFC0 = 207,
    tex_SHTFD0 = 208,
    tex_SHTFE0 = 209,
    tex_skybox = 210,
    tex_Smg1 = 211,
    tex_Smg2 = 212,
    tex_Smg3 = 213,
    tex_Smg4 = 214,
    tex_Smg5 = 215,
    tex_SmgBulletsPickup = 216,
    tex_SmgPickup = 217,
    tex_smiley = 218,
    tex_Soldier_die1_0deg = 219,
    tex_Soldier_die1_135deg = 220,
    tex_Soldier_die1_180deg = 221,
    tex_Soldier_die1_45deg = 222,
    tex_Soldier_die1_90deg = 223,
    tex_Soldier_die2_0deg = 224,
    tex_Soldier_die2_135deg = 225,
    tex_Soldier_die2_180deg = 226,
    tex_Soldier_die2_45deg = 227,
    tex_Soldier_die2_90deg = 228,
    tex_Soldier_die3_0deg = 229,
    tex_Soldier_die3_135deg = 230,
    tex_Soldier_die3_180deg = 231,
    tex_Soldier_die3_45deg = 232,
    tex_Soldier_die3_90deg = 233,
    tex_Soldier_die4_0deg = 234,
    tex_Soldier_die4_135deg = 235,
    tex_Soldier_die4_180deg = 236,
    tex_Soldier_die4_45deg = 237,
    tex_Soldier_die4_90deg = 238,
    tex_Soldier_Pain1_0deg = 239,
    tex_Soldier_Pain1_135deg = 240,
    tex_Soldier_Pain1_180deg = 241,
    tex_Soldier_Pain1_45deg = 242,
    tex_Soldier_Pain1_90deg = 243,
    tex_Soldier_Pain2_0deg = 244,
    tex_Soldier_Pain2_135deg = 245,
    tex_Soldier_Pain2_180deg = 246,
    tex_Soldier_Pain2_45deg = 247,
    tex_Soldier_Pain2_90deg = 248,
    tex_Soldier_shoot1_0deg = 249,
    tex_Soldier_shoot1_135deg = 250,
    tex_Soldier_shoot1_180deg = 251,
    tex_Soldier_shoot1_45deg = 252,
    tex_Soldier_shoot1_90deg = 253,
    tex_Soldier_shoot2_0deg = 254,
    tex_Soldier_shoot2_135deg = 255,
    tex_Soldier_shoot2_180deg = 256,
    tex_Soldier_shoot2_45deg = 257,
    tex_Soldier_shoot2_90deg = 258,
    tex_Soldier_shoot3_0deg = 259,
    tex_Soldier_shoot3_135deg = 260,
    tex_Soldier_shoot3_180deg = 261,
    tex_Soldier_shoot3_45deg = 262,
    tex_Soldier_shoot3_90deg = 263,
    tex_Soldier_w1_0deg = 264,
    tex_Soldier_w1_135deg = 265,
    tex_Soldier_w1_180deg = 266,
    tex_Soldier_w1_45deg = 267,
    tex_Soldier_w1_90deg = 268,
    tex_Soldier_w2_0deg = 269,
    tex_Soldier_w2_135deg = 270,
    tex_Soldier_w2_180deg = 271,
    tex_Soldier_w2_45deg = 272,
    tex_Soldier_w2_90deg = 273,
    tex_Soldier_w3_0deg = 274,
    tex_Soldier_w3_135deg = 275,
    tex_Soldier_w3_180deg = 276,
    tex_Soldier_w3_45deg = 277,
    tex_Soldier_w3_90deg = 278,
    tex_Soldier_w4_0deg = 279,
    tex_Soldier_w4_135deg = 280,
    tex_Soldier_w4_180deg = 281,
    tex_Soldier_w4_45deg = 282,
    tex_Soldier_w4_90deg = 283,
    tex_SpaceCeilingDark = 284,
    tex_SpaceCeilingLight = 285,
    tex_SpaceComputerOff = 286,
    tex_SpaceComputerOn = 287,
    tex_SpaceDoor = 288,
    tex_SpaceDoorframe = 289,
    tex_SpaceFloor1 = 290,
    tex_SpaceSwitchDown = 291,
    tex_SpaceSwitchUp = 292,
    tex_SpaceWall = 293,
    tex_SpaceWindow = 294,
    tex_SpaceWindowBars = 295,
    tex_SpaceWindowBars2 = 296,
    tex_SpaceWindowBig = 297,
    tex_SpaceWindowBig2 = 298,
    tex_StarrySky = 299,
    tex_SwitchADown = 300,
    tex_SwitchAUp = 301,
    tex_SwitchDoorA = 302,
    tex_SwitchDoorB = 303,
    tex_TestPickup = 304,
    tex_TestSky = 305,
    tex_topBarBg = 306,
    tex_Transparent = 307,
    tex_Uzi1 = 308,
    tex_Uzi2 = 309,
    tex_Uzi3 = 310,
    tex_UziReload1 = 311,
    tex_UziReload2 = 312,
    tex_UziReload3 = 313,
    tex_wallTileOverlay = 314,
    tex_wall_001 = 315,
    tex_wall_002 = 316,
    tex_wall_003 = 317,
    tex_wall_004 = 318,
    tex_wall_005 = 319,
    tex_wall_006 = 320,
    tex_Window = 321,
    tex_WindowCeilingE = 322,
    tex_WindowCeilingN = 323,
    tex_WindowCeilingS = 324,
    tex_WindowCeilingW = 325,
    tex_WindowFloorE = 326,
    tex_WindowFloorN = 327,
    tex_WindowFloorS = 328,
    tex_WindowFloorW = 329,
    tex_COUNT = 330
};

enum SfxInfoId
{
    sfx_None = -1,
    sfx_BlasterReload = 0,
    sfx_BlasterShot = 1,
    sfx_Crit = 2,
    sfx_CultistFireballShot = 3,
    sfx_DialogReveal = 4,
    sfx_DoorClose = 5,
    sfx_DoorOpen = 6,
    sfx_Explosion = 7,
    sfx_KeyStroke1 = 8,
    sfx_KeyStroke2 = 9,
    sfx_KeyStroke3 = 10,
    sfx_KnifeAttack = 11,
    sfx_PickupClick = 12,
    sfx_PistolReload = 13,
    sfx_PistolShot = 14,
    sfx_PushWallOpen = 15,
    sfx_RocketLauncherReload = 16,
    sfx_RocketLauncherShot = 17,
    sfx_ShotgunCock = 18,
    sfx_ShotgunReload = 19,
    sfx_shotgunShot1 = 20,
    sfx_SmgShotFirst = 21,
    sfx_SmgShotFirst2 = 22,
    sfx_SmgShotRepeat = 23,
    sfx_SmgShotRepeat2 = 24,
    sfx_SmgShotTail = 25,
    sfx_SmgShotTail2 = 26,
    sfx_SwitchFlip = 27,
    sfx_testMobDie = 28,
    sfx_testMobPain = 29,
    sfx_UziReload = 30,
    sfx_COUNT = 31
};

enum TileType
{
    tlt_Floor = 0,
    tlt_Wall = 1,
    tlt_ThinWall = 2,
    tlt_COUNT = 3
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
    mrk_NONE = -1,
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
    spr_Blaster = 11,
    spr_Puff = 12,
    spr_Blood = 13,
    spr_Bomb = 14,
    spr_GrenadeProj = 15,
    spr_Rocket = 16,
    spr_CultistFireball = 17,
    spr_Explosion = 18,
    spr_ExplosionSmall = 19,
    spr_SmgPickup = 20,
    spr_ShotgunPickup = 21,
    spr_RocketLauncherPickup = 22,
    spr_BlasterPickup = 23,
    spr_PistolBulletsPickup = 24,
    spr_SmgBulletsPickup = 25,
    spr_ShotgunShellsPickup = 26,
    spr_RocketsPickup = 27,
    spr_BlasterCellsPickup = 28,
    spr_MedkitPickup = 29,
    spr_RedKeyPickup = 30,
    spr_Transparent = 31,
    spr_COUNT = 32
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
    seq_SmgReload2 = 80,
    seq_SmgReload3 = 81,
    seq_ShotgunReady = 82,
    seq_ShotgunRaise = 83,
    seq_ShotgunLower = 84,
    seq_ShotgunShoot1 = 85,
    seq_ShotgunShoot2 = 86,
    seq_ShotgunShoot3 = 87,
    seq_ShotgunShoot4 = 88,
    seq_ShotgunShoot5 = 89,
    seq_ShotgunShoot6 = 90,
    seq_ShotgunShoot7 = 91,
    seq_ShotgunReload1 = 92,
    seq_ShotgunReload2 = 93,
    seq_ShotgunReloadChainIf = 94,
    seq_ShotgunReloadChainEnd = 95,
    seq_RocketReady = 96,
    seq_RocketRaise = 97,
    seq_RocketLower = 98,
    seq_RocketShoot1 = 99,
    seq_RocketShoot2 = 100,
    seq_RocketReload1 = 101,
    seq_BlasterReady = 102,
    seq_BlasterRaise = 103,
    seq_BlasterLower = 104,
    seq_BlasterShoot1 = 105,
    seq_BlasterShoot2 = 106,
    seq_BlasterShoot3 = 107,
    seq_BlasterShoot4 = 108,
    seq_BlasterShoot5 = 109,
    seq_BlasterReload1 = 110,
    seq_Puff1 = 111,
    seq_Puff2 = 112,
    seq_Puff3 = 113,
    seq_Puff4 = 114,
    seq_Blood1 = 115,
    seq_Blood2 = 116,
    seq_Blood3 = 117,
    seq_Explosion1 = 118,
    seq_Explosion2 = 119,
    seq_Explosion3 = 120,
    seq_BlasterExplosion1 = 121,
    seq_BlasterExplosion2 = 122,
    seq_BlasterExplosion3 = 123,
    seq_BlasterExplosion4 = 124,
    seq_Bomb1 = 125,
    seq_BombExplode1 = 126,
    seq_BombExplode2 = 127,
    seq_BombExplode3 = 128,
    seq_GrenadeProj1 = 129,
    seq_GrenadeExplode = 130,
    seq_Rocket1 = 131,
    seq_RocketExplode = 132,
    seq_CultistFireball1 = 133,
    seq_CultistFireballExplode1 = 134,
    seq_CultistFireballExplode2 = 135,
    seq_CultistFireballExplode3 = 136,
    seq_SmgPickup1 = 137,
    seq_ShotgunPickup1 = 138,
    seq_RocketLauncherPickup1 = 139,
    seq_BlasterPickup1 = 140,
    seq_PistolBulletsPickup1 = 141,
    seq_SmgBulletsPickup1 = 142,
    seq_ShotgunShellsPickup1 = 143,
    seq_RocketsPickup1 = 144,
    seq_BlasterCellsPickup1 = 145,
    seq_MedkitPickup1 = 146,
    seq_RedKeyPickup1 = 147,
    seq_CultistTalkerIdle = 148,
    seq_COUNT = 149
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
    act_CultistFireballExplosion = 8,
    act_BlasterExplosion = 9,
    act_Bomb = 10,
    act_GrenadeProj = 11,
    act_Rocket = 12,
    act_CultistFireball = 13,
    act_BlasterProj = 14,
    act_SmgPickup = 15,
    act_ShotgunPickup = 16,
    act_RocketLauncherPickup = 17,
    act_BlasterPickup = 18,
    act_PistolBulletsPickup = 19,
    act_SmgBulletsPickup = 20,
    act_ShotgunShellsPickup = 21,
    act_RocketsPickup = 22,
    act_BlasterCellsPickup = 23,
    act_MedkitPickup = 24,
    act_RedKeyPickup = 25,
    act_CultistTalker = 26,
    act_DeadSoldier = 27,
    act_COUNT = 28
};

enum AmoInfoId
{
    amo_None = -1,
    amo_Pistol = 0,
    amo_Smg = 1,
    amo_Shotgun = 2,
    amo_Rocket = 3,
    amo_Blaster = 4,
    amo_COUNT = 5
};

enum WepInfoId
{
    wep_None = -1,
    wep_Pistol = 0,
    wep_Shotgun = 1,
    wep_RocketLauncher = 2,
    wep_Smg = 3,
    wep_Blaster = 4,
    wep_COUNT = 5
};

enum PickupType
{
    pup_None = -1,
    pup_TestPickup = 0,
    pup_Smg = 1,
    pup_Shotgun = 2,
    pup_RocketLauncher = 3,
    pup_Blaster = 4,
    pup_PistolBullets = 5,
    pup_SmgBullets = 6,
    pup_ShotgunShells = 7,
    pup_Rockets = 8,
    pup_BlasterCells = 9,
    pup_Medkit = 10,
    pup_RedKey = 11,
    pup_COUNT = 12
};

enum DialogInfoId
{
    dlg_None = -1,
    dlg_E1M1Intro = 0,
    dlg_CultistTalker1 = 1,
    dlg_CultistTalker2 = 2,
    dlg_CultistTalker3 = 3,
    dlg_CultistTalker4 = 4,
    dlg_COUNT = 5
};

enum InputBindingInfoId
{
    inb_Shoot = 0,
    inb_MoveForward = 1,
    inb_MoveBackward = 2,
    inb_StrafeLeft = 3,
    inb_StrafeRight = 4,
    inb_Interact = 5,
    inb_Reload = 6,
    inb_Grenade = 7,
    inb_Melee = 8,
    inb_Map = 9,
    inb_Pause = 10,
    inb_Wep1 = 11,
    inb_Wep2 = 12,
    inb_Wep3 = 13,
    inb_Wep4 = 14,
    inb_Wep5 = 15,
    inb_MapEditor = 16,
    inb_Console = 17,
    inb_MenuUp = 18,
    inb_MenuDown = 19,
    inb_MenuLeft = 20,
    inb_MenuRight = 21,
    inb_MenuSubmit = 22,
    inb_MenuCancel = 23,
    inb_MenuDelete = 24,
    inb_COUNT = 25
};

enum OptionInfoId
{
    opn_Fullscreen = 0,
    opn_WindowBorder = 1,
    opn_AutomaticWindowSize = 2,
    opn_WindowWidth = 3,
    opn_WindowHeight = 4,
    opn_COUNT = 5
};

enum SkyboxInfoId
{
    sky_StarrySky = 0,
    sky_COUNT = 1,
    sky_NONE = -1,
};
}  // namespace NbInfoEnums

namespace NbMap
{
static constexpr auto MAP_WIDTH = 256;
static constexpr auto MAP_HEIGHT = 256;
static constexpr auto MAX_MARKER = 256;

enum SpawnFlags
{
    spf_None = 0,
    spf_Easy = 1 << 0,
    spf_Medium = 1 << 1,
    spf_Hard = 1 << 2,
    // 3..8 reserved
    spf_Deaf = 1 << 9,
};
const uint32_t kDiffFlags = (spf_Easy | spf_Medium | spf_Hard);

enum SpawnDir
{
    spd_E = 0,
    spd_NE = 1,
    spd_N = 2,
    spd_NW = 3,
    spd_W = 4,
    spd_SW = 5,
    spd_S = 6,
    spd_SE = 7,
};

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
    lwlib::NbInfoEnums::SkyboxInfoId skyboxId;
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
}  // namespace NbMap

class CNbMap
{
  public:
    using TTileInfo = NbInfoEnums::TileInfoId;
    using TTextureInfoId = NbInfoEnums::TextureInfoId;
    using Map = NbMap::Map;
    using Marker = NbMap::Marker;
    static constexpr auto MAP_WIDTH = NbMap::MAP_WIDTH;
    static constexpr auto MAP_HEIGHT = NbMap::MAP_HEIGHT;
    static constexpr auto MAX_MARKER = NbMap::MAX_MARKER;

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
