#ifndef DECORATEDOC_H
#define DECORATEDOC_H

#include <algorithm>
#include <string>
#include <vector>
#if !defined(_WIN32)
#include <stdint.h>
#endif

namespace DecorateDoc
{
    typedef int32_t fixed;

    extern const fixed FRACBITS;
    extern const fixed FRACUNIT;

    class DropItem
    {
    public:
        std::string     className;
        unsigned int	amount;
        uint8_t			probability;

        DropItem();
    };

    typedef std::vector<DropItem> DropItems;

    class Actor
    {
    public:
        std::string    name;
        int32_t	       health;
        int            points;
        uint16_t       sighttime;
        uint8_t        sightrandom;
        int32_t        speed;
        int32_t        runspeed;
        DropItems      dropitems;
        std::string    attacksound;
        std::string    deathsound;
        std::string    secretdeathsound;
        std::string    seesound;
        fixed          missilefrequency;
        uint16_t       minmissilechance;
        fixed          meleerange;
        fixed          scaleX;
        fixed          scaleY;

        Actor();
    };

    class Document
    {
    public:
        std::vector<Actor> actors;
    };

    void parse(FILE *fp, Document &doc);
}

#endif
