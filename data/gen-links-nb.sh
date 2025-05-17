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
( cd textures/; ln -sf $NB_GAME_DIR/Textures/wall_001.png 8.png )

# NB sprites
#mkdir -p sprites/
( cd sprites/; ln -sf $NB_GAME_DIR/Textures/rguard_w1_1.png SPR_GRD_S_1.png )
