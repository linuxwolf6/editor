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

# NB walls
#mkdir -p textures/
#( cd textures/; ln -sf $NB_GAME_DIR/Textures/wall_001.png 8.png )
#for i in $(seq 6); do
#    wallind=$i
#    wallid=$(printf "%03d" $wallind)
#    ( cd textures/; ln -sf $NB_GAME_DIR/Textures/wall_${wallid}.png $i.png )
#done
( cd textures/; ln -sf $NB_GAME_DIR/Textures/wall_001.png 7_wid.png )
( cd textures/; ln -sf $NB_GAME_DIR/Textures/wall_002.png 8_wid.png )
( cd textures/; ln -sf $NB_GAME_DIR/Textures/wall_003.png 9_wid.png )
( cd textures/; ln -sf $NB_GAME_DIR/Textures/wall_004.png 10_wid.png )
( cd textures/; ln -sf $NB_GAME_DIR/Textures/wall_005.png 11_wid.png )
( cd textures/; ln -sf $NB_GAME_DIR/Textures/wall_006.png 12_wid.png )

# NB doors
( cd textures/; ln -sf $NB_GAME_DIR/Textures/Door.png 126.png )
( cd textures/; ln -sf $NB_GAME_DIR/Textures/KeyDoorRed.png 127.png )
( cd textures/; ln -sf $NB_GAME_DIR/Textures/barDoor.png 131.png )

# NB elevator switch walls
( cd textures/; ln -sf $NB_GAME_DIR/Textures/wall_001.png 21_horiz.png )
( cd textures/; ln -sf $NB_GAME_DIR/Textures/Exit1.png 21_vert.png )

# NB tile fence ns/ew
( cd textures/; ln -sf $NB_GAME_DIR/Textures/Fence.png 14_wid.png )
( cd textures/; ln -sf $NB_GAME_DIR/Textures/Fence.png 15_wid.png )

# NB space tiles
( cd textures/; ln -sf $NB_GAME_DIR/Textures/SpaceWall.png 30_wid.png )
( cd textures/; ln -sf $NB_GAME_DIR/Textures/SpaceComputerOn.png 39_wid.png )
( cd textures/; ln -sf $NB_GAME_DIR/Textures/SpaceComputerOff.png 54_wid.png )

# NB sprites
#mkdir -p sprites/
( cd sprites/; ln -sf $NB_GAME_DIR/Textures/rguard_w1_1.png SPR_GRD_S_1.png )
( cd sprites/; ln -sf $NB_GAME_DIR/Textures/Barrel.png SPR_STAT_35.png )

