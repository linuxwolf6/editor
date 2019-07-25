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

Actor::Actor() :
    health(1000),
    points(0),
    sighttime(1),
    sightrandom(0),
    speed(0),
    runspeed(0),
    missilefrequency(1*FRACUNIT),
    minmissilechance(256 - 200),
    meleerange((44 * FRACUNIT) / 64),
    scaleX(1*FRACUNIT),
    scaleY(1*FRACUNIT)
{
}

namespace DecorateDoc
{
    namespace Expressions
    {
        namespace BinaryOperator
        {
            void SetBinaryOperator(Expr &x, Add op)
            {
                x.add.second = true;
            }

            void SetBinaryOperator(Expr &x, Subtract op)
            {
                x.subtract.second = true;
            }

            void SetBinaryOperator(Expr &x, Multiply op)
            {
                x.multiply.second = true;
            }

            void SetBinaryOperator(Expr &x, Divide op)
            {
                x.divide.second = true;
            }

            void SetBinaryOperator(Expr &x, BitwiseOR op)
            {
                x.bitwiseor.second = true;
            }

            void SetBinaryOperator(Expr &x, BitwiseAND op)
            {
                x.bitwiseand.second = true;
            }
        }
    }
}
