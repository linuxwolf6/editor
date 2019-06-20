#include "uwmfdoc.h"
using namespace UwmfDoc;

GlobalProperties::GlobalProperties() :
    ns("Wolf3D"),
    name("MapName"),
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
    mapped(),
    comment(),
    soundSequence(),
    textureOverhead()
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

Spot::Spot() :
    tileind(-1),
    sectorind(-1),
    zoneind(-1)
{
}
