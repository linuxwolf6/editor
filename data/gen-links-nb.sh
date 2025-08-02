#!/bin/bash

if [ $# -lt 1 ]; then
    echo "Usage: $(basename $0) <nb-game-dir> [<editor-game-dir>]"
    exit 1
fi

NB_GAME_DIR="$1"
shift

EDITOR_GAME_DIR="."
if [ $# -gt 0 ]; then
    EDITOR_GAME_DIR="$1"
fi

cd $EDITOR_GAME_DIR || ( echo "Failed to change to directory $EDITOR_GAME_DIR";  exit 1 )

if [ ! -e textures/ ]; then
    echo "Textures subfolder does not exist in $EDITOR_GAME_DIR!"
    exit 1
fi

if [ ! -e sprites/ ]; then
    echo "Sprites subfolder does not exist in $EDITOR_GAME_DIR!"
    exit 1
fi

rm -f textures/*.png

# NB doors
( cd textures/; ln -sf $NB_GAME_DIR/Textures/Door.png 126.png )
( cd textures/; ln -sf $NB_GAME_DIR/Textures/KeyDoorRed.png 127.png )
( cd textures/; ln -sf $NB_GAME_DIR/Textures/barDoor.png 131.png )

# NB elevator switch walls
( cd textures/; ln -sf $NB_GAME_DIR/Textures/wall_001.png 21_horiz.png )
( cd textures/; ln -sf $NB_GAME_DIR/Textures/Exit1.png 21_vert.png )

# NB walls, doors, floors semi-auto generated
tex_Banner="Textures/Banner.png"
tex_barDoor="Textures/barDoor.png"
tex_Barrel="Textures/Barrel.png"
tex_bed="Textures/bed.png"
tex_Blaster1="Textures/Blaster1.png"
tex_Blaster2="Textures/Blaster2.png"
tex_Blaster3="Textures/Blaster3.png"
tex_BlasterCellsPickup="Textures/BlasterCellsPickup.png"
tex_BlasterPickup="Textures/BlasterPickup.png"
tex_Blood1="Textures/Blood1.png"
tex_Blood2="Textures/Blood2.png"
tex_Blood3="Textures/Blood3.png"
tex_BlueSky="Textures/BlueSky.png"
tex_Boards="Textures/Boards.png"
tex_Bomb1="Textures/Bomb1.png"
tex_bonepile="Textures/bonepile.png"
tex_bos_mountaingreen="Textures/bos_mountaingreen.png"
tex_ceilinglight="Textures/ceilinglight.png"
tex_CTYSKY03="Textures/CTYSKY03.png"
tex_cultist_1_1="Textures/cultist_1_1.png"
tex_cultist_1_2="Textures/cultist_1_2.png"
tex_cultist_1_3="Textures/cultist_1_3.png"
tex_cultist_1_4="Textures/cultist_1_4.png"
tex_cultist_1_5="Textures/cultist_1_5.png"
tex_cultist_die1="Textures/cultist_die1.png"
tex_cultist_die2="Textures/cultist_die2.png"
tex_cultist_die3="Textures/cultist_die3.png"
tex_cultist_die4="Textures/cultist_die4.png"
tex_cultist_fireball="Textures/cultist_fireball.png"
tex_cultist_pain1="Textures/cultist_pain1.png"
tex_cultist_pain2="Textures/cultist_pain2.png"
tex_cultist_shoot1="Textures/cultist_shoot1.png"
tex_cultist_shoot2="Textures/cultist_shoot2.png"
tex_cultist_shoot3="Textures/cultist_shoot3.png"
tex_cultist_shoot4="Textures/cultist_shoot4.png"
tex_cultist_w1_1="Textures/cultist_w1_1.png"
tex_cultist_w1_2="Textures/cultist_w1_2.png"
tex_cultist_w1_3="Textures/cultist_w1_3.png"
tex_cultist_w1_4="Textures/cultist_w1_4.png"
tex_cultist_w1_5="Textures/cultist_w1_5.png"
tex_cultist_w2_1="Textures/cultist_w2_1.png"
tex_cultist_w2_2="Textures/cultist_w2_2.png"
tex_cultist_w2_3="Textures/cultist_w2_3.png"
tex_cultist_w2_4="Textures/cultist_w2_4.png"
tex_cultist_w2_5="Textures/cultist_w2_5.png"
tex_cultist_w3_1="Textures/cultist_w3_1.png"
tex_cultist_w3_2="Textures/cultist_w3_2.png"
tex_cultist_w3_3="Textures/cultist_w3_3.png"
tex_cultist_w3_4="Textures/cultist_w3_4.png"
tex_cultist_w3_5="Textures/cultist_w3_5.png"
tex_cultist_w4_1="Textures/cultist_w4_1.png"
tex_cultist_w4_2="Textures/cultist_w4_2.png"
tex_cultist_w4_3="Textures/cultist_w4_3.png"
tex_cultist_w4_4="Textures/cultist_w4_4.png"
tex_cultist_w4_5="Textures/cultist_w4_5.png"
tex_CutSceneE1M1Start="Textures/CutSceneE1M1Start.png"
tex_DiaglogFullScreenBox="Textures/DiaglogFullScreenBox.png"
tex_DialogBox="Textures/DialogBox.png"
tex_DialogFullscreenBox="Textures/DialogFullscreenBox.png"
tex_Door="Textures/Door.png"
tex_doorTileOverlay="Textures/doorTileOverlay.png"
tex_Exit1="Textures/Exit1.png"
tex_Explosion1="Textures/Explosion1.png"
tex_Explosion2="Textures/Explosion2.png"
tex_Explosion3="Textures/Explosion3.png"
tex_ExplosionSmall1="Textures/ExplosionSmall1.png"
tex_ExplosionSmall2="Textures/ExplosionSmall2.png"
tex_ExplosionSmall3="Textures/ExplosionSmall3.png"
tex_extTileOverlay="Textures/extTileOverlay.png"
tex_Fence="Textures/Fence.png"
tex_filenameBg="Textures/filenameBg.png"
tex_floorbones="Textures/floorbones.png"
tex_floorTileOverlay="Textures/floorTileOverlay.png"
tex_floortiles_rocky="Textures/floortiles_rocky.png"
tex_floor_001="Textures/floor_001.png"
tex_floor_002="Textures/floor_002.png"
tex_floor_003="Textures/floor_003.png"
tex_floor_004="Textures/floor_004.png"
tex_floor_005="Textures/floor_005.png"
tex_floor_006="Textures/floor_006.png"
tex_floor_007="Textures/floor_007.png"
tex_font="Textures/font.png"
tex_font2X="Textures/font2X.png"
tex_foobar="Textures/foobar.png"
tex_Grenade1="Textures/Grenade1.png"
tex_Grenade2="Textures/Grenade2.png"
tex_Grenade3="Textures/Grenade3.png"
tex_GrenadeProj="Textures/GrenadeProj.png"
tex_guard_rifle_1_1="Textures/guard_rifle_1_1.png"
tex_guard_rifle_1_2="Textures/guard_rifle_1_2.png"
tex_guard_rifle_1_3="Textures/guard_rifle_1_3.png"
tex_guard_rifle_1_4="Textures/guard_rifle_1_4.png"
tex_guard_rifle_1_5="Textures/guard_rifle_1_5.png"
tex_guard_rifle_die1="Textures/guard_rifle_die1.png"
tex_guard_rifle_die2="Textures/guard_rifle_die2.png"
tex_guard_rifle_pain1="Textures/guard_rifle_pain1.png"
tex_guard_rifle_shoot1="Textures/guard_rifle_shoot1.png"
tex_guard_rifle_shoot2="Textures/guard_rifle_shoot2.png"
tex_guard_rifle_w1_1="Textures/guard_rifle_w1_1.png"
tex_guard_rifle_w1_2="Textures/guard_rifle_w1_2.png"
tex_guard_rifle_w1_3="Textures/guard_rifle_w1_3.png"
tex_guard_rifle_w1_4="Textures/guard_rifle_w1_4.png"
tex_guard_rifle_w1_5="Textures/guard_rifle_w1_5.png"
tex_guard_rifle_w2_1="Textures/guard_rifle_w2_1.png"
tex_guard_rifle_w2_2="Textures/guard_rifle_w2_2.png"
tex_guard_rifle_w2_3="Textures/guard_rifle_w2_3.png"
tex_guard_rifle_w2_4="Textures/guard_rifle_w2_4.png"
tex_guard_rifle_w2_5="Textures/guard_rifle_w2_5.png"
tex_guard_rifle_w3_1="Textures/guard_rifle_w3_1.png"
tex_guard_rifle_w3_2="Textures/guard_rifle_w3_2.png"
tex_guard_rifle_w3_3="Textures/guard_rifle_w3_3.png"
tex_guard_rifle_w3_4="Textures/guard_rifle_w3_4.png"
tex_guard_rifle_w3_5="Textures/guard_rifle_w3_5.png"
tex_guard_rifle_w4_1="Textures/guard_rifle_w4_1.png"
tex_guard_rifle_w4_2="Textures/guard_rifle_w4_2.png"
tex_guard_rifle_w4_3="Textures/guard_rifle_w4_3.png"
tex_guard_rifle_w4_4="Textures/guard_rifle_w4_4.png"
tex_guard_rifle_w4_5="Textures/guard_rifle_w4_5.png"
tex_HalfGlassE="Textures/HalfGlassE.png"
tex_HalfGlassN="Textures/HalfGlassN.png"
tex_HalfGlassS="Textures/HalfGlassS.png"
tex_HalfGlassW="Textures/HalfGlassW.png"
tex_hangingbones="Textures/hangingbones.png"
tex_hangingcage="Textures/hangingcage.png"
tex_hangingcagefull="Textures/hangingcagefull.png"
tex_hdsky="Textures/hdsky.png"
tex_hdsky2="Textures/hdsky2.png"
tex_intTileOverlay="Textures/intTileOverlay.png"
tex_KeyDoorRed="Textures/KeyDoorRed.png"
tex_Knife1="Textures/Knife1.png"
tex_Knife2="Textures/Knife2.png"
tex_Knife3="Textures/Knife3.png"
tex_Knife4="Textures/Knife4.png"
tex_Knife5="Textures/Knife5.png"
tex_Lamp1="Textures/Lamp1.png"
tex_MainMenuCursor="Textures/MainMenuCursor.png"
tex_MainMenuTitle="Textures/MainMenuTitle.png"
tex_MapDoorEW="Textures/MapDoorEW.png"
tex_MapDoorNS="Textures/MapDoorNS.png"
tex_MapNoWall="Textures/MapNoWall.png"
tex_mapObjectSelectMarker="Textures/mapObjectSelectMarker.png"
tex_mapOverlayDoorEW="Textures/mapOverlayDoorEW.png"
tex_mapOverlayDoorNS="Textures/mapOverlayDoorNS.png"
tex_mapOverlayThinWallEW="Textures/mapOverlayThinWallEW.png"
tex_mapOverlayThinWallNS="Textures/mapOverlayThinWallNS.png"
tex_mapOverlayWallE="Textures/mapOverlayWallE.png"
tex_mapOverlayWallN="Textures/mapOverlayWallN.png"
tex_mapOverlayWallS="Textures/mapOverlayWallS.png"
tex_mapOverlayWallW="Textures/mapOverlayWallW.png"
tex_MapPlayerE="Textures/MapPlayerE.png"
tex_MapPlayerN="Textures/MapPlayerN.png"
tex_MapPlayerNE="Textures/MapPlayerNE.png"
tex_MapPlayerNW="Textures/MapPlayerNW.png"
tex_MapPlayerS="Textures/MapPlayerS.png"
tex_MapPlayerSE="Textures/MapPlayerSE.png"
tex_MapPlayerSW="Textures/MapPlayerSW.png"
tex_MapPlayerW="Textures/MapPlayerW.png"
tex_MapWall="Textures/MapWall.png"
tex_MedkitPickup="Textures/MedkitPickup.png"
tex_MiniMapFrame="Textures/MiniMapFrame.png"
tex_x="Textures/x.png"
tex_white="Textures/white.png"
tex_bitmap="Textures/bitmap.png"
tex_mrkOverlayDeaf="Textures/mrkOverlayDeaf.png"
tex_mrkOverlayE="Textures/mrkOverlayE.png"
tex_mrkOverlayEasy="Textures/mrkOverlayEasy.png"
tex_mrkOverlayHard="Textures/mrkOverlayHard.png"
tex_mrkOverlayMedium="Textures/mrkOverlayMedium.png"
tex_mrkOverlayN="Textures/mrkOverlayN.png"
tex_mrkOverlayS="Textures/mrkOverlayS.png"
tex_mrkOverlayW="Textures/mrkOverlayW.png"
tex_NL2SKY01="Textures/NL2SKY01.png"
tex_Pistol1="Textures/Pistol1.png"
tex_Pistol2="Textures/Pistol2.png"
tex_Pistol3="Textures/Pistol3.png"
tex_Pistol4="Textures/Pistol4.png"
tex_Pistol5="Textures/Pistol5.png"
tex_PistolBulletsPickup="Textures/PistolBulletsPickup.png"
tex_PistolPickup="Textures/PistolPickup.png"
tex_PistolReload1="Textures/PistolReload1.png"
tex_plant="Textures/plant.png"
tex_plant2="Textures/plant2.png"
tex_PlayerMapFrame="Textures/PlayerMapFrame.png"
tex_PlayerSpawnPoint="Textures/PlayerSpawnPoint.png"
tex_PLTSKY01="Textures/PLTSKY01.png"
tex_Puff1="Textures/Puff1.png"
tex_Puff2="Textures/Puff2.png"
tex_Puff3="Textures/Puff3.png"
tex_Puff4="Textures/Puff4.png"
tex_Pump1="Textures/Pump1.png"
tex_Pump2="Textures/Pump2.png"
tex_Pump3="Textures/Pump3.png"
tex_Pump4="Textures/Pump4.png"
tex_Pump5="Textures/Pump5.png"
tex_PumpReload1="Textures/PumpReload1.png"
tex_PumpReload2="Textures/PumpReload2.png"
tex_PURPLSKY="Textures/PURPLSKY.png"
tex_pushWallTileOverlay="Textures/pushWallTileOverlay.png"
tex_RedKeyPickup="Textures/RedKeyPickup.png"
tex_RedTracer="Textures/RedTracer.png"
tex_revolver1="Textures/revolver1.png"
tex_revolver2="Textures/revolver2.png"
tex_revolver3="Textures/revolver3.png"
tex_revolver4="Textures/revolver4.png"
tex_revolver5="Textures/revolver5.png"
tex_rguard_die1="Textures/rguard_die1.png"
tex_rguard_die2="Textures/rguard_die2.png"
tex_rguard_die3="Textures/rguard_die3.png"
tex_rguard_die4="Textures/rguard_die4.png"
tex_rguard_pain1="Textures/rguard_pain1.png"
tex_rguard_pain2="Textures/rguard_pain2.png"
tex_rguard_shoot1="Textures/rguard_shoot1.png"
tex_rguard_shoot2="Textures/rguard_shoot2.png"
tex_rguard_shoot3="Textures/rguard_shoot3.png"
tex_rguard_w1_1="Textures/rguard_w1_1.png"
tex_rguard_w1_2="Textures/rguard_w1_2.png"
tex_rguard_w1_3="Textures/rguard_w1_3.png"
tex_rguard_w1_4="Textures/rguard_w1_4.png"
tex_rguard_w1_5="Textures/rguard_w1_5.png"
tex_rguard_w1_6="Textures/rguard_w1_6.png"
tex_rguard_w1_7="Textures/rguard_w1_7.png"
tex_rguard_w1_8="Textures/rguard_w1_8.png"
tex_rguard_w2_1="Textures/rguard_w2_1.png"
tex_rguard_w2_2="Textures/rguard_w2_2.png"
tex_rguard_w2_3="Textures/rguard_w2_3.png"
tex_rguard_w2_4="Textures/rguard_w2_4.png"
tex_rguard_w2_5="Textures/rguard_w2_5.png"
tex_rguard_w2_6="Textures/rguard_w2_6.png"
tex_rguard_w2_7="Textures/rguard_w2_7.png"
tex_rguard_w2_8="Textures/rguard_w2_8.png"
tex_rguard_w3_1="Textures/rguard_w3_1.png"
tex_rguard_w3_2="Textures/rguard_w3_2.png"
tex_rguard_w3_3="Textures/rguard_w3_3.png"
tex_rguard_w3_4="Textures/rguard_w3_4.png"
tex_rguard_w3_5="Textures/rguard_w3_5.png"
tex_rguard_w3_7="Textures/rguard_w3_7.png"
tex_rguard_w4_1="Textures/rguard_w4_1.png"
tex_rguard_w4_2="Textures/rguard_w4_2.png"
tex_rguard_w4_3="Textures/rguard_w4_3.png"
tex_rguard_w4_4="Textures/rguard_w4_4.png"
tex_rguard_w4_5="Textures/rguard_w4_5.png"
tex_rguard_w4_6="Textures/rguard_w4_6.png"
tex_rguard_w4_7="Textures/rguard_w4_7.png"
tex_rguard_w4_8="Textures/rguard_w4_8.png"
tex_rightBarBg="Textures/rightBarBg.png"
tex_RocketLauncher1="Textures/RocketLauncher1.png"
tex_RocketLauncher2="Textures/RocketLauncher2.png"
tex_RocketLauncher3="Textures/RocketLauncher3.png"
tex_RocketLauncherPickup="Textures/RocketLauncherPickup.png"
tex_RocketLauncherReload1="Textures/RocketLauncherReload1.png"
tex_RocketsPickup="Textures/RocketsPickup.png"
tex_Rocket_1="Textures/Rocket_1.png"
tex_Rocket_2="Textures/Rocket_2.png"
tex_Rocket_3="Textures/Rocket_3.png"
tex_Rocket_4="Textures/Rocket_4.png"
tex_Rocket_5="Textures/Rocket_5.png"
tex_rockwall="Textures/rockwall.png"
tex_sectorpatrol_die1="Textures/sectorpatrol_die1.png"
tex_sectorpatrol_die2="Textures/sectorpatrol_die2.png"
tex_sectorpatrol_die3="Textures/sectorpatrol_die3.png"
tex_sectorpatrol_die4="Textures/sectorpatrol_die4.png"
tex_sectorpatrol_die5="Textures/sectorpatrol_die5.png"
tex_sectorpatrol_die6="Textures/sectorpatrol_die6.png"
tex_sectorpatrol_idle_1="Textures/sectorpatrol_idle_1.png"
tex_sectorpatrol_idle_2="Textures/sectorpatrol_idle_2.png"
tex_sectorpatrol_idle_3="Textures/sectorpatrol_idle_3.png"
tex_sectorpatrol_idle_4="Textures/sectorpatrol_idle_4.png"
tex_sectorpatrol_idle_5="Textures/sectorpatrol_idle_5.png"
tex_sectorpatrol_shoot1="Textures/sectorpatrol_shoot1.png"
tex_sectorpatrol_shoot2="Textures/sectorpatrol_shoot2.png"
tex_sectorpatrol_shoot3="Textures/sectorpatrol_shoot3.png"
tex_sectorpatrol_w1_1="Textures/sectorpatrol_w1_1.png"
tex_sectorpatrol_w1_2="Textures/sectorpatrol_w1_2.png"
tex_sectorpatrol_w1_3="Textures/sectorpatrol_w1_3.png"
tex_sectorpatrol_w1_4="Textures/sectorpatrol_w1_4.png"
tex_sectorpatrol_w1_5="Textures/sectorpatrol_w1_5.png"
tex_sectorpatrol_w2_1="Textures/sectorpatrol_w2_1.png"
tex_sectorpatrol_w2_2="Textures/sectorpatrol_w2_2.png"
tex_sectorpatrol_w2_3="Textures/sectorpatrol_w2_3.png"
tex_sectorpatrol_w2_4="Textures/sectorpatrol_w2_4.png"
tex_sectorpatrol_w2_5="Textures/sectorpatrol_w2_5.png"
tex_sectorpatrol_w3_1="Textures/sectorpatrol_w3_1.png"
tex_sectorpatrol_w3_2="Textures/sectorpatrol_w3_2.png"
tex_sectorpatrol_w3_3="Textures/sectorpatrol_w3_3.png"
tex_sectorpatrol_w3_4="Textures/sectorpatrol_w3_4.png"
tex_sectorpatrol_w3_5="Textures/sectorpatrol_w3_5.png"
tex_sectorpatrol_w4_1="Textures/sectorpatrol_w4_1.png"
tex_sectorpatrol_w4_2="Textures/sectorpatrol_w4_2.png"
tex_sectorpatrol_w4_3="Textures/sectorpatrol_w4_3.png"
tex_sectorpatrol_w4_4="Textures/sectorpatrol_w4_4.png"
tex_sectorpatrol_w4_5="Textures/sectorpatrol_w4_5.png"
tex_ShotgunPickup="Textures/ShotgunPickup.png"
tex_ShotgunReload1="Textures/ShotgunReload1.png"
tex_ShotgunShellsPickup="Textures/ShotgunShellsPickup.png"
tex_SHTFA0="Textures/SHTFA0.png"
tex_SHTFB0="Textures/SHTFB0.png"
tex_SHTFC0="Textures/SHTFC0.png"
tex_SHTFD0="Textures/SHTFD0.png"
tex_SHTFE0="Textures/SHTFE0.png"
tex_skybox="Textures/skybox.png"
tex_Smg1="Textures/Smg1.png"
tex_Smg2="Textures/Smg2.png"
tex_Smg3="Textures/Smg3.png"
tex_Smg4="Textures/Smg4.png"
tex_Smg5="Textures/Smg5.png"
tex_SmgBulletsPickup="Textures/SmgBulletsPickup.png"
tex_SmgPickup="Textures/SmgPickup.png"
tex_smiley="Textures/smiley.png"
tex_Soldier_die1_0deg="Textures/Soldier_die1_0deg.png"
tex_Soldier_die1_135deg="Textures/Soldier_die1_135deg.png"
tex_Soldier_die1_180deg="Textures/Soldier_die1_180deg.png"
tex_Soldier_die1_45deg="Textures/Soldier_die1_45deg.png"
tex_Soldier_die1_90deg="Textures/Soldier_die1_90deg.png"
tex_Soldier_die2_0deg="Textures/Soldier_die2_0deg.png"
tex_Soldier_die2_135deg="Textures/Soldier_die2_135deg.png"
tex_Soldier_die2_180deg="Textures/Soldier_die2_180deg.png"
tex_Soldier_die2_45deg="Textures/Soldier_die2_45deg.png"
tex_Soldier_die2_90deg="Textures/Soldier_die2_90deg.png"
tex_Soldier_die3_0deg="Textures/Soldier_die3_0deg.png"
tex_Soldier_die3_135deg="Textures/Soldier_die3_135deg.png"
tex_Soldier_die3_180deg="Textures/Soldier_die3_180deg.png"
tex_Soldier_die3_45deg="Textures/Soldier_die3_45deg.png"
tex_Soldier_die3_90deg="Textures/Soldier_die3_90deg.png"
tex_Soldier_die4_0deg="Textures/Soldier_die4_0deg.png"
tex_Soldier_die4_135deg="Textures/Soldier_die4_135deg.png"
tex_Soldier_die4_180deg="Textures/Soldier_die4_180deg.png"
tex_Soldier_die4_45deg="Textures/Soldier_die4_45deg.png"
tex_Soldier_die4_90deg="Textures/Soldier_die4_90deg.png"
tex_Soldier_Pain1_0deg="Textures/Soldier_Pain1_0deg.png"
tex_Soldier_Pain1_135deg="Textures/Soldier_Pain1_135deg.png"
tex_Soldier_Pain1_180deg="Textures/Soldier_Pain1_180deg.png"
tex_Soldier_Pain1_45deg="Textures/Soldier_Pain1_45deg.png"
tex_Soldier_Pain1_90deg="Textures/Soldier_Pain1_90deg.png"
tex_Soldier_Pain2_0deg="Textures/Soldier_Pain2_0deg.png"
tex_Soldier_Pain2_135deg="Textures/Soldier_Pain2_135deg.png"
tex_Soldier_Pain2_180deg="Textures/Soldier_Pain2_180deg.png"
tex_Soldier_Pain2_45deg="Textures/Soldier_Pain2_45deg.png"
tex_Soldier_Pain2_90deg="Textures/Soldier_Pain2_90deg.png"
tex_Soldier_shoot1_0deg="Textures/Soldier_shoot1_0deg.png"
tex_Soldier_shoot1_135deg="Textures/Soldier_shoot1_135deg.png"
tex_Soldier_shoot1_180deg="Textures/Soldier_shoot1_180deg.png"
tex_Soldier_shoot1_45deg="Textures/Soldier_shoot1_45deg.png"
tex_Soldier_shoot1_90deg="Textures/Soldier_shoot1_90deg.png"
tex_Soldier_shoot2_0deg="Textures/Soldier_shoot2_0deg.png"
tex_Soldier_shoot2_135deg="Textures/Soldier_shoot2_135deg.png"
tex_Soldier_shoot2_180deg="Textures/Soldier_shoot2_180deg.png"
tex_Soldier_shoot2_45deg="Textures/Soldier_shoot2_45deg.png"
tex_Soldier_shoot2_90deg="Textures/Soldier_shoot2_90deg.png"
tex_Soldier_shoot3_0deg="Textures/Soldier_shoot3_0deg.png"
tex_Soldier_shoot3_135deg="Textures/Soldier_shoot3_135deg.png"
tex_Soldier_shoot3_180deg="Textures/Soldier_shoot3_180deg.png"
tex_Soldier_shoot3_45deg="Textures/Soldier_shoot3_45deg.png"
tex_Soldier_shoot3_90deg="Textures/Soldier_shoot3_90deg.png"
tex_Soldier_w1_0deg="Textures/Soldier_w1_0deg.png"
tex_Soldier_w1_135deg="Textures/Soldier_w1_135deg.png"
tex_Soldier_w1_180deg="Textures/Soldier_w1_180deg.png"
tex_Soldier_w1_45deg="Textures/Soldier_w1_45deg.png"
tex_Soldier_w1_90deg="Textures/Soldier_w1_90deg.png"
tex_Soldier_w2_0deg="Textures/Soldier_w2_0deg.png"
tex_Soldier_w2_135deg="Textures/Soldier_w2_135deg.png"
tex_Soldier_w2_180deg="Textures/Soldier_w2_180deg.png"
tex_Soldier_w2_45deg="Textures/Soldier_w2_45deg.png"
tex_Soldier_w2_90deg="Textures/Soldier_w2_90deg.png"
tex_Soldier_w3_0deg="Textures/Soldier_w3_0deg.png"
tex_Soldier_w3_135deg="Textures/Soldier_w3_135deg.png"
tex_Soldier_w3_180deg="Textures/Soldier_w3_180deg.png"
tex_Soldier_w3_45deg="Textures/Soldier_w3_45deg.png"
tex_Soldier_w3_90deg="Textures/Soldier_w3_90deg.png"
tex_Soldier_w4_0deg="Textures/Soldier_w4_0deg.png"
tex_Soldier_w4_135deg="Textures/Soldier_w4_135deg.png"
tex_Soldier_w4_180deg="Textures/Soldier_w4_180deg.png"
tex_Soldier_w4_45deg="Textures/Soldier_w4_45deg.png"
tex_Soldier_w4_90deg="Textures/Soldier_w4_90deg.png"
tex_SpaceBulkhead="Textures/SpaceBulkhead.png"
tex_SpaceCeilingDark="Textures/SpaceCeilingDark.png"
tex_SpaceCeilingLight="Textures/SpaceCeilingLight.png"
tex_SpaceComputerOff="Textures/SpaceComputerOff.png"
tex_SpaceComputerOn="Textures/SpaceComputerOn.png"
tex_SpaceDoor="Textures/SpaceDoor.png"
tex_SpaceDoorframe="Textures/SpaceDoorframe.png"
tex_SpaceFloor1="Textures/SpaceFloor1.png"
tex_SpaceFloorLight="Textures/SpaceFloorLight.png"
tex_SpacePushWall="Textures/SpacePushWall.png"
tex_SpaceSwitchDown="Textures/SpaceSwitchDown.png"
tex_SpaceSwitchUp="Textures/SpaceSwitchUp.png"
tex_SpaceWall="Textures/SpaceWall.png"
tex_SpaceWindow="Textures/SpaceWindow.png"
tex_SpaceWindowBars="Textures/SpaceWindowBars.png"
tex_SpaceWindowBars2="Textures/SpaceWindowBars2.png"
tex_SpaceWindowBig="Textures/SpaceWindowBig.png"
tex_SpaceWindowBig2="Textures/SpaceWindowBig2.png"
tex_ss_die1="Textures/ss_die1.png"
tex_ss_die2="Textures/ss_die2.png"
tex_ss_die3="Textures/ss_die3.png"
tex_ss_die4="Textures/ss_die4.png"
tex_ss_die5="Textures/ss_die5.png"
tex_ss_die6="Textures/ss_die6.png"
tex_ss_idle_1="Textures/ss_idle_1.png"
tex_ss_idle_2="Textures/ss_idle_2.png"
tex_ss_idle_3="Textures/ss_idle_3.png"
tex_ss_idle_4="Textures/ss_idle_4.png"
tex_ss_idle_5="Textures/ss_idle_5.png"
tex_ss_shoot1="Textures/ss_shoot1.png"
tex_ss_shoot2="Textures/ss_shoot2.png"
tex_ss_shoot3="Textures/ss_shoot3.png"
tex_ss_w1_1="Textures/ss_w1_1.png"
tex_ss_w1_2="Textures/ss_w1_2.png"
tex_ss_w1_3="Textures/ss_w1_3.png"
tex_ss_w1_4="Textures/ss_w1_4.png"
tex_ss_w1_5="Textures/ss_w1_5.png"
tex_ss_w2_1="Textures/ss_w2_1.png"
tex_ss_w2_2="Textures/ss_w2_2.png"
tex_ss_w2_3="Textures/ss_w2_3.png"
tex_ss_w2_4="Textures/ss_w2_4.png"
tex_ss_w2_5="Textures/ss_w2_5.png"
tex_ss_w3_1="Textures/ss_w3_1.png"
tex_ss_w3_2="Textures/ss_w3_2.png"
tex_ss_w3_3="Textures/ss_w3_3.png"
tex_ss_w3_4="Textures/ss_w3_4.png"
tex_ss_w3_5="Textures/ss_w3_5.png"
tex_ss_w4_1="Textures/ss_w4_1.png"
tex_ss_w4_2="Textures/ss_w4_2.png"
tex_ss_w4_3="Textures/ss_w4_3.png"
tex_ss_w4_4="Textures/ss_w4_4.png"
tex_ss_w4_5="Textures/ss_w4_5.png"
tex_StarrySky="Textures/StarrySky.png"
tex_starsentinel_die1="Textures/starsentinel_die1.png"
tex_starsentinel_die2="Textures/starsentinel_die2.png"
tex_starsentinel_die3="Textures/starsentinel_die3.png"
tex_starsentinel_die4="Textures/starsentinel_die4.png"
tex_starsentinel_die5="Textures/starsentinel_die5.png"
tex_starsentinel_die6="Textures/starsentinel_die6.png"
tex_starsentinel_die7="Textures/starsentinel_die7.png"
tex_starsentinel_idle_1="Textures/starsentinel_idle_1.png"
tex_starsentinel_idle_2="Textures/starsentinel_idle_2.png"
tex_starsentinel_idle_3="Textures/starsentinel_idle_3.png"
tex_starsentinel_idle_4="Textures/starsentinel_idle_4.png"
tex_starsentinel_idle_5="Textures/starsentinel_idle_5.png"
tex_starsentinel_shoot1="Textures/starsentinel_shoot1.png"
tex_starsentinel_shoot2="Textures/starsentinel_shoot2.png"
tex_starsentinel_shoot3="Textures/starsentinel_shoot3.png"
tex_starsentinel_w1_1="Textures/starsentinel_w1_1.png"
tex_starsentinel_w1_2="Textures/starsentinel_w1_2.png"
tex_starsentinel_w1_3="Textures/starsentinel_w1_3.png"
tex_starsentinel_w1_4="Textures/starsentinel_w1_4.png"
tex_starsentinel_w1_5="Textures/starsentinel_w1_5.png"
tex_starsentinel_w2_1="Textures/starsentinel_w2_1.png"
tex_starsentinel_w2_2="Textures/starsentinel_w2_2.png"
tex_starsentinel_w2_3="Textures/starsentinel_w2_3.png"
tex_starsentinel_w2_4="Textures/starsentinel_w2_4.png"
tex_starsentinel_w2_5="Textures/starsentinel_w2_5.png"
tex_starsentinel_w3_1="Textures/starsentinel_w3_1.png"
tex_starsentinel_w3_2="Textures/starsentinel_w3_2.png"
tex_starsentinel_w3_3="Textures/starsentinel_w3_3.png"
tex_starsentinel_w3_4="Textures/starsentinel_w3_4.png"
tex_starsentinel_w3_5="Textures/starsentinel_w3_5.png"
tex_starsentinel_w4_1="Textures/starsentinel_w4_1.png"
tex_starsentinel_w4_2="Textures/starsentinel_w4_2.png"
tex_starsentinel_w4_3="Textures/starsentinel_w4_3.png"
tex_starsentinel_w4_4="Textures/starsentinel_w4_4.png"
tex_starsentinel_w4_5="Textures/starsentinel_w4_5.png"
tex_SwitchADown="Textures/SwitchADown.png"
tex_SwitchAUp="Textures/SwitchAUp.png"
tex_SwitchDoorA="Textures/SwitchDoorA.png"
tex_SwitchDoorB="Textures/SwitchDoorB.png"
tex_TestPickup="Textures/TestPickup.png"
tex_TestSky="Textures/TestSky.png"
tex_topBarBg="Textures/topBarBg.png"
tex_Torch1="Textures/Torch1.png"
tex_Torch2="Textures/Torch2.png"
tex_Torch3="Textures/Torch3.png"
tex_Torch4="Textures/Torch4.png"
tex_Transparent="Textures/Transparent.png"
tex_Uzi1="Textures/Uzi1.png"
tex_Uzi2="Textures/Uzi2.png"
tex_Uzi3="Textures/Uzi3.png"
tex_UziReload1="Textures/UziReload1.png"
tex_UziReload2="Textures/UziReload2.png"
tex_UziReload3="Textures/UziReload3.png"
tex_wallTileOverlay="Textures/wallTileOverlay.png"
tex_wall_001="Textures/wall_001.png"
tex_wall_002="Textures/wall_002.png"
tex_wall_003="Textures/wall_003.png"
tex_wall_004="Textures/wall_004.png"
tex_wall_005="Textures/wall_005.png"
tex_wall_006="Textures/wall_006.png"
tex_wbarrel="Textures/wbarrel.png"
tex_Window="Textures/Window.png"
tex_WindowCeilingE="Textures/WindowCeilingE.png"
tex_WindowCeilingN="Textures/WindowCeilingN.png"
tex_WindowCeilingS="Textures/WindowCeilingS.png"
tex_WindowCeilingW="Textures/WindowCeilingW.png"
tex_WindowFloorE="Textures/WindowFloorE.png"
tex_WindowFloorN="Textures/WindowFloorN.png"
tex_WindowFloorS="Textures/WindowFloorS.png"
tex_WindowFloorW="Textures/WindowFloorW.png"
tex_windows="Textures/windows.png"

til_OldFloorTile1=0
til_OldFloorTile1B=1
til_OldFloorTile1C=2
til_OldDoorTileNS=3
til_OldDoorTileEW=4
til_OldKeyDoorRedNS=5
til_OldKeyDoorRedEW=6
til_OldWallTile1=7
til_OldWallTile2=8
til_OldWallTile3=9
til_OldWallTile4=10
til_OldWallTile5=11
til_OldWallTile6=12
til_OldPushWallTile=13
til_OldFenceTileNS=14
til_OldFenceTileEW=15
til_OldBarDoorTileNS=16
til_OldBarDoorTileEW=17
til_OldBarDoorTileExtNS=18
til_OldBarDoorTileExtEW=19
til_OldSwitchA=20
til_OldSwitchDoorANSExt=21
til_OldSwitchDoorAEWExt=22
til_OldSwitchDoorANSInt=23
til_OldSwitchDoorAEWInt=24
til_OldExit1=25
til_OldWindowTileN=26
til_OldWindowTileS=27
til_OldWindowTileE=28
til_OldWindowTileW=29
til_OldSpaceWall=30
til_OldSpaceDoorNS=31
til_OldSpaceDoorEW=32
til_OldSpaceFloor=33
til_OldSpaceWindowTileN=34
til_OldSpaceWindowTileS=35
til_OldSpaceWindowTileE=36
til_OldSpaceWindowTileW=37
til_OldVoid=38
til_OldSpaceComputerOn=39
til_OldSpaceWindowBigTileN=40
til_OldSpaceWindowBigTileS=41
til_OldSpaceWindowBigTileE=42
til_OldSpaceWindowBigTileW=43
til_OldSpaceFloorDark=44
til_OldSpaceFloorLight=45
til_OldSpaceFloorGlass=46
til_OldSwitchDoorBNSInt=47
til_OldSwitchDoorBEWInt=48
til_Void=49
til_SpaceFloorDark=50
til_SpaceFloorLight=51
til_SpaceFloorGlass=52
til_SpaceWall=58
til_SpaceComputerOff=59
til_SpaceComputerOn=60
til_SpaceExtWindowN=61
til_SpaceExtWindowS=62
til_SpaceExtWindowE=63
til_SpaceExtWindowW=64
til_SpaceExtWindowBigN=65
til_SpaceExtWindowBigS=66
til_SpaceExtWindowBigE=67
til_SpaceExtWindowBigW=68
til_SpaceBulkheadNS=74
til_SpaceBulkheadEW=75
til_SpaceWindowBarsNS=76
til_SpaceWindowBarsEW=77
til_SpaceWindowBars2NS=78
til_SpaceWindowBars2EW=79
til_SpaceFenceTileNS=80
til_SpaceFenceTileEW=81
til_SpaceDoorNS=82
til_SpaceDoorEW=83
til_SpaceBarDoorTileNS=84
til_SpaceBarDoorTileEW=85
til_SpaceKeyDoorRedNS=86
til_SpaceKeyDoorRedEW=87
til_SpaceSwitchDoorANS=94
til_SpaceSwitchDoorAEW=95
til_SpaceSwitchDoorBNS=96
til_SpaceSwitchDoorBEW=97
til_SpacePushWall=102
til_SpaceExit1=104
til_SpaceSwitchA=106

# duplicates
til_NewSpaceDoorNS=82
til_NewSpaceDoorEW=83
til_NewSpaceFloorDark=50
til_NewSpaceFloorLight=51
til_NewSpaceFloorGlass=52
til_NewSpaceWall=58
til_NewSpaceComputerOn=60

#til_OldFloorTile1 , tlt_Floor , tex_wall_001 , tex_floor_001 , tex_Boards , tex_Transparent
( cd textures/; ln -sf $NB_GAME_DIR/$tex_floor_001 ${til_OldFloorTile1}_wid.png )
( cd textures/; ln -sf $NB_GAME_DIR/$tex_Boards ${til_OldFloorTile1}_ceil_wid.png )
#til_OldFloorTile1B , tlt_Floor , tex_wall_001 , tex_Boards , tex_floor_001 , tex_Transparent
( cd textures/; ln -sf $NB_GAME_DIR/$tex_Boards ${til_OldFloorTile1B}_wid.png )
( cd textures/; ln -sf $NB_GAME_DIR/$tex_floor_001 ${til_OldFloorTile1B}_ceil_wid.png )
#til_OldFloorTile1C , tlt_Floor ,  tex_wall_001 , tex_Boards , tex_floor_001 , tex_Transparent
( cd textures/; ln -sf $NB_GAME_DIR/$tex_Boards ${til_OldFloorTile1C}_wid.png )
( cd textures/; ln -sf $NB_GAME_DIR/$tex_floor_001 ${til_OldFloorTile1C}_ceil_wid.png )
#til_OldDoorTileNS , tlt_ThinWall ,  tex_Door , tex_floor_001 , tex_Boards , tex_Boards
( cd textures/; ln -sf $NB_GAME_DIR/$tex_Door ${til_OldDoorTileNS}_wid.png )
#til_OldDoorTileEW , tlt_ThinWall ,  tex_Door , tex_floor_001 , tex_Boards , tex_Boards
( cd textures/; ln -sf $NB_GAME_DIR/$tex_Door ${til_OldDoorTileEW}_wid.png )
#til_OldKeyDoorRedNS , tlt_ThinWall ,  tex_KeyDoorRed , tex_floor_001 , tex_Boards , tex_Transparent
( cd textures/; ln -sf $NB_GAME_DIR/$tex_KeyDoorRed ${til_OldKeyDoorRedNS}_wid.png )
#til_OldKeyDoorRedEW , tlt_ThinWall ,  tex_KeyDoorRed , tex_floor_001 , tex_Boards , tex_Transparent
( cd textures/; ln -sf $NB_GAME_DIR/$tex_KeyDoorRed ${til_OldKeyDoorRedEW}_wid.png )
#til_OldWallTile1 , tlt_Wall ,  tex_wall_001 , tex_floor_001 , tex_Boards , tex_Transparent
( cd textures/; ln -sf $NB_GAME_DIR/$tex_wall_001 ${til_OldWallTile1}_wid.png )
#til_OldWallTile2 , tlt_Wall ,  tex_wall_002 , tex_floor_001 , tex_Boards , tex_Transparent
( cd textures/; ln -sf $NB_GAME_DIR/$tex_wall_002 ${til_OldWallTile2}_wid.png )
#til_OldWallTile3 , tlt_Wall ,  tex_wall_003 , tex_floor_001 , tex_Boards , tex_Transparent
( cd textures/; ln -sf $NB_GAME_DIR/$tex_wall_003 ${til_OldWallTile3}_wid.png )
#til_OldWallTile4 , tlt_Wall ,  tex_wall_004 , tex_floor_001 , tex_Boards , tex_Transparent
( cd textures/; ln -sf $NB_GAME_DIR/$tex_wall_004 ${til_OldWallTile4}_wid.png )
#til_OldWallTile5 , tlt_Wall ,  tex_wall_005 , tex_floor_001 , tex_Boards , tex_Transparent
( cd textures/; ln -sf $NB_GAME_DIR/$tex_wall_005 ${til_OldWallTile5}_wid.png )
#til_OldWallTile6 , tlt_Wall ,  tex_wall_006 , tex_floor_001 , tex_Boards , tex_Transparent
( cd textures/; ln -sf $NB_GAME_DIR/$tex_wall_006 ${til_OldWallTile6}_wid.png )
#til_OldPushWallTile , tlt_Wall ,  tex_rockwall , tex_floor_001 , tex_Boards , tex_Transparent
( cd textures/; ln -sf $NB_GAME_DIR/$tex_rockwall ${til_OldPushWallTile}_wid.png )
#til_OldFenceTileNS , tlt_ThinWall ,  tex_Fence , tex_floor_001 , tex_Boards , tex_Transparent
( cd textures/; ln -sf $NB_GAME_DIR/$tex_Fence ${til_OldFenceTileNS}_wid.png )
#til_OldFenceTileEW , tlt_ThinWall ,  tex_Fence , tex_floor_001 , tex_Boards , tex_Transparent
( cd textures/; ln -sf $NB_GAME_DIR/$tex_Fence ${til_OldFenceTileEW}_wid.png )
#til_OldBarDoorTileNS , tlt_ThinWall ,  tex_barDoor , tex_floor_001 , tex_Boards , tex_SpaceDoorframe
( cd textures/; ln -sf $NB_GAME_DIR/$tex_barDoor ${til_OldBarDoorTileNS}_wid.png )
#til_OldBarDoorTileEW , tlt_ThinWall ,  tex_barDoor , tex_floor_001 , tex_Boards , tex_SpaceDoorframe
( cd textures/; ln -sf $NB_GAME_DIR/$tex_barDoor ${til_OldBarDoorTileEW}_wid.png )
#til_OldBarDoorTileExtNS , tlt_ThinWall ,  tex_barDoor , tex_floor_001 , tex_Boards , tex_Transparent
( cd textures/; ln -sf $NB_GAME_DIR/$tex_barDoor ${til_OldBarDoorTileExtNS}_wid.png )
#til_OldBarDoorTileExtEW , tlt_ThinWall ,  tex_barDoor , tex_floor_001 , tex_Boards , tex_Transparent
( cd textures/; ln -sf $NB_GAME_DIR/$tex_barDoor ${til_OldBarDoorTileExtEW}_wid.png )
#til_OldSwitchA , tlt_Wall ,  tex_SwitchAUp , tex_SwitchADown , tex_Boards , tex_Transparent
( cd textures/; ln -sf $NB_GAME_DIR/$tex_SwitchAUp ${til_OldSwitchA}_wid.png )
#til_OldSwitchDoorANSExt , tlt_ThinWall ,  tex_SwitchDoorA , tex_SpaceFloor1 , tex_SpaceCeilingDark , tex_SpaceDoorframe
( cd textures/; ln -sf $NB_GAME_DIR/$tex_SwitchDoorA ${til_OldSwitchDoorANSExt}_wid.png )
#til_OldSwitchDoorAEWExt , tlt_ThinWall ,  tex_SwitchDoorA , tex_SpaceFloor1 , tex_SpaceCeilingDark , tex_SpaceDoorframe
( cd textures/; ln -sf $NB_GAME_DIR/$tex_SwitchDoorA ${til_OldSwitchDoorAEWExt}_wid.png )
#til_OldSwitchDoorANSInt , tlt_ThinWall ,  tex_SwitchDoorA , tex_SpaceFloor1 , tex_SpaceCeilingDark , tex_SpaceDoorframe
( cd textures/; ln -sf $NB_GAME_DIR/$tex_SwitchDoorA ${til_OldSwitchDoorANSInt}_wid.png )
#til_OldSwitchDoorAEWInt , tlt_ThinWall ,  tex_SwitchDoorA , tex_SpaceFloor1 , tex_SpaceCeilingDark , tex_SpaceDoorframe
( cd textures/; ln -sf $NB_GAME_DIR/$tex_SwitchDoorA ${til_OldSwitchDoorAEWInt}_wid.png )
#til_OldExit1 , tlt_Wall ,  tex_Exit1 , tex_floor_001 , tex_Boards , tex_Transparent
( cd textures/; ln -sf $NB_GAME_DIR/$tex_Exit1 ${til_OldExit1}_wid.png )
#til_OldWindowTileN , tlt_ThinWall ,  tex_Window , tex_WindowFloorN , tex_WindowFloorN , tex_Transparent
( cd textures/; ln -sf $NB_GAME_DIR/$tex_Window ${til_OldWindowTileN}_wid.png )
#til_OldWindowTileS , tlt_ThinWall ,  tex_Window , tex_WindowFloorS , tex_WindowFloorS , tex_Transparent
( cd textures/; ln -sf $NB_GAME_DIR/$tex_Window ${til_OldWindowTileS}_wid.png )
#til_OldWindowTileE , tlt_ThinWall ,  tex_Window , tex_WindowFloorE , tex_WindowFloorE , tex_Transparent
( cd textures/; ln -sf $NB_GAME_DIR/$tex_Window ${til_OldWindowTileE}_wid.png )
#til_OldWindowTileW , tlt_ThinWall ,  tex_Window , tex_WindowFloorW , tex_WindowFloorW , tex_Transparent
( cd textures/; ln -sf $NB_GAME_DIR/$tex_Window ${til_OldWindowTileW}_wid.png )
#til_OldSpaceWall , tlt_Wall ,  tex_SpaceWall , tex_floor_001 , tex_wall_004 , tex_Transparent
( cd textures/; ln -sf $NB_GAME_DIR/$tex_SpaceWall ${til_OldSpaceWall}_wid.png )
#til_OldSpaceDoorNS , tlt_ThinWall ,  tex_SpaceDoor , tex_SpaceFloor1 , tex_SpaceCeilingDark , tex_SpaceDoorframe
( cd textures/; ln -sf $NB_GAME_DIR/$tex_SpaceDoor ${til_OldSpaceDoorNS}_wid.png )
#til_OldSpaceDoorEW , tlt_ThinWall ,  tex_SpaceDoor , tex_SpaceFloor1 , tex_SpaceCeilingDark , tex_SpaceDoorframe
( cd textures/; ln -sf $NB_GAME_DIR/$tex_SpaceDoor ${til_OldSpaceDoorEW}_wid.png )
#til_OldSpaceFloor , tlt_Floor ,  tex_SpaceWall , tex_floor_001 , tex_wall_004 , tex_Transparent
( cd textures/; ln -sf $NB_GAME_DIR/$tex_floor_001 ${til_OldSpaceFloor}_wid.png )
( cd textures/; ln -sf $NB_GAME_DIR/$tex_wall_004 ${til_OldSpaceFloor}_ceil_wid.png )
#til_OldSpaceWindowTileN , tlt_ThinWall ,  tex_SpaceWindow , tex_WindowFloorN , tex_WindowCeilingN , tex_Transparent
( cd textures/; ln -sf $NB_GAME_DIR/$tex_SpaceWindow ${til_OldSpaceWindowTileN}_wid.png )
#til_OldSpaceWindowTileS , tlt_ThinWall ,  tex_SpaceWindow , tex_WindowFloorS , tex_WindowCeilingS , tex_Transparent
( cd textures/; ln -sf $NB_GAME_DIR/$tex_SpaceWindow ${til_OldSpaceWindowTileS}_wid.png )
#til_OldSpaceWindowTileE , tlt_ThinWall ,  tex_SpaceWindow , tex_WindowFloorE , tex_WindowCeilingE , tex_Transparent
( cd textures/; ln -sf $NB_GAME_DIR/$tex_SpaceWindow ${til_OldSpaceWindowTileE}_wid.png )
#til_OldSpaceWindowTileW , tlt_ThinWall ,  tex_SpaceWindow , tex_WindowFloorW , tex_WindowCeilingW , tex_Transparent
( cd textures/; ln -sf $NB_GAME_DIR/$tex_SpaceWindow ${til_OldSpaceWindowTileW}_wid.png )
#til_OldVoid , tlt_Floor ,  tex_Transparent , tex_Transparent , tex_Transparent , tex_Transparent
( cd textures/; ln -sf $NB_GAME_DIR/$tex_Transparent ${til_OldVoid}_wid.png )
( cd textures/; ln -sf $NB_GAME_DIR/$tex_Transparent ${til_OldVoid}_ceil_wid.png )
#til_OldSpaceComputerOn , tlt_Wall ,  tex_SpaceComputerOn , tex_floor_001 , tex_wall_004 , tex_Transparent
( cd textures/; ln -sf $NB_GAME_DIR/$tex_SpaceComputerOn ${til_OldSpaceComputerOn}_wid.png )
#til_OldSpaceWindowBigTileN , tlt_ThinWall ,  tex_SpaceWindowBig2 , tex_HalfGlassN , tex_HalfGlassN , tex_Transparent
( cd textures/; ln -sf $NB_GAME_DIR/$tex_SpaceWindowBig2 ${til_OldSpaceWindowBigTileN}_wid.png )
#til_OldSpaceWindowBigTileS , tlt_ThinWall ,  tex_SpaceWindowBig2 , tex_HalfGlassS , tex_HalfGlassS , tex_Transparent
( cd textures/; ln -sf $NB_GAME_DIR/$tex_SpaceWindowBig2 ${til_OldSpaceWindowBigTileS}_wid.png )
#til_OldSpaceWindowBigTileE , tlt_ThinWall ,  tex_SpaceWindowBig2 , tex_HalfGlassE , tex_HalfGlassE , tex_Transparent
( cd textures/; ln -sf $NB_GAME_DIR/$tex_SpaceWindowBig2 ${til_OldSpaceWindowBigTileE}_wid.png )
#til_OldSpaceWindowBigTileW , tlt_ThinWall ,  tex_SpaceWindowBig2 , tex_HalfGlassW , tex_HalfGlassW , tex_Transparent
( cd textures/; ln -sf $NB_GAME_DIR/$tex_SpaceWindowBig2 ${til_OldSpaceWindowBigTileW}_wid.png )
#til_OldSpaceFloorDark , tlt_Floor ,  tex_Transparent , tex_SpaceFloor1 , tex_SpaceCeilingDark , tex_Transparent
( cd textures/; ln -sf $NB_GAME_DIR/$tex_SpaceFloor1 ${til_OldSpaceFloorDark}_wid.png )
( cd textures/; ln -sf $NB_GAME_DIR/$tex_SpaceCeilingDark ${til_OldSpaceFloorDark}_ceil_wid.png )
#til_OldSpaceFloorLight , tlt_Floor ,  tex_Transparent , tex_SpaceFloor1 , tex_SpaceCeilingLight , tex_Transparent
( cd textures/; ln -sf $NB_GAME_DIR/$tex_SpaceFloorLight ${til_OldSpaceFloorLight}_wid.png )
( cd textures/; ln -sf $NB_GAME_DIR/$tex_SpaceCeilingLight ${til_OldSpaceFloorLight}_ceil_wid.png )
#til_OldSpaceFloorGlass , tlt_Floor ,  tex_Transparent , tex_SpaceWindowBig2 , tex_SpaceWindowBig2 , tex_Transparent
( cd textures/; ln -sf $NB_GAME_DIR/$tex_SpaceWindowBig2 ${til_OldSpaceFloorGlass}_wid.png )
( cd textures/; ln -sf $NB_GAME_DIR/$tex_SpaceWindowBig2 ${til_OldSpaceFloorGlass}_ceil_wid.png )
#til_OldSwitchDoorBNSInt , tlt_ThinWall ,  tex_SwitchDoorB , tex_SpaceFloor1 , tex_SpaceCeilingDark , tex_SpaceDoorframe
( cd textures/; ln -sf $NB_GAME_DIR/$tex_SwitchDoorB ${til_OldSwitchDoorBNSInt}_wid.png )
#til_OldSwitchDoorBEWInt , tlt_ThinWall ,  tex_SwitchDoorB , tex_SpaceFloor1 , tex_SpaceCeilingDark , tex_SpaceDoorframe
( cd textures/; ln -sf $NB_GAME_DIR/$tex_SwitchDoorB ${til_OldSwitchDoorBEWInt}_wid.png )
#til_Void , tlt_Floor ,  tex_Transparent , tex_Transparent , tex_Transparent , tex_Transparent
( cd textures/; ln -sf $NB_GAME_DIR/$tex_Transparent ${til_Void}_wid.png )
( cd textures/; ln -sf $NB_GAME_DIR/$tex_Transparent ${til_Void}_ceil_wid.png )
#til_NewSpaceFloorDark , tlt_Floor ,  tex_Transparent , tex_SpaceFloor1 , tex_SpaceCeilingDark , tex_Transparent
( cd textures/; ln -sf $NB_GAME_DIR/$tex_SpaceFloor1 ${til_NewSpaceFloorDark}_wid.png )
( cd textures/; ln -sf $NB_GAME_DIR/$tex_SpaceCeilingDark ${til_NewSpaceFloorDark}_ceil_wid.png )
#til_NewSpaceFloorLight , tlt_Floor ,  tex_Transparent , tex_SpaceFloor1 , tex_SpaceCeilingLight , tex_Transparent
( cd textures/; ln -sf $NB_GAME_DIR/$tex_SpaceFloorLight ${til_NewSpaceFloorLight}_wid.png )
( cd textures/; ln -sf $NB_GAME_DIR/$tex_SpaceCeilingLight ${til_NewSpaceFloorLight}_ceil_wid.png )
#til_NewSpaceFloorGlass , tlt_Floor ,  tex_Transparent , tex_SpaceWindowBig2 , tex_SpaceWindowBig2 , tex_Transparent
( cd textures/; ln -sf $NB_GAME_DIR/$tex_SpaceWindowBig2 ${til_NewSpaceFloorGlass}_wid.png )
( cd textures/; ln -sf $NB_GAME_DIR/$tex_SpaceWindowBig2 ${til_NewSpaceFloorGlass}_ceil_wid.png )
#til_NewSpaceWall , tlt_Wall ,  tex_SpaceWall , tex_SpaceFloor1 , tex_SpaceCeilingDark , tex_Transparent
( cd textures/; ln -sf $NB_GAME_DIR/$tex_SpaceWall ${til_NewSpaceWall}_wid.png )
#til_SpaceComputerOff , tlt_Wall ,  tex_SpaceComputerOff , tex_SpaceFloor1 , tex_SpaceCeilingDark , tex_Transparent
( cd textures/; ln -sf $NB_GAME_DIR/$tex_SpaceComputerOff ${til_SpaceComputerOff}_wid.png )
#til_NewSpaceComputerOn , tlt_Wall ,  tex_SpaceComputerOn , tex_SpaceFloor1 , tex_SpaceCeilingDark , tex_Transparent
( cd textures/; ln -sf $NB_GAME_DIR/$tex_SpaceComputerOn ${til_NewSpaceComputerOn}_wid.png )
#til_SpaceExtWindowN , tlt_ThinWall ,  tex_SpaceWindow , tex_WindowFloorN , tex_WindowCeilingN , tex_Transparent
( cd textures/; ln -sf $NB_GAME_DIR/$tex_SpaceWindow ${til_SpaceExtWindowN}_wid.png )
#til_SpaceExtWindowS , tlt_ThinWall ,  tex_SpaceWindow , tex_WindowFloorS , tex_WindowCeilingS , tex_Transparent
( cd textures/; ln -sf $NB_GAME_DIR/$tex_SpaceWindow ${til_SpaceExtWindowS}_wid.png )
#til_SpaceExtWindowE , tlt_ThinWall ,  tex_SpaceWindow , tex_WindowFloorE , tex_WindowCeilingE , tex_Transparent
( cd textures/; ln -sf $NB_GAME_DIR/$tex_SpaceWindow ${til_SpaceExtWindowE}_wid.png )
#til_SpaceExtWindowW , tlt_ThinWall ,  tex_SpaceWindow , tex_WindowFloorW , tex_WindowCeilingW , tex_Transparent
( cd textures/; ln -sf $NB_GAME_DIR/$tex_SpaceWindow ${til_SpaceExtWindowW}_wid.png )
#til_SpaceExtWindowBigN , tlt_ThinWall ,  tex_SpaceWindowBig2 , tex_HalfGlassN , tex_HalfGlassN , tex_Transparent
( cd textures/; ln -sf $NB_GAME_DIR/$tex_SpaceWindowBig2 ${til_SpaceExtWindowBigN}_wid.png )
#til_SpaceExtWindowBigS , tlt_ThinWall ,  tex_SpaceWindowBig2 , tex_HalfGlassS , tex_HalfGlassS , tex_Transparent
( cd textures/; ln -sf $NB_GAME_DIR/$tex_SpaceWindowBig2 ${til_SpaceExtWindowBigS}_wid.png )
#til_SpaceExtWindowBigE , tlt_ThinWall ,  tex_SpaceWindowBig2 , tex_HalfGlassE , tex_HalfGlassE , tex_Transparent
( cd textures/; ln -sf $NB_GAME_DIR/$tex_SpaceWindowBig2 ${til_SpaceExtWindowBigE}_wid.png )
#til_SpaceExtWindowBigW , tlt_ThinWall ,  tex_SpaceWindowBig2 , tex_HalfGlassW , tex_HalfGlassW , tex_Transparent
( cd textures/; ln -sf $NB_GAME_DIR/$tex_SpaceWindowBig2 ${til_SpaceExtWindowBigW}_wid.png )
#til_SpaceBulkheadNS , tlt_ThinWall ,  tex_SpaceBulkhead , tex_SpaceFloor1 , tex_SpaceCeilingDark , tex_Transparent
( cd textures/; ln -sf $NB_GAME_DIR/$tex_SpaceBulkhead ${til_SpaceBulkheadNS}_wid.png )
#til_SpaceBulkheadEW , tlt_ThinWall ,  tex_SpaceBulkhead , tex_SpaceFloor1 , tex_SpaceCeilingDark , tex_Transparent
( cd textures/; ln -sf $NB_GAME_DIR/$tex_SpaceBulkhead ${til_SpaceBulkheadEW}_wid.png )
#til_SpaceWindowBarsNS , tlt_ThinWall ,  tex_SpaceWindowBars , tex_SpaceFloor1 , tex_SpaceCeilingDark , tex_Transparent
( cd textures/; ln -sf $NB_GAME_DIR/$tex_SpaceWindowBars ${til_SpaceWindowBarsNS}_wid.png )
#til_SpaceWindowBarsEW , tlt_ThinWall ,  tex_SpaceWindowBars , tex_SpaceFloor1 , tex_SpaceCeilingDark , tex_Transparent
( cd textures/; ln -sf $NB_GAME_DIR/$tex_SpaceWindowBars ${til_SpaceWindowBarsEW}_wid.png )
#til_SpaceWindowBars2NS , tlt_ThinWall ,  tex_SpaceWindowBars2 , tex_SpaceFloor1 , tex_SpaceCeilingDark , tex_Transparent
( cd textures/; ln -sf $NB_GAME_DIR/$tex_SpaceWindowBars2 ${til_SpaceWindowBars2NS}_wid.png )
#til_SpaceWindowBars2EW , tlt_ThinWall ,  tex_SpaceWindowBars2 , tex_SpaceFloor1 , tex_SpaceCeilingDark , tex_Transparent
( cd textures/; ln -sf $NB_GAME_DIR/$tex_SpaceWindowBars2 ${til_SpaceWindowBars2EW}_wid.png )
#til_SpaceFenceTileNS , tlt_ThinWall ,  tex_Fence , tex_SpaceFloor1 , tex_SpaceCeilingDark , tex_Transparent
( cd textures/; ln -sf $NB_GAME_DIR/$tex_Fence ${til_SpaceFenceTileNS}_wid.png )
#til_SpaceFenceTileEW , tlt_ThinWall ,  tex_Fence , tex_SpaceFloor1 , tex_SpaceCeilingDark , tex_Transparent
( cd textures/; ln -sf $NB_GAME_DIR/$tex_Fence ${til_SpaceFenceTileEW}_wid.png )
#til_NewSpaceDoorNS , tlt_ThinWall ,  tex_SpaceDoor , tex_SpaceFloor1 , tex_SpaceCeilingDark , tex_SpaceDoorframe
( cd textures/; ln -sf $NB_GAME_DIR/$tex_SpaceDoor ${til_NewSpaceDoorNS}_wid.png )
#til_NewSpaceDoorEW , tlt_ThinWall ,  tex_SpaceDoor , tex_SpaceFloor1 , tex_SpaceCeilingDark , tex_SpaceDoorframe
( cd textures/; ln -sf $NB_GAME_DIR/$tex_SpaceDoor ${til_NewSpaceDoorEW}_wid.png )
#til_SpaceBarDoorTileNS , tlt_ThinWall ,  tex_barDoor , tex_SpaceFloor1 , tex_SpaceCeilingDark , tex_SpaceDoorframe
( cd textures/; ln -sf $NB_GAME_DIR/$tex_barDoor ${til_SpaceBarDoorTileNS}_wid.png )
#til_SpaceBarDoorTileEW , tlt_ThinWall ,  tex_barDoor , tex_SpaceFloor1 , tex_SpaceCeilingDark , tex_SpaceDoorframe
( cd textures/; ln -sf $NB_GAME_DIR/$tex_barDoor ${til_SpaceBarDoorTileEW}_wid.png )
#til_SpaceKeyDoorRedNS , tlt_ThinWall ,  tex_KeyDoorRed , tex_floor_001 , tex_SpaceCeilingDark , tex_Transparent
( cd textures/; ln -sf $NB_GAME_DIR/$tex_KeyDoorRed ${til_SpaceKeyDoorRedNS}_wid.png )
#til_SpaceKeyDoorRedEW , tlt_ThinWall ,  tex_KeyDoorRed , tex_floor_001 , tex_SpaceCeilingDark , tex_Transparent
( cd textures/; ln -sf $NB_GAME_DIR/$tex_KeyDoorRed ${til_SpaceKeyDoorRedEW}_wid.png )
#til_SpaceSwitchDoorANS , tlt_ThinWall ,  tex_SwitchDoorA , tex_SpaceFloor1 , tex_SpaceCeilingDark , tex_SpaceDoorframe
( cd textures/; ln -sf $NB_GAME_DIR/$tex_SwitchDoorA ${til_SpaceSwitchDoorANS}_wid.png )
#til_SpaceSwitchDoorAEW , tlt_ThinWall ,  tex_SwitchDoorA , tex_SpaceFloor1 , tex_SpaceCeilingDark , tex_SpaceDoorframe
( cd textures/; ln -sf $NB_GAME_DIR/$tex_SwitchDoorA ${til_SpaceSwitchDoorAEW}_wid.png )
#til_SpaceSwitchDoorBNS , tlt_ThinWall ,  tex_SwitchDoorB , tex_SpaceFloor1 , tex_SpaceCeilingDark , tex_SpaceDoorframe
( cd textures/; ln -sf $NB_GAME_DIR/$tex_SwitchDoorB ${til_SpaceSwitchDoorBNS}_wid.png )
#til_SpaceSwitchDoorBEW , tlt_ThinWall ,  tex_SwitchDoorB , tex_SpaceFloor1 , tex_SpaceCeilingDark , tex_SpaceDoorframe
( cd textures/; ln -sf $NB_GAME_DIR/$tex_SwitchDoorB ${til_SpaceSwitchDoorBEW}_wid.png )
#til_SpacePushWall , tlt_Wall ,  tex_SpacePushWall , tex_SpaceFloor1 , tex_SpaceCeilingDark , tex_Transparent
( cd textures/; ln -sf $NB_GAME_DIR/$tex_SpacePushWall ${til_SpacePushWall}_wid.png )
#til_SpaceExit1 , tlt_Wall ,  tex_Exit1 , tex_SpaceFloor1 , tex_SpaceCeilingDark , tex_Transparent
( cd textures/; ln -sf $NB_GAME_DIR/$tex_Exit1 ${til_SpaceExit1}_wid.png )
#til_SpaceSwitchA , tlt_Wall ,  tex_SpaceSwitchUp , tex_SpaceSwitchDown , tex_SpaceCeilingDark , tex_Transparen
( cd textures/; ln -sf $NB_GAME_DIR/$tex_SpaceSwitchUp ${til_SpaceSwitchA}_wid.png )

## NB sprites

mrk_PlayerSpawnPoint=0
mrk_PistolCultist=1
mrk_MachinegunCultist=2
mrk_FireballCultist=3
mrk_BlasterCultist=4
mrk_ShotgunCultist=5
mrk_Barrel=6
mrk_CeilingLight=7
mrk_Bed=8
mrk_HangingBones=9
mrk_FloorBones=10
mrk_BonePile=11
mrk_HangingCage=12
mrk_HangingCageFull=13
mrk_PistolPickup=14
mrk_SmgPickup=15
mrk_ShotgunPickup=16
mrk_RocketLauncherPickup=17
mrk_PistolBulletsPickup=18
mrk_SmgBulletsPickup=19
mrk_ShotgunShellsPickup=20
mrk_RocketsPickup=21
mrk_MedkitPickup=22
mrk_RedKeyPickup=23
mrk_CultistTalker=24
mrk_BlasterPickup=25
mrk_BlasterCellsPickup=26
mrk_Plant=27
mrk_Banner=28
mrk_Lamp1=29
mrk_Plant2=30
mrk_Torch=31
mrk_WBarrel=32

mkdir -p sprites/

#mrk_PlayerSpawnPoint    mkt_PlayerSpawnPoint tex_PlayerSpawnPoint act_None
( cd sprites/; ln -sf $NB_GAME_DIR/$tex_PlayerSpawnPoint ${mrk_PlayerSpawnPoint}_mrk.png )
#mrk_PistolCultist       mkt_ActorSpawn tex_rguard_w1_1 act_PistolCultist
( cd sprites/; ln -sf $NB_GAME_DIR/$tex_rguard_w1_1 ${mrk_PistolCultist}_mrk.png )
#mrk_MachinegunCultist   mkt_ActorSpawn tex_ss_idle_1 act_MachinegunCultist
( cd sprites/; ln -sf $NB_GAME_DIR/$tex_ss_idle_1 ${mrk_MachinegunCultist}_mrk.png )
#mrk_FireballCultist     mkt_ActorSpawn tex_cultist_1_1 act_FireballCultist
( cd sprites/; ln -sf $NB_GAME_DIR/$tex_cultist_1_1 ${mrk_FireballCultist}_mrk.png )
#mrk_BlasterCultist      mkt_ActorSpawn tex_sectorpatrol_idle_1 act_BlasterCultist
( cd sprites/; ln -sf $NB_GAME_DIR/$tex_sectorpatrol_idle_1 ${mrk_BlasterCultist}_mrk.png )
#mrk_ShotgunCultist      mkt_ActorSpawn tex_starsentinel_idle_1 act_ShotgunCultist
( cd sprites/; ln -sf $NB_GAME_DIR/$tex_starsentinel_idle_1 ${mrk_ShotgunCultist}_mrk.png )
#mrk_Barrel              mkt_ActorSpawn tex_Barrel act_Barrel
( cd sprites/; ln -sf $NB_GAME_DIR/$tex_Barrel ${mrk_Barrel}_mrk.png )
#mrk_CeilingLight        mkt_ActorSpawn tex_ceilinglight act_CeilingLight
( cd sprites/; ln -sf $NB_GAME_DIR/$tex_ceilinglight ${mrk_CeilingLight}_mrk.png )
#mrk_Bed                 mkt_ActorSpawn tex_bed act_Bed
( cd sprites/; ln -sf $NB_GAME_DIR/$tex_bed ${mrk_Bed}_mrk.png )
#mrk_HangingBones        mkt_ActorSpawn tex_hangingbones act_HangingBones
( cd sprites/; ln -sf $NB_GAME_DIR/$tex_hangingbones ${mrk_HangingBones}_mrk.png )
#mrk_FloorBones          mkt_ActorSpawn tex_floorbones act_FloorBones
( cd sprites/; ln -sf $NB_GAME_DIR/$tex_floorbones ${mrk_FloorBones}_mrk.png )
#mrk_BonePile            mkt_ActorSpawn tex_bonepile act_BonePile
( cd sprites/; ln -sf $NB_GAME_DIR/$tex_bonepile ${mrk_BonePile}_mrk.png )
#mrk_HangingCage         mkt_ActorSpawn tex_hangingcage act_HangingCage
( cd sprites/; ln -sf $NB_GAME_DIR/$tex_hangingcage ${mrk_HangingCage}_mrk.png )
#mrk_HangingCageFull     mkt_ActorSpawn tex_hangingcagefull act_HangingCageFull
( cd sprites/; ln -sf $NB_GAME_DIR/$tex_hangingcagefull ${mrk_HangingCageFull}_mrk.png )
#mrk_PistolPickup        mkt_ActorSpawn tex_PistolPickup act_PistolPickup
( cd sprites/; ln -sf $NB_GAME_DIR/$tex_PistolPickup ${mrk_PistolPickup}_mrk.png )
#mrk_SmgPickup           mkt_ActorSpawn tex_SmgPickup act_SmgPickup
( cd sprites/; ln -sf $NB_GAME_DIR/$tex_SmgPickup ${mrk_SmgPickup}_mrk.png )
#mrk_ShotgunPickup       mkt_ActorSpawn tex_ShotgunPickup act_ShotgunPickup
( cd sprites/; ln -sf $NB_GAME_DIR/$tex_ShotgunPickup ${mrk_ShotgunPickup}_mrk.png )
#mrk_RocketLauncherPickup mkt_ActorSpawn tex_RocketLauncherPickup act_RocketLauncherPickup
( cd sprites/; ln -sf $NB_GAME_DIR/$tex_RocketLauncherPickup ${mrk_RocketLauncherPickup}_mrk.png )
#mrk_PistolBulletsPickup mkt_ActorSpawn tex_PistolBulletsPickup act_PistolBulletsPickup
( cd sprites/; ln -sf $NB_GAME_DIR/$tex_PistolBulletsPickup ${mrk_PistolBulletsPickup}_mrk.png )
#mrk_SmgBulletsPickup    mkt_ActorSpawn tex_SmgBulletsPickup act_SmgBulletsPickup
( cd sprites/; ln -sf $NB_GAME_DIR/$tex_SmgBulletsPickup ${mrk_SmgBulletsPickup}_mrk.png )
#mrk_ShotgunShellsPickup mkt_ActorSpawn tex_ShotgunShellsPickup act_ShotgunShellsPickup
( cd sprites/; ln -sf $NB_GAME_DIR/$tex_ShotgunShellsPickup ${mrk_ShotgunShellsPickup}_mrk.png )
#mrk_RocketsPickup       mkt_ActorSpawn tex_RocketsPickup act_RocketsPickup
( cd sprites/; ln -sf $NB_GAME_DIR/$tex_RocketsPickup ${mrk_RocketsPickup}_mrk.png )
#mrk_MedkitPickup        mkt_ActorSpawn tex_MedkitPickup act_MedkitPickup
( cd sprites/; ln -sf $NB_GAME_DIR/$tex_MedkitPickup ${mrk_MedkitPickup}_mrk.png )
#mrk_RedKeyPickup        mkt_ActorSpawn tex_RedKeyPickup act_RedKeyPickup
( cd sprites/; ln -sf $NB_GAME_DIR/$tex_RedKeyPickup ${mrk_RedKeyPickup}_mrk.png )
#mrk_CultistTalker       mkt_ActorSpawn tex_cultist_1_1 act_CultistTalker
( cd sprites/; ln -sf $NB_GAME_DIR/$tex_cultist_1_1 ${mrk_CultistTalker}_mrk.png )
#mrk_BlasterPickup       mkt_ActorSpawn tex_BlasterPickup act_BlasterPickup
( cd sprites/; ln -sf $NB_GAME_DIR/$tex_BlasterPickup ${mrk_BlasterPickup}_mrk.png )
#mrk_BlasterCellsPickup  mkt_ActorSpawn tex_BlasterCellsPickup act_BlasterCellsPickup
( cd sprites/; ln -sf $NB_GAME_DIR/$tex_BlasterCellsPickup ${mrk_BlasterCellsPickup}_mrk.png )
#mrk_Plant mkt_ActorSpawn tex_plant act_Plant "Plant"
( cd sprites/; ln -sf $NB_GAME_DIR/$tex_plant ${mrk_Plant}_mrk.png )
#mrk_Banner mkt_ActorSpawn tex_Banner act_Banner "Banner"
( cd sprites/; ln -sf $NB_GAME_DIR/$tex_Banner ${mrk_Banner}_mrk.png )
#mrk_Lamp1 mkt_ActorSpawn tex_Lamp1 act_Lamp1 "Lamp1"
( cd sprites/; ln -sf $NB_GAME_DIR/$tex_Lamp1 ${mrk_Lamp1}_mrk.png )
#mrk_Plant2 mkt_ActorSpawn tex_plant2 act_Plant2 "Plant2"
( cd sprites/; ln -sf $NB_GAME_DIR/$tex_plant2 ${mrk_Plant2}_mrk.png )
#mrk_Torch mkt_ActorSpawn tex_Torch1 act_Torch "Torch"
( cd sprites/; ln -sf $NB_GAME_DIR/$tex_Torch1 ${mrk_Torch}_mrk.png )
#mrk_WBarrel mkt_ActorSpawn tex_wbarrel act_WBarrel "WBarrel"
( cd sprites/; ln -sf $NB_GAME_DIR/$tex_wbarrel ${mrk_WBarrel}_mrk.png )
