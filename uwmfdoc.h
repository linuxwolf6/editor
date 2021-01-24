#ifndef UWMF_H
#define UWMF_H

#include <algorithm>
#include <string>
#include <vector>
#include <stdio.h>

namespace UwmfDoc
{
    template <typename T>
    class OptionalProperty
    {
        typename std::pair<bool, T> p;

    public:
        class UndefinedValueException
        {
        public:
        };

        OptionalProperty() { }

        explicit OptionalProperty(const T &x) : p(true, x) { }

        T &val()
        {
            p.first = true;
            return p.second;
        }

        bool defined() const
        {
            return p.first;
        }

        const T &val() const
        {
            if (!defined())
                throw UndefinedValueException();
            return p.second;
        }

        bool operator==(const OptionalProperty &x) const
        {
            return p == x.p;
        }

        typename std::pair<bool, T> &aspair()
        {
            return p;
        }
    };

    class GlobalProperties
    {
    public:
        std::string ns;
        std::string name;
        std::string wadName;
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
        bool bright;
        bool decal;
        bool raypass;
        OptionalProperty<int> mapped;
        std::string comment;
        OptionalProperty<std::string> soundSequence;
        OptionalProperty<std::string> textureOverhead;
        int slideStyle;
        bool textureFlip;

        Tile();
    };

    class Sector
    {
    public:
        std::string textureCeiling;
        std::string textureFloor;
        std::string comment;

        Sector();
    };

    class Zone
    {
    public:
        std::string comment;

        Zone();
    };

    class Plane
    {
    public:
        int depth;
        std::string comment;

        Plane();
    };

    class Planemap
    {
    public:
        class Spot
        {
        public:
            int tileind;
            int sectorind;
            int zoneind;
            int tag;

            Spot();

            Spot(int tileind, int sectorind, int zoneind, int tag);
        };

        std::vector<Spot> spots;
    };

    class Thing
    {
    public:
        std::string type;
        double x;
        double y;
        double z;
        int angle;
        bool ambush;
        bool patrol;
        bool skill1;
        bool skill2;
        bool skill3;
        bool skill4;
        std::string comment;

        Thing();
    };

    class Trigger
    {
    public:
        int x;
        int y;
        int z;
        std::string action;
        int arg0;
        int arg1;
        int arg2;
        int arg3;
        int arg4;
        bool activateEast;
        bool activateNorth;
        bool activateSouth;
        bool activateWest;
        bool playerCross;
        bool playerUse;
        bool monsterUse;
        int monsterUseFilter;
        bool repeatable;
        bool secret;
        std::string comment;

        Trigger();
    };

    class Document
    {
    public:
        GlobalProperties globProp;
        std::vector<Tile> tiles;
        std::vector<Sector> sectors;
        std::vector<Zone> zones;
        std::vector<Plane> planes;
        std::vector<Planemap> planemaps;
        std::vector<Thing> things;
        std::vector<Trigger> triggers;
    };

    void parse(FILE *fp, Document &doc);
}

#endif
