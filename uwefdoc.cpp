#include "uwefdoc.h"
using namespace UwefDoc;

Document::Document() :
    nativeGameExt("-"),
    extSpritePath("sprites/"),
    extTexturePath("textures/"),
    mapPath("maps/"),
    wadPath("wads/"),
    numMaps(0)
{
}

Actor::Actor() :
    name("-"),
    rotations(1),
    standSprite("-"),
    patrolSprite("-"),
    oldnum(0)
{
}

namespace UwefDoc
{
    namespace SidePane
    {
        TileMode::TileMode() :
            textureEast("-"),
            textureNorth("-"),
            textureSouth("-"),
            textureWest("-")
        {
        }

        YankMode::YankMode() :
            textureTile("-"),
            textureSector("-"),
            textureZone("-"),
            texturePreview("-"),
            texturePicker("-"),
            textureTileBox("-"),
            textureThing("-"),
            textureTrigger("-")
        {
        }

        FloorCeilingToggle::FloorCeilingToggle() :
            textureFloor("-"),
            textureCeiling("-")
        {
        }
    }
}
