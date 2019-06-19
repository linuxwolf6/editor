#ifndef UWMF_H
#define UWMF_H

#include <string>
#include <vector>

namespace UwmfDoc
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

    class Tile
    {
    public:
        std::string textureEast;
        std::string textureNorth;
        std::string textureSouth;
        std::string textureWest;
        bool blockingEast;
        bool blockingNorth;
        bool blockingSouth;
        bool blockingWest;
        bool offsetVertical;
        bool offsetHorizontal;
        bool dontOverlay;

        Tile();
    };

    class Document
    {
    public:
        GlobalProperties globProp;
        std::vector<Tile> tiles;
    };
}

#endif
