#include "uwefdoc.h"
using namespace UwefDoc;

namespace UwefDoc
{
    const char *NULL_NAME = "-";
}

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
    name(NULL_NAME),
    rotations(1),
    standSprite(NULL_NAME),
    patrolSprite(NULL_NAME),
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
