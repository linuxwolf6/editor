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
    class Actor
    {
    public:
        std::string name;
        int32_t	    health;
        int         points;
        uint16_t    sighttime;
        uint8_t     sightrandom;
        int32_t     speed;
        int32_t     runspeed;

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
