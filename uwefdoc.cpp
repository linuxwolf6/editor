#include "uwefdoc.h"
using namespace UwefDoc;

Document::Document() :
    nativeGameExt("-"),
    nativePlaneLim(2),
    extSpritePath("sprites/"),
    extTexturePath("textures/"),
    mapPath("maps/"),
    numMaps(0)
{
}

Actor::Actor() :
    name("-"),
    rotations(1),
    standSprite("-"),
    patrolSprite("-")
{
}
