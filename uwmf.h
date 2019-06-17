#ifndef UWMF_H
#define UWMF_H

#include <string>

namespace Uwmf
{
    class GlobalProperties
    {
    public:
        std::string ns;
        std::string name;
        int tileSize;
        int width;
        int height;

        GlobalProperties();
    };

    class Document
    {
    public:
        GlobalProperties globProp;
    };
}

#endif
