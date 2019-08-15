#include "decorateutil.h"

namespace DecorateUtil
{
    using namespace DecorateDoc;

    inline bool IsValid(ClassPointer cls)
    {
        return cls.actor != 0;
    }

    void GetClassChain(const Actor &actor, std::vector<ClassPointer> &clsPointers)
    {
        if (IsValid(actor.basecls))
            GetClassChain(*(actor.basecls.actor), clsPointers);
        clsPointers.push_back(ClassPointer(actor.classid, &actor));
    }
}
