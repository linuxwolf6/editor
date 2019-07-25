#ifndef DECORATEDOC_H
#define DECORATEDOC_H

#include <algorithm>
#include <functional>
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
    extern std::function<int(int,int)> RANDFUNC;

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
        //
        // expression data model
        //

        namespace Random { class Expr; }
        namespace BinaryOperator { class Expr; }
        namespace UnaryOperator { class Expr; }
        namespace GetProperty { class Expr; }

        class Expr
        {
        public:
            std::shared_ptr<Random::Expr>           random;
            std::shared_ptr<BinaryOperator::Expr>   binaryop;
            std::shared_ptr<UnaryOperator::Expr>    unaryop;
            std::shared_ptr<GetProperty::Expr>      getproperty;
        };

        typedef Expr RootExpr;

        namespace Random
        {
            class Expr
            {
            public:
                int     min;
                int     max;

                Expr() : min(0), max(0)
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

            class Expr
            {
            public:
                RootExpr                          left;
                RootExpr                          right;
                std::pair<Add, bool>              add;
                std::pair<Subtract, bool>         subtract;
                std::pair<Multiply, bool>         multiply;
                std::pair<Divide, bool>           divide;
                std::pair<BitwiseOR, bool>        bitwiseor;
                std::pair<BitwiseAND, bool>       bitwiseand;
            };

            extern void SetBinaryOperator(Expr &x, Add op);
            extern void SetBinaryOperator(Expr &x, Subtract op);
            extern void SetBinaryOperator(Expr &x, Multiply op);
            extern void SetBinaryOperator(Expr &x, Divide op);
            extern void SetBinaryOperator(Expr &x, BitwiseOR op);
            extern void SetBinaryOperator(Expr &x, BitwiseAND op);
        }

        namespace UnaryOperator
        {
            class Negate { };

            class Expr
            {
            public:
                RootExpr                          operand;
                std::pair<Negate, bool>           negate;
            };
        }

        namespace GetProperty
        {
            class Health
            {
            public:
            };

            class Expr
            {
            public:
                std::pair<Health, bool>     health;
            };
        }

        //
        // evaluation
        //

        template <typename T>
        T RunBinaryOp(T left, T right, BinaryOperator::Add op)
        {
            return left + right;
        }

        template <typename T>
        T RunBinaryOp(T left, T right, BinaryOperator::Subtract op)
        {
            return left - right;
        }

        template <typename T>
        T RunBinaryOp(T left, T right, BinaryOperator::Multiply op)
        {
            return left * right;
        }

        template <typename T>
        T RunBinaryOp(T left, T right, BinaryOperator::Divide op)
        {
            return left / right;
        }

        template <typename T>
        T RunBinaryOp(T left, T right, BinaryOperator::BitwiseOR op)
        {
            return left | right;
        }

        template <typename T>
        T RunBinaryOp(T left, T right, BinaryOperator::BitwiseAND op)
        {
            return left & right;
        }

        template <typename T, typename Op>
        void RunBinaryOp(T left, T right, typename std::pair<Op, bool> p, T &result)
        {
            if (p.second)
                result = RunBinaryOp(left, right, p.first);
        }

        template <typename T>
        T RunUnaryOp(T operand, UnaryOperator::Negate op)
        {
            return -operand;
        }

        template <typename T, typename Op>
        void RunUnaryOp(T operand, typename std::pair<Op, bool> p, T &result)
        {
            if (p.second)
                result = RunUnaryOp(operand, p.first);
        }

        template <typename T, typename R>
        void Evaluate(const Random::Expr &random, const T &obj, R &result)
        {
            result = RANDFUNC(random.min, random.max);
        }

        template <typename T, typename R>
        void Evaluate(const BinaryOperator::Expr &binary, const T &obj, R &result)
        {
            R left, right;
            Evaluate(binary.left, obj, left);
            Evaluate(binary.right, obj, right);
            RunBinaryOp(left, right, binary.add, result);
            RunBinaryOp(left, right, binary.subtract, result);
            RunBinaryOp(left, right, binary.multiply, result);
            RunBinaryOp(left, right, binary.divide, result);
            RunBinaryOp(left, right, binary.bitwiseor, result);
            RunBinaryOp(left, right, binary.bitwiseand, result);
            // add more operators here..
        }

        template <typename T, typename R>
        void Evaluate(const UnaryOperator::Expr &unary, const T &obj, R &result)
        {
            R operand;
            Evaluate(unary.operand, obj, operand);
            RunUnaryOp(operand, unary.negate, result);
            // add more operators here..
        }

        template <typename T, typename R>
        void ReadProperty(const T &obj,  R &result, GetProperty::Health prop)
        {
            result = obj.health;
        }

        template <typename T, typename R, typename Op>
        void ReadProperty(const T &obj, R &result, typename std::pair<Op, bool> p)
        {
            if (p.second)
                ReadProperty(obj, result, p.first);
        }

        template <typename T, typename R>
        void Evaluate(const GetProperty::Expr &getproperty, const T &obj, R &result)
        {
            ReadProperty(obj, result, getproperty.health);
            // add more properties here..
        }

        template <typename T, typename R>
        void Evaluate(const Expr &expr, const T &obj, R &result)
        {
            if (expr.random)
                Evaluate(expr.random, obj, result);
            else if (expr.binaryop)
                Evaluate(expr.binaryop, obj, result);
            else if (expr.unaryop)
                Evaluate(expr.unaryop, obj, result);
            else if (expr.getproperty)
                Evaluate(expr.getproperty, obj, result);
            // add more expressions here..
        }
    }

    typedef Expressions::Expr Expr;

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
        Expr                 damage;

        Actor();
    };

    class Inventory
    {
    public:
        unsigned int	amount;
        unsigned int	maxamount;

        Inventory();
    };

    class Document
    {
    public:
        std::vector<Actor> actors;
    };

    void parse(FILE *fp, Document &doc);
}

#endif
