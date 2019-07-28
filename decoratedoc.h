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

            struct Health      { ID id = ID(0); const char *name = "Health"; };

            class Expr
            {
            public:
                ID             id;
            };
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

            template <typename A0>
            class A_Action_Args1 : public actioncalls::BaseFunc
            {
            public:
                TypedExprParm<A0>           a0;

                A_Action_Args1(A0 a0_) :
                    a0(a0_)
                {
                }

                void AddArg(const Expr &expr) override
                {
                    AssignExprToParm(a0,       expr, (argnum == 0));
                    argnum++;
                }
            };

            template <typename A0, typename A1>
            class A_Action_Args2 : public actioncalls::BaseFunc
            {
            public:
                TypedExprParm<A0>           a0;
                TypedExprParm<A1>           a1;

                A_Action_Args2(A0 a0_, A1 a1_) :
                    a0(a0_), a1(a1_)
                {
                }

                void AddArg(const Expr &expr) override
                {
                    AssignExprToParm(a0,       expr, (argnum == 0));
                    AssignExprToParm(a1,       expr, (argnum == 1));
                    argnum++;
                }
            };

            template <typename A0, typename A1, typename A2>
            class A_Action_Args3 : public actioncalls::BaseFunc
            {
            public:
                TypedExprParm<A0>           a0;
                TypedExprParm<A1>           a1;
                TypedExprParm<A2>           a2;

                A_Action_Args3(A0 a0_, A1 a1_, A2 a2_) :
                    a0(a0_), a1(a1_), a2(a2_)
                {
                }

                void AddArg(const Expr &expr) override
                {
                    AssignExprToParm(a0,       expr, (argnum == 0));
                    AssignExprToParm(a1,       expr, (argnum == 1));
                    AssignExprToParm(a2,       expr, (argnum == 2));
                    argnum++;
                }
            };

            template <typename A0, typename A1, typename A2, typename A3>
            class A_Action_Args4 : public actioncalls::BaseFunc
            {
            public:
                TypedExprParm<A0>           a0;
                TypedExprParm<A1>           a1;
                TypedExprParm<A2>           a2;
                TypedExprParm<A3>           a3;

                A_Action_Args4(A0 a0_, A1 a1_, A2 a2_, A3 a3_) :
                    a0(a0_), a1(a1_), a2(a2_), a3(a3_)
                {
                }

                void AddArg(const Expr &expr) override
                {
                    AssignExprToParm(a0,       expr, (argnum == 0));
                    AssignExprToParm(a1,       expr, (argnum == 1));
                    AssignExprToParm(a2,       expr, (argnum == 2));
                    AssignExprToParm(a3,       expr, (argnum == 3));
                    argnum++;
                }
            };

            template <typename A0, typename A1, typename A2, typename A3, typename A4>
            class A_Action_Args5 : public actioncalls::BaseFunc
            {
            public:
                TypedExprParm<A0>           a0;
                TypedExprParm<A1>           a1;
                TypedExprParm<A2>           a2;
                TypedExprParm<A3>           a3;
                TypedExprParm<A4>           a4;

                A_Action_Args5(A0 a0_, A1 a1_, A2 a2_, A3 a3_, A4 a4_) :
                    a0(a0_), a1(a1_), a2(a2_), a3(a3_), a4(a4_)
                {
                }

                void AddArg(const Expr &expr) override
                {
                    AssignExprToParm(a0,       expr, (argnum == 0));
                    AssignExprToParm(a1,       expr, (argnum == 1));
                    AssignExprToParm(a2,       expr, (argnum == 2));
                    AssignExprToParm(a3,       expr, (argnum == 3));
                    AssignExprToParm(a4,       expr, (argnum == 4));
                    argnum++;
                }
            };

            template <typename A0, typename A1, typename A2, typename A3, typename A4, typename A5>
            class A_Action_Args6 : public actioncalls::BaseFunc
            {
            public:
                TypedExprParm<A0>           a0;
                TypedExprParm<A1>           a1;
                TypedExprParm<A2>           a2;
                TypedExprParm<A3>           a3;
                TypedExprParm<A4>           a4;
                TypedExprParm<A5>           a5;

                A_Action_Args6(A0 a0_, A1 a1_, A2 a2_, A3 a3_, A4 a4_, A5 a5_) :
                    a0(a0_), a1(a1_), a2(a2_), a3(a3_), a4(a4_), a5(a5_)
                {
                }

                void AddArg(const Expr &expr) override
                {
                    AssignExprToParm(a0,       expr, (argnum == 0));
                    AssignExprToParm(a1,       expr, (argnum == 1));
                    AssignExprToParm(a2,       expr, (argnum == 2));
                    AssignExprToParm(a3,       expr, (argnum == 3));
                    AssignExprToParm(a4,       expr, (argnum == 4));
                    AssignExprToParm(a5,       expr, (argnum == 5));
                    argnum++;
                }
            };

            template <typename A0, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6>
            class A_Action_Args7 : public actioncalls::BaseFunc
            {
            public:
                TypedExprParm<A0>           a0;
                TypedExprParm<A1>           a1;
                TypedExprParm<A2>           a2;
                TypedExprParm<A3>           a3;
                TypedExprParm<A4>           a4;
                TypedExprParm<A5>           a5;
                TypedExprParm<A6>           a6;

                A_Action_Args7(A0 a0_, A1 a1_, A2 a2_, A3 a3_, A4 a4_, A5 a5_, A6 a6_) :
                    a0(a0_), a1(a1_), a2(a2_), a3(a3_), a4(a4_), a5(a5_), a6(a6_)
                {
                }

                void AddArg(const Expr &expr) override
                {
                    AssignExprToParm(a0,       expr, (argnum == 0));
                    AssignExprToParm(a1,       expr, (argnum == 1));
                    AssignExprToParm(a2,       expr, (argnum == 2));
                    AssignExprToParm(a3,       expr, (argnum == 3));
                    AssignExprToParm(a4,       expr, (argnum == 4));
                    AssignExprToParm(a5,       expr, (argnum == 5));
                    AssignExprToParm(a6,       expr, (argnum == 6));
                    argnum++;
                }
            };

            template <typename A0, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7>
            class A_Action_Args8 : public actioncalls::BaseFunc
            {
            public:
                TypedExprParm<A0>           a0;
                TypedExprParm<A1>           a1;
                TypedExprParm<A2>           a2;
                TypedExprParm<A3>           a3;
                TypedExprParm<A4>           a4;
                TypedExprParm<A5>           a5;
                TypedExprParm<A6>           a6;
                TypedExprParm<A7>           a7;

                A_Action_Args8(A0 a0_, A1 a1_, A2 a2_, A3 a3_, A4 a4_, A5 a5_, A6 a6_, A7 a7_) :
                    a0(a0_), a1(a1_), a2(a2_), a3(a3_), a4(a4_), a5(a5_), a6(a6_), a7(a7_)
                {
                }

                void AddArg(const Expr &expr) override
                {
                    AssignExprToParm(a0,       expr, (argnum == 0));
                    AssignExprToParm(a1,       expr, (argnum == 1));
                    AssignExprToParm(a2,       expr, (argnum == 2));
                    AssignExprToParm(a3,       expr, (argnum == 3));
                    AssignExprToParm(a4,       expr, (argnum == 4));
                    AssignExprToParm(a5,       expr, (argnum == 5));
                    AssignExprToParm(a6,       expr, (argnum == 6));
                    AssignExprToParm(a7,       expr, (argnum == 7));
                    argnum++;
                }
            };

            template <typename A0, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8>
            class A_Action_Args9 : public actioncalls::BaseFunc
            {
            public:
                TypedExprParm<A0>           a0;
                TypedExprParm<A1>           a1;
                TypedExprParm<A2>           a2;
                TypedExprParm<A3>           a3;
                TypedExprParm<A4>           a4;
                TypedExprParm<A5>           a5;
                TypedExprParm<A6>           a6;
                TypedExprParm<A7>           a7;
                TypedExprParm<A8>           a8;

                A_Action_Args9(A0 a0_, A1 a1_, A2 a2_, A3 a3_, A4 a4_, A5 a5_, A6 a6_, A7 a7_, A8 a8_) :
                    a0(a0_), a1(a1_), a2(a2_), a3(a3_), a4(a4_), a5(a5_), a6(a6_), a7(a7_), a8(a8_)
                {
                }

                void AddArg(const Expr &expr) override
                {
                    AssignExprToParm(a0,       expr, (argnum == 0));
                    AssignExprToParm(a1,       expr, (argnum == 1));
                    AssignExprToParm(a2,       expr, (argnum == 2));
                    AssignExprToParm(a3,       expr, (argnum == 3));
                    AssignExprToParm(a4,       expr, (argnum == 4));
                    AssignExprToParm(a5,       expr, (argnum == 5));
                    AssignExprToParm(a6,       expr, (argnum == 6));
                    AssignExprToParm(a7,       expr, (argnum == 7));
                    AssignExprToParm(a8,       expr, (argnum == 8));
                    argnum++;
                }
            };

            using args_IDDDS = A_Action_Args6<int, double, double, double, double, std::string>;
            class A_Look : public args_IDDDS
            {
            public:
                A_Look() : args_IDDDS(0, 0.0, 0.0, 0.0, 180.0, "*")
                {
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
