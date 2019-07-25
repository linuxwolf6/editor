#include "decoratedoc.h"
using namespace DecorateDoc;

DropItem::DropItem() :
    className("-"),
    amount(0),
    probability(255)
{
}

Actor::Actor() :
    health(1000),
    points(0),
    sighttime(1),
    sightrandom(0),
    speed(0),
    runspeed(0)
{
}
