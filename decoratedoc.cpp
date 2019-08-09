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
}
