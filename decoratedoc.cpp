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
    health(0),
    height(0),
    radius(0),
    points(0),
    sighttime(0),
    sightrandom(0),
    speed(0),
    runspeed(0),
    missilefrequency(0),
    minmissilechance(0),
    meleerange(0),
    scaleX(0),
    scaleY(0),
    projectilepassheight(0),
    painchance(0)
{
}

Inventory::Inventory() :
    amount(0),
    maxamount(0)
{
}

namespace DecorateDoc
{
    namespace ActionCalls
    {
        std::map<ID, FuncDecl> funcDecls;
    }

    namespace Values
    {
        void CoerceNative(double sourceValue, double &x)
        {
            x = sourceValue;
        }

        void CoerceNative(int sourceValue, int &x)
        {
            x = sourceValue;
        }

        void CoerceNative(bool sourceValue, bool &x)
        {
            x = sourceValue;
        }

        void CoerceNative(std::string sourceValue, std::string &x)
        {
            x = sourceValue;
        }

        void CoerceNative(int sourceValue, double &x)
        {
            x = sourceValue;
        }

        void CoerceNative(double sourceValue, int &x)
        {
            x = (int)sourceValue;
        }

        void CoerceNative(int sourceValue, bool &x)
        {
            x = (sourceValue ? true : false);
        }

        void CoerceNative(bool sourceValue, int &x)
        {
            x = (sourceValue ? 1 : 0);
        }

        void CoerceNative(double sourceValue, std::string &x)
        {
            std::stringstream ss;
            ss << sourceValue;
            x = ss.str();
        }

        void CoerceNative(int sourceValue, std::string &x)
        {
            std::stringstream ss;
            ss << sourceValue;
            x = ss.str();
        }

        void CoerceNative(bool sourceValue, std::string &x)
        {
            x = (sourceValue ? "true" : "false");
        }
    }
}
