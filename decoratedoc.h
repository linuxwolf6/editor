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
        typedef std::shared_ptr<Expr> Subexpr;

        namespace Random
        {
            class Expression
            {
            public:
                int     min;
                int     max;

                Expression() : min(0), max(0)
                {
                }
            };
        }

        namespace BinaryOperator
        {
            class Add { };
            class Subtract { };
            class Multiply { };
            class Divide { };
            class BitwiseOR { };
            class BitwiseAND { };

            class Expression
            {
            public:
                Subexpr                           left;
                Subexpr                           right;
                std::pair<Add, bool>              add;
                std::pair<Subtract, bool>         subtract;
                std::pair<Multiply, bool>         multiply;
                std::pair<Divide, bool>           divide;
                std::pair<BitwiseOR, bool>        bitwiseor;
                std::pair<BitwiseAND, bool>       bitwiseand;
            };
        }

        namespace UnaryOperator
        {
            class Negate { };

            class Expression
            {
            public:
                Subexpr                           operand;
                std::pair<Negate, bool>           negate;
            };
        }

        namespace GetProperty
        {
            class Health
            {
            public:
            };

            class Expression
            {
            public:
                std::pair<Health, bool>     health;
            };
        }

        class Expr
        {
        public:
            std::shared_ptr<Random::Expression>           random;
            std::shared_ptr<BinaryOperator::Expression>   binaryop;
            std::shared_ptr<UnaryOperator::Expression>    unaryop;
            std::shared_ptr<GetProperty::Expression>      getproperty;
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
