#ifndef DECORATEDOC_H
#define DECORATEDOC_H

#include <algorithm>
#include <functional>
#include <string>
#include <vector>
#include <memory>
#include <sstream>
#include <exception>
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

        bool operator==(const RttiID &id) const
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

        namespace Value
        {
            template <typename T>
            class Expr
            {
            public:
                T              val;

                explicit Expr(T val_) : val(val_)
                {
                }
            };
        }

        typedef Value::Expr<int>          NumExpr;
        typedef Value::Expr<double>       DNumExpr;
        typedef Value::Expr<std::string>  StringExpr;

        class Expr
        {
        public:
            std::shared_ptr<Random::Expr>               random;
            std::shared_ptr<BinaryOperator::Expr>       binaryop;
            std::shared_ptr<UnaryOperator::Expr>        unaryop;
            std::shared_ptr<GetProperty::Expr>          getproperty;
            std::shared_ptr<NumExpr>                    num;
            std::shared_ptr<DNumExpr>                   dnum;
            std::shared_ptr<StringExpr>                 string;

            Expr() { }

            explicit Expr(int val)
            {
                num = std::make_shared<NumExpr>(val);
            }

            explicit Expr(double val)
            {
                dnum = std::make_shared<DNumExpr>(val);
            }

            explicit Expr(std::string val)
            {
                string = std::make_shared<StringExpr>(val);
            }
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
        void ReadProperty(const T &obj, GetProperty::Health prop, R &result)
        {
            result = obj.health;
        }

        template <typename T, typename R>
        void Evaluate(const GetProperty::Expr &getproperty, const T &obj, R &result)
        {
            if (getproperty.id == GetProperty::Health().id)
                ReadProperty(obj, GetProperty::Health(), result);
            // add more properties here..
        }

        template <typename ValueType, typename T, typename R>
        void Evaluate(const Value::Expr<ValueType> &value, const T &obj, R &result)
        {
            result = value.val;
        }

        template <typename T, typename R>
        void Evaluate(const Value::Expr<std::string> &value, const T &obj, R &result)
        {
            std::stringstream ss(value.val);
            ss >> result;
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
            else if (expr.num)
                Evaluate(*(expr.num), obj, result);
            else if (expr.dnum)
                Evaluate(*(expr.dnum), obj, result);
            else if (expr.string)
                Evaluate(*(expr.string), obj, result);
            // add more expressions here..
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

        class BaseFunc
        {
        protected:
            int argnum = 0;

        public:
            class ArgUnexpected : public std::exception
            {
            public:
                virtual const char *what() const throw() 
                {
                    return "arg unexpected!";
                }
            };

            virtual ~BaseFunc() { }

            virtual void AddArg(const Expr &expr)
            {
                throw ArgUnexpected();
            }
        };

        class Func
        {
        public:
            ID id;
            std::shared_ptr<BaseFunc> pimpl;

            Func() { }

            explicit Func(ID id_, BaseFunc *baseFunc) :
                id(id_), pimpl(baseFunc)
            {
            }

            void AddArg(const Expr &expr)
            {
                pimpl->AddArg(expr);
            }
        };

        namespace ConcreteFuncs
        {
            namespace actioncalls = DecorateDoc::ActionCalls;

            template <typename T>
            class TypedExprParm
            {
            public:
                Expr expr;

                TypedExprParm() : expr(T())
                {
                }

                explicit TypedExprParm(T x) : expr(x)
                {
                }
            };

            template <typename T>
            void AssignExprToParm(T &parm, const Expr &expr, bool apply)
            {
                if (apply)
                    parm.expr = expr;
            }

            class A_Look : public actioncalls::BaseFunc
            {
            public:
                TypedExprParm<int>          flags;
                TypedExprParm<double>       minseedist;
                TypedExprParm<double>       maxseedist;
                TypedExprParm<double>       maxheardist;
                TypedExprParm<double>       fov;
                TypedExprParm<std::string>  state;

                A_Look() :
                    flags(0),
                    minseedist(0.0),
                    maxseedist(0.0),
                    maxheardist(0.0),
                    fov(180.0),
                    state("*")
                {
                }

                void AddArg(const Expr &expr) override
                {
                    AssignExprToParm(flags,       expr, (argnum == 0));
                    AssignExprToParm(minseedist,  expr, (argnum == 1));
                    AssignExprToParm(minseedist,  expr, (argnum == 2));
                    AssignExprToParm(maxseedist,  expr, (argnum == 3));
                    AssignExprToParm(maxheardist, expr, (argnum == 4));
                    AssignExprToParm(fov,         expr, (argnum == 5));
                    AssignExprToParm(state,       expr, (argnum == 6));
                    argnum++;
                }
            };

            class A_Chase : public actioncalls::BaseFunc
            {
            public:
                TypedExprParm<std::string>  MeleeState;
                TypedExprParm<std::string>  MissileState;
                TypedExprParm<int>          flags;

                A_Chase() :
                    MeleeState("*"),
                    MissileState("*"),
                    flags(0)
                {
                }

                void AddArg(const Expr &expr) override
                {
                    AssignExprToParm(MeleeState,    expr, (argnum == 0));
                    AssignExprToParm(MissileState,  expr, (argnum == 1));
                    AssignExprToParm(flags,         expr, (argnum == 2));
                    argnum++;
                }
            };

            class A_FaceTarget : public actioncalls::BaseFunc
            {
            public:
                TypedExprParm<double>       max_turn;
                TypedExprParm<double>       max_pitch;

                A_FaceTarget() :
                    max_turn(0),
                    max_pitch(270)
                {
                }

                void AddArg(const Expr &expr) override
                {
                    AssignExprToParm(max_turn,    expr, (argnum == 0));
                    AssignExprToParm(max_pitch,   expr, (argnum == 1));
                    argnum++;
                }
            };

            class A_WolfAttack : public actioncalls::BaseFunc
            {
            public:
                TypedExprParm<int>          flags;
                TypedExprParm<std::string>  sound;
                TypedExprParm<fixed>        snipe;
                TypedExprParm<int>          maxdamage;
                TypedExprParm<int>          blocksize;
                TypedExprParm<int>          pointblank;
                TypedExprParm<int>          longrange;
                TypedExprParm<double>       runspeed;

                A_WolfAttack() :
                    flags(0),
                    sound("*"),
                    snipe(FRACUNIT),
                    maxdamage(64),
                    blocksize(128),
                    pointblank(2),
                    longrange(4),
                    runspeed(160.0)
                {
                }

                void AddArg(const Expr &expr) override
                {
                    AssignExprToParm(flags,       expr, (argnum == 0));
                    AssignExprToParm(sound,       expr, (argnum == 1));
                    AssignExprToParm(snipe,       expr, (argnum == 2));
                    AssignExprToParm(maxdamage,   expr, (argnum == 3));
                    AssignExprToParm(blocksize,   expr, (argnum == 4));
                    AssignExprToParm(pointblank,  expr, (argnum == 5));
                    AssignExprToParm(longrange,   expr, (argnum == 6));
                    AssignExprToParm(runspeed,    expr, (argnum == 7));
                    argnum++;
                }
            };

            class A_Scream : public actioncalls::BaseFunc { };
            class A_Fall : public actioncalls::BaseFunc { };

            class A_JumpIf : public actioncalls::BaseFunc
            {
            public:
                TypedExprParm<bool>          cond;
                TypedExprParm<int>           frame;

                void AddArg(const Expr &expr) override
                {
                    AssignExprToParm(cond,        expr, (argnum == 0));
                    AssignExprToParm(frame,       expr, (argnum == 1));
                    argnum++;
                }
            };
        }

        struct NOP                   { ID id = ID(0); typedef int                            concrete_type; };
        struct A_Look                { ID id = ID(1); typedef ConcreteFuncs::A_Look          concrete_type; };
        struct A_Chase               { ID id = ID(2); typedef ConcreteFuncs::A_Chase         concrete_type; };
        struct A_FaceTarget          { ID id = ID(3); typedef ConcreteFuncs::A_FaceTarget    concrete_type; };
        struct A_WolfAttack          { ID id = ID(4); typedef ConcreteFuncs::A_WolfAttack    concrete_type; };
        struct A_Scream              { ID id = ID(5); typedef ConcreteFuncs::A_Scream        concrete_type; };
        struct A_Fall                { ID id = ID(6); typedef ConcreteFuncs::A_Fall          concrete_type; };
        struct A_JumpIf              { ID id = ID(7); typedef ConcreteFuncs::A_JumpIf        concrete_type; };

        template <typename T>
        Func Make(T actionCall)
        {
            return Func(actionCall.id, new typename T::concrete_type());
        }

        inline Func Make(NOP actionCall)
        {
            return Func(actionCall.id, NULL);
        }
    }

    namespace Frames
    {
        typedef DecorateDoc::RttiID ID;

        struct Normal     { ID id = ID(0); };
        struct Loop       { ID id = ID(1); };
        struct Goto       { ID id = ID(2); };
        struct Stop       { ID id = ID(3); };
    }

    class BaseFrame
    {
    public:
        virtual ~BaseFrame() { }
    };

    class Frame
    {
    public:
        Frames::ID                   id;
        std::shared_ptr<BaseFrame>   pimpl;

        explicit Frame(Frames::ID id_, std::shared_ptr<BaseFrame> pimpl_) :
            id(id_), pimpl(pimpl_)
        {
        }
    };

    class FrameFlags
    {
    public:
        int mask;

        FrameFlags() : mask(0)
        {
        }

        static const int fullbright = 0x0001;
    };

    namespace ConcreteFrames
    {
        namespace actioncalls = DecorateDoc::ActionCalls;

        class Normal : public DecorateDoc::BaseFrame
        {
        public:
            std::string           sprite;
            DecorateDoc::Expr     duration;
            FrameFlags            flags;
            actioncalls::Func     actionfn;
            actioncalls::Func     thinkfn;
        };

        class Loop : public DecorateDoc::BaseFrame
        {
        public:
        };

        class Goto : public DecorateDoc::BaseFrame
        {
        public:
            std::string           statelabel;
        };

        class Stop : public DecorateDoc::BaseFrame
        {
        public:
        };
    }

    class State
    {
    public:
        std::string name;
        std::vector<Frame> frames;
    };


    namespace ActorFlags
    {
        static const uint64_t ismonster       = (uint64_t)1 << 0;
        static const uint64_t shootable       = (uint64_t)1 << 1;
        static const uint64_t canusewalls     = (uint64_t)1 << 2;
        static const uint64_t countkill       = (uint64_t)1 << 3;
        static const uint64_t solid           = (uint64_t)1 << 4;
        static const uint64_t alwaysfast      = (uint64_t)1 << 5;
        static const uint64_t randomize       = (uint64_t)1 << 6;
        static const uint64_t oldrandomchase  = (uint64_t)1 << 7;
        static const uint64_t statusbar       = (uint64_t)1 << 8;
        static const uint64_t missile         = (uint64_t)1 << 9;
    }

    class Actor
    {
    public:
        class Flags
        {
        public:
            uint64_t mask;

            Flags() : mask(0)
            {
            }
        };

        std::string          name;
        std::string          basecls;
        int32_t              health;
        int                  height;
        fixed                radius;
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
        uint16_t             painchance;
        std::vector<State>   states;
        Flags                flags;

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
