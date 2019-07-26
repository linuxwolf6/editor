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

    class RttiID
    {
        int x;

    public:
        RttiID() : x(-1)
        {
        }

        explicit RttiID(int x_) : x(x_)
        {
        }

        operator bool(const RttiID &id) const
        { 
            return id.x == x;
        }
    };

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

        namespace Typed
        {
            typedef DecorateDoc::RttiID ID;

            struct Double     { ID id = ID(0); };
            struct Integer    { ID id = ID(1); };
            struct String     { ID id = ID(2); };

            class Expr
            {
            public:
                ID             id;
                RootExpr       expr;
            };
        }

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
            typedef DecorateDoc::RttiID ID;

            struct Add        { ID id = ID(0); };
            struct Subtract   { ID id = ID(1); };
            struct Multiply   { ID id = ID(2); };
            struct Divide     { ID id = ID(3); };
            struct BitwiseOR  { ID id = ID(4); };
            struct BitwiseAND { ID id = ID(5); };

            //typedef std::tuple<Add, Subtract, Multiply, Divide, BitwiseOR, BitwiseAND> Tuple;

            class Expr
            {
            public:
                RootExpr      left;
                RootExpr      right;
                ID            id;
            };
        }

        namespace UnaryOperator
        {
            typedef DecorateDoc::RttiID ID;

            struct Negate      { ID id = ID(0); };

            class Expr
            {
            public:
                RootExpr       operand;
                ID             id;
            };
        }

        namespace GetProperty
        {
            typedef DecorateDoc::RttiID ID;

            struct Health      { ID id = ID(0); };

            class Expr
            {
            public:
                ID             id;
            };
        }

        //
        // expression evaluation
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

        template <typename T>
        T RunUnaryOp(T operand, UnaryOperator::Negate op)
        {
            return -operand;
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
            if (binary.id == BinaryOperator::Add().id)
                result = RunBinaryOp(left, right, BinaryOperator::Add());
            if (binary.id == BinaryOperator::Subtract().id)
                result = RunBinaryOp(left, right, BinaryOperator::Subtract());
            if (binary.id == BinaryOperator::Multiply().id)
                result = RunBinaryOp(left, right, BinaryOperator::Multiply());
            if (binary.id == BinaryOperator::Divide().id)
                result = RunBinaryOp(left, right, BinaryOperator::Divide());
            if (binary.id == BinaryOperator::BitwiseOR().id)
                result = RunBinaryOp(left, right, BinaryOperator::BitwiseOR());
            if (binary.id == BinaryOperator::BitwiseAND().id)
                result = RunBinaryOp(left, right, BinaryOperator::BitwiseAND());
            // add more operators here..
        }

        template <typename T, typename R>
        void Evaluate(const UnaryOperator::Expr &unary, const T &obj, R &result)
        {
            R operand;
            Evaluate(unary.operand, obj, operand);
            if (unary.id == UnaryOperator::Negate().id)
                result = RunUnaryOp(operand, UnaryOperator::Negate());
            // add more operators here..
        }

        template <typename T, typename R>
        R ReadProperty(const T &obj, GetProperty::Health prop)
        {
            return obj.health;
        }

        template <typename T, typename R>
        void Evaluate(const GetProperty::Expr &getproperty, const T &obj, R &result)
        {
            if (getproperty.id == GetProperty::Health().id)
                result = ReadProperty(obj, GetProperty::Health());
            // add more properties here..
        }

        template <typename T, typename R>
        void Evaluate(const Expr &expr, const T &obj, R &result)
        {
            if (expr.random)
                Evaluate(*(expr.random), obj, result);
            else if (expr.binaryop)
                Evaluate(*(expr.binaryop), obj, result);
            else if (expr.unaryop)
                Evaluate(*(expr.unaryop), obj, result);
            else if (expr.getproperty)
                Evaluate(*(expr.getproperty), obj, result);
            // add more expressions here..
        }

        namespace Typed
        {
            class Result
            {
            public:
                double              dnum;
                int                 num;
                std::string         str;

                Result() :
                    dnum(0.0), num(0)
                {
                }
            };

            template <typename T>
            void Evaluate(const Expr &expr, const T &obj, Result &result)
            {
                if (expr.id == Double().id)
                    DecorateDoc::Expressions::Evaluate(expr.expr, obj, result.dnum);
                if (expr.id == Integer().id)
                    DecorateDoc::Expressions::Evaluate(expr.expr, obj, result.num);
                if (expr.id == String().id)
                    DecorateDoc::Expressions::Evaluate(expr.expr, obj, result.str);
                // add more types here..
            }
        }
    }

    typedef Expressions::Expr Expr;

    class StateKey
    {
    public:
        std::string name;
    };

    namespace ActionCalls
    {
        //
        // action call data model
        //

        typedef DecorateDoc::RttiID ID;

        struct A_Look                { ID id = ID(0); };
        struct A_Chase               { ID id = ID(1); };
        struct A_FaceTarget          { ID id = ID(2); };
        struct A_WolfAttack          { ID id = ID(3); };

        namespace typedexp = DecorateDoc::Expressions::Typed;

        class BaseFunc
        {
        public:
        };

        class Func
        {
        public:
            ID id;
            std::shared_ptr<BaseFunc *> pimpl;
        };

        namespace FuncParams
        {
            namespace actioncalls = DecorateDoc::ActionCalls;

            class A_Look : public actioncalls::BaseFunc
            {
            public:
                int           flags;
                double        minseedist;
                double        maxseedist;
                double        maxheardist;
                double        fov;
                std::string   state;
            };

            void Evaluate(const std::vector<typedexp::Expr> &args, A_Look &func)
            {
                exp::Evaluate(args[0], obj, func.flags);
                exp::Evaluate(args[1], obj, func.minseedist);
                exp::Evaluate(args[2], obj, func.maxseedist);
                exp::Evaluate(args[3], obj, func.maxheardist);
                exp::Evaluate(args[4], obj, func.fov);
                exp::Evaluate(args[5], obj, func.state);
            }
        }

        //
        // action call evaluation
        //

        class Callback
        {
        public:
            std::function<bool(double minseedist, double maxseedist, double maxheardist, double fov, const StateKey &state)> SightPlayer;
        };

        namespace exp = DecorateDoc::Expressions;

        template <typename T>
        void A_Look(const T &obj, const std::vector<Expr> &args)
        {
            std::vector<typedexp::Result> res;
            int flags;
            double minseedist;
            double maxseedist;
            double maxheardist;
            double fov;
            StateKey state;

            exp::Evaluate(args[0], obj, flags);
            exp::Evaluate(args[1], obj, minseedist);
            exp::Evaluate(args[2], obj, maxseedist);
            exp::Evaluate(args[3], obj, maxheardist);
            exp::Evaluate(args[4], obj, fov);
            exp::Evaluate(args[5], obj, state.name);

            // FOV of 0 indicates default
            if(fov < 0.00001)
                fov = 180;

            cb.SightPlayer(self, minseedist, maxseedist, maxheardist, fov, state);
        }

        template <typename T>
        void Invoke(const Func &func, const T &obj)
        {
            if (func.id == A_Look().id)
                A_Look(obj, func.args);
            if (func.id == A_Chase().id)
                A_Chase(obj, func.args);
            if (func.id == A_FaceTarget().id)
                A_FaceTarget(obj, func.args);
            if (func.id == A_WolfAttack().id)
                A_WolfAttack(obj, func.args);
        }
    }

    namespace Frames
    {
        typedef DecorateDoc::RttiID ID;

        struct Normal     { ID id = ID(0); };
        struct Loop       { ID id = ID(1); };
        struct Goto       { ID id = ID(2); };
    }

    class Frame
    {
    public:
        Frames::ID            id;
        std::string           gotolabel;
        ActionCalls::Func     actionfn;
    };

    class State
    {
    public:
        std::string name;
        Frames frames;
    };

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
        std::vector<State>   states;

        Actor();
    };

    class Inventory : public Actor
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
        std::vector<Inventory> inventorys;
    };

    void parse(FILE *fp, Document &doc);
}

#endif
