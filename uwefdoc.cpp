#include "uwefdoc.h"
using namespace UwefDoc;

Document::Document() :
    nativeGameExt("-"),
    extSpritePath("sprites/"),
    extTexturePath("textures/")
{
}

Actor::Actor() :
    name("-"),
    rotations(1),
    standSprite("-"),
    patrolSprite("-"),
{
}
