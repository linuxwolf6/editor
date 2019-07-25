#ifndef DECORATEDOC_H
#define DECORATEDOC_H

#include <algorithm>
#include <string>
#include <vector>
#include <memory>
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

    namespace Expressions
    {
        class Expr;

        class Random
        {
        public:
            int     min;
            int     max;

            Random() : min(0), max(0)
            {
            }
        };

        class Binary
        {
        public:
            std::shared_ptr<Expr> left;
            std::shared_ptr<Expr> right;
        };

        class Unary
        {
        public:
            std::shared_ptr<Expr> operand;
        };

        class Add : public Binary
        {
        public:
        };

        class Subtract : public Binary
        {
        public:
        };

        class Negate : public Unary
        {
        public:
        };

        class GetProperty
        {
        public:
            std::string    name;
            std::string    memberOf;
        };

        class Expr
        {
        public:
            std::shared_ptr<Random>         random;
            std::shared_ptr<Add>            add;
            std::shared_ptr<Subtract>       subtract;
            std::shared_ptr<Negate>         negate;
            std::shared_ptr<GetProperty>    getProperty;
        };
    }

    class Actor
    {
    public:
        std::string          name;
        int32_t	             health;
        int                  points;
        uint16_t             sighttime;
        uint8_t              sightrandom;
        int32_t              speed;
        int32_t              runspeed;
        DropItems            dropitems;
        std::string          attacksound;
        std::string          deathsound;
        std::string          secretdeathsound;
        std::string          seesound;
        fixed                missilefrequency;
        uint16_t             minmissilechance;
        fixed                meleerange;
        fixed                scaleX;
        fixed                scaleY;
        Expressions::Expr    damage;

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
