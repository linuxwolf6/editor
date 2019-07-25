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
