#include "uwmfdoc.h"
using namespace UwmfDoc;

GlobalProperties::GlobalProperties() :
    ns("Wolf3D"),
    name("MapName"),
    wadName(""),
    tileSize(64),
    width(64),
    height(64)
{
}

Tile::Tile() :
    textureEast("-"),
    textureNorth("-"),
    textureSouth("-"),
    textureWest("-"),
    blockingEast(true),
    blockingNorth(true),
    blockingSouth(true),
    blockingWest(true),
    offsetVertical(false),
    offsetHorizontal(false),
    dontOverlay(false),
    bright(false),
    decal(false),
    raypass(false),
    mapped(),
    comment(),
    soundSequence(),
    textureOverhead(),
    slideStyle(0),
    textureFlip(false)
{
}

Sector::Sector() :
    textureCeiling("-"),
    textureFloor("-"),
    comment()
{
}

Zone::Zone() :
    comment()
{
}

Plane::Plane() :
    depth(64),
    comment()
{
}

Planemap::Spot::Spot() :
    tileind(-1),
    sectorind(-1),
    zoneind(-1),
    tag(0)
{
}

Planemap::Spot::Spot(int tileind_, int sectorind_, int zoneind_, int tag_) :
    tileind(tileind_),
    sectorind(sectorind_),
    zoneind(zoneind_),
    tag(tag_)
{
}

Thing::Thing() :
    type("unknown"),
    x(0.0),
    y(0.0),
    z(0.0),
    angle(0),
    ambush(false),
    patrol(false),
    skill1(true),
    skill2(true),
    skill3(true),
    skill4(true),
    comment()
{
}

Trigger::Trigger() :
    x(0),
    y(0),
    z(0),
    action(""),
    arg0(0),
    arg1(0),
    arg2(0),
    arg3(0),
    arg4(0),
    activateEast(true),
    activateNorth(true),
    activateSouth(true),
    activateWest(true),
    playerCross(false),
    playerUse(false),
    monsterUse(false),
    monsterUseFilter(0),
    repeatable(false),
    secret(false),
    comment()
{
}
