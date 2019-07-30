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

        int asInt() const
        {
            return x;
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

    namespace ActionArgs
    {
        typedef DecorateDoc::RttiID ID;

        struct DNum                  { ID id = ID(0); };
        struct Num                   { ID id = ID(1); };
        struct String                { ID id = ID(2); };

        class BaseArg
        {
        public:
            virtual ~BaseArg() { }

            virtual void InitDefault(Expr &expr) const = 0;
        };

        class Arg
        {
        public:
            ID                          id;
            std::shared_ptr<BaseArg>    pimpl;

            void InitDefault(Expr &expr) const
            {
                pimpl->InitDefault(expr);
            }
        };

        namespace Concrete
        {
            template <typename T>
            class Value : public BaseArg
            {
            public:
                T val;

                explicit Value(T val_) : val(val_)
                {
                }

                void InitDefault(Expr &expr) const override
                {
                    expr = Expr(val);
                }
            };

            typedef Value<double>         DNum;
            typedef Value<int>            Num;
            typedef Value<std::string>    String;
        }
    }

    namespace ActionCalls
    {
        typedef DecorateDoc::RttiID ID;

        struct NOP                   { ID id = ID(0); };
        struct A_Look                { ID id = ID(1); using args_type = std::tuple<int,double,double,double,double,std::string>; };
        struct A_Chase               { ID id = ID(2); using args_type = std::tuple<std::string,std::string,int>; };
        struct A_FaceTarget          { ID id = ID(3); using args_type = std::tuple<double,double>; };
        struct A_WolfAttack          { ID id = ID(4); using args_type = std::tuple<int,std::string,double,int,int,int,int,double>; };
        struct A_Scream              { ID id = ID(5); };
        struct A_Fall                { ID id = ID(6); };
        struct A_JumpIf              { ID id = ID(7); using args_type = std::tuple<bool,std::string>; };

        class FuncCall
        {
        public:
            ID                         id;
            std::vector<Expr>          exprs;

            FuncCall() { }

            explicit FuncCall(ID id_) : id(id_)
            {
            }
        };

        class FuncDecl
        {
        public:
            ID                              id;
            std::vector<ActionArgs::Arg>    args;

            explicit FuncDecl(ID id_) : id(id_)
            {
            }
        };

        extern std::vector<FuncDecl> funcDecls;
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
            actioncalls::FuncCall actionfn;
            actioncalls::FuncCall thinkfn;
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

    inline ConcreteFrames::Normal *asNormal(Frame frame)
    {
        if (frame.id == Frames::Normal().id)
            return std::dynamic_pointer_cast<ConcreteFrames::Normal>(frame.pimpl).get();
        return NULL;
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
