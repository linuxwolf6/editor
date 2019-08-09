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

    void ReconcileActorProperties(const Actor &actor, Actor &res)
    {
        ReconcileActorProperty(actor.height,                   res.height);
        ReconcileActorProperty(actor.radius,                   res.radius);
        ReconcileActorProperty(actor.points,                   res.points);
        ReconcileActorProperty(actor.sighttime,                res.sighttime);
        ReconcileActorProperty(actor.sightrandom,              res.sightrandom);
        ReconcileActorProperty(actor.speed,                    res.speed);
        ReconcileActorProperty(actor.runspeed,                 res.runspeed);
        ReconcileActorProperty(actor.dropitems,                res.dropitems);
        ReconcileActorProperty(actor.attacksound,              res.attacksound);
        ReconcileActorProperty(actor.deathsound,               res.deathsound);
        ReconcileActorProperty(actor.secretdeathsound,         res.secretdeathsound);
        ReconcileActorProperty(actor.seesound,                 res.seesound);
        ReconcileActorProperty(actor.missilefrequency,         res.missilefrequency);
        ReconcileActorProperty(actor.minmissilechance,         res.minmissilechance);
        ReconcileActorProperty(actor.meleerange,               res.meleerange);
        ReconcileActorProperty(actor.scaleX,                   res.scaleX);
        ReconcileActorProperty(actor.scaleY,                   res.scaleY);
        ReconcileActorProperty(actor.damage,                   res.damage);
        ReconcileActorProperty(actor.projectilepassheight,     res.projectilepassheight);
        ReconcileActorProperty(actor.painchance,               res.painchance);
        ReconcileActorProperty(actor.flags,                    res.flags);
    }

    void ReconcileActorProperties(const Inventory &inventory, Inventory &res)
    {
        const Actor &inventoryActor = inventory;
        Actor &resActor = res;
        ReconcileActorProperties(inventoryActor, resActor);

        ReconcileActorProperty(inventory.amount,               res.amount);
        ReconcileActorProperty(inventory.maxamount,            res.maxamount);
    }
}
