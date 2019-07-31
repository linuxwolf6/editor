#include "decoratedoc.h"
using namespace DecorateDoc;

namespace DecorateDoc
{
    const fixed FRACBITS = 16;
    const fixed FRACUNIT = (1<<FRACBITS);
    std::function<int(int,int)> RANDFUNC;
}

DropItem::DropItem() :
    className("-"),
    amount(0),
    probability(255)
{
}

Actor::Actor() :
    health(1000),
    height(16),
    radius((20*FRACUNIT)/64),
    points(0),
    sighttime(1),
    sightrandom(0),
    speed(0),
    runspeed(0),
    missilefrequency(1*FRACUNIT),
    minmissilechance(256 - 200),
    meleerange((44 * FRACUNIT) / 64),
    scaleX(1*FRACUNIT),
    scaleY(1*FRACUNIT),
    damage(0),
    painchance(255)
{
}

Inventory::Inventory() :
    amount(1),
    maxamount(1)
{
}

namespace DecorateDoc
{
    namespace ActionCalls
    {
        std::map<ID, FuncDecl> funcDecls;
    }
}
