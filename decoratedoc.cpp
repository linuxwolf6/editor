#include "decoratedoc.h"
using namespace DecorateDoc;

namespace DecorateDoc
{
    const fixed FRACBITS = 16;
    const fixed FRACUNIT = (1<<FRACBITS);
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

    namespace PropertyReconciler
    {
        void DoActorProperties(const Actor &actor, Actor &res)
        {
            DoActorProperty(actor.height,                   res.height);
            DoActorProperty(actor.radius,                   res.radius);
            DoActorProperty(actor.points,                   res.points);
            DoActorProperty(actor.sighttime,                res.sighttime);
            DoActorProperty(actor.sightrandom,              res.sightrandom);
            DoActorProperty(actor.speed,                    res.speed);
            DoActorProperty(actor.runspeed,                 res.runspeed);
            DoActorProperty(actor.dropitems,                res.dropitems);
            DoActorProperty(actor.attacksound,              res.attacksound);
            DoActorProperty(actor.deathsound,               res.deathsound);
            DoActorProperty(actor.secretdeathsound,         res.secretdeathsound);
            DoActorProperty(actor.seesound,                 res.seesound);
            DoActorProperty(actor.missilefrequency,         res.missilefrequency);
            DoActorProperty(actor.minmissilechance,         res.minmissilechance);
            DoActorProperty(actor.meleerange,               res.meleerange);
            DoActorProperty(actor.scaleX,                   res.scaleX);
            DoActorProperty(actor.scaleY,                   res.scaleY);
            DoActorProperty(actor.damage,                   res.damage);
            DoActorProperty(actor.projectilepassheight,     res.projectilepassheight);
            DoActorProperty(actor.painchance,               res.painchance);
            DoActorProperty(actor.frames,                   res.frames);
            DoActorProperty(actor.flags,                    res.flags);
        }

        void DoInventoryProperties(const Inventory &inventory, Inventory &res)
        {
            const Actor &inventoryActor = inventory;
            Actor &resActor = res;
            DoActorProperties(inventoryActor, resActor);

            DoActorProperty(inventory.amount,               res.amount);
            DoActorProperty(inventory.maxamount,            res.maxamount);
        }

        void DoWeaponProperties(const Weapon &weapon, Weapon &res)
        {
            const Inventory &weaponInventory = weapon;
            Inventory &resInventory = res;
            DoInventoryProperties(weaponInventory, resInventory);

            DoActorProperty(weapon.yadjust,                 res.yadjust);
        }
    }
}
