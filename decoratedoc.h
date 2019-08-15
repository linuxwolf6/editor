#ifndef DECORATEDOC_H
#define DECORATEDOC_H

#include <tuple>
#include <algorithm>
#include <functional>
#include <string>
#include <vector>
#include <memory>
#include <map>
#include <list>
#include <sstream>
#include <exception>
#if !defined(_WIN32)
#include <stdint.h>
#endif
#include "variadicutil.h"

namespace DecorateDoc
{
    typedef int32_t fixed;

    extern const fixed FRACBITS;
    extern const fixed FRACUNIT;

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

        bool operator<(const RttiID &id) const
        {
            return x < id.x;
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

    namespace Values
    {
        typedef DecorateDoc::RttiID ID;

        struct DNum                  { ID id = ID(0); using native_type = double; };
        struct Num                   { ID id = ID(1); using native_type = int; };
        struct String                { ID id = ID(2); using native_type = std::string; };
        struct Bool                  { ID id = ID(3); using native_type = bool; };

        using tup_t = std::tuple<double, int, std::string, bool>;

        class BaseValue
        {
        public:
            virtual ~BaseValue() { }

            virtual void fillTup(tup_t &tup) const = 0;
        };

        namespace Concrete
        {
            template <typename T>
            class Value : public BaseValue
            {
            public:
                T val;

                explicit Value(T val_) : val(val_)
                {
                }

                void fillTup(tup_t &tup) const override
                {
                    std::get<T>(tup) = val;
                }
            };

            typedef Value<double>         DNum;
            typedef Value<int>            Num;
            typedef Value<std::string>    String;
            typedef Value<bool>           Bool;
        }

        class Value
        {
        public:
            ID                          id;
            std::shared_ptr<BaseValue>  pimpl;

            void fillTup(tup_t &tup) const
            {
                pimpl->fillTup(tup);
            }

            Value() { }

            explicit Value(double val) : id(DNum().id),
                pimpl(std::make_shared<Concrete::DNum>(val))
            {
            }

            explicit Value(int val) : id(Num().id),
                pimpl(std::make_shared<Concrete::Num>(val))
            {
            }

            explicit Value(std::string val) : id(String().id),
                pimpl(std::make_shared<Concrete::String>(val))
            {
            }

            explicit Value(bool val) : id(Bool().id),
                pimpl(std::make_shared<Concrete::Bool>(val))
            {
            }
        };
    }

    namespace Expressions
    {
        typedef DecorateDoc::RttiID ID;

        class BaseExpr
        {
        public:
            virtual ~BaseExpr() { }
        };

        class Expr
        {
        public:
            ID                                  id;
            std::shared_ptr<BaseExpr>           pimpl;

            Expr() { }

            explicit Expr(ID id_, std::shared_ptr<BaseExpr> pimpl_) :
                id(id_), pimpl(pimpl_)
            {
            }
        };

        namespace BinaryOperators
        {
            typedef DecorateDoc::RttiID ID;

            struct Add        { ID id = ID(0); };
            struct Subtract   { ID id = ID(1); };
            struct Multiply   { ID id = ID(2); };
            struct Divide     { ID id = ID(3); };
            struct BitwiseOR  { ID id = ID(4); };
            struct BitwiseAND { ID id = ID(5); };
        }

        namespace UnaryOperators
        {
            typedef DecorateDoc::RttiID ID;

            struct Negate      { ID id = ID(0); };
        }

        namespace Properties
        {
            typedef DecorateDoc::RttiID ID;

            struct Health      { ID id = ID(0); const char *name = "Health"; using native_type = int; };
        }

        namespace Concrete
        {
            class Random : public BaseExpr
            {
            public:
                int     min;
                int     max;

                explicit Random(int min_, int max_) : min(min_), max(max_)
                {
                }
            };

            class BinaryOp : public BaseExpr
            {
            public:
                Expr                 left;
                Expr                 right;
                BinaryOperators::ID  id;

                explicit BinaryOp(const Expr &left_, const Expr &right_, BinaryOperators::ID id_) :
                    left(left_), right(right_), id(id_)
                {
                }
            };

            class UnaryOp : public BaseExpr
            {
            public:
                Expr               operand;
                UnaryOperators::ID id;

                explicit UnaryOp(const Expr &operand_, UnaryOperators::ID id_) :
                    operand(operand_), id(id_)
                {
                }
            };

            class GetProperty : public BaseExpr
            {
            public:
                Properties::ID     id;

                explicit GetProperty(Properties::ID id_) : id(id_)
                {
                }
            };

            namespace values = DecorateDoc::Values;

            class Constant : public BaseExpr
            {
            public:
                values::Value value;

                explicit Constant(const values::Value &value_) : value(value_)
                {
                }
            };
        }

        struct Random        { ID id = ID(0); using concrete_type = Concrete::Random; };
        struct BinaryOp      { ID id = ID(1); using concrete_type = Concrete::BinaryOp; };
        struct UnaryOp       { ID id = ID(2); using concrete_type = Concrete::UnaryOp; };
        struct GetProperty   { ID id = ID(3); using concrete_type = Concrete::GetProperty; };
        struct Constant      { ID id = ID(4); using concrete_type = Concrete::Constant; };

        template <typename VT>
        inline Expr MakeFromNativeVal(VT val)
        {
            namespace values = DecorateDoc::Values;
            return Expr(Constant().id,
                std::make_shared<Concrete::Constant>(values::Value(val)));
        }
    }

    typedef Expressions::Expr Expr;

    class Actor;
    class Inventory;
    class Weapon;

    namespace PropertyReconciler
    {
        template <typename PropType>
        void DoActorProperty(const PropType &cls, PropType &res)
        {
            if (cls.isset())
                res = cls;
        }

        void DoActorProperties              (const Actor       &actor,           Actor &res);
        void DoInventoryProperties          (const Inventory   &inventory,       Inventory &res);
        void DoWeaponProperties             (const Weapon      &weapon,          Weapon &res);
    }

    template <typename... Ti>
    struct ActorListVariadic
    {
        std::tuple<std::list<typename Ti::value_type>...> tup;

        template <typename T>
        std::list<typename T::value_type> &resolve(T classtype)
        {
            return std::get<std::list<typename T::value_type>>(tup);
        }

        template <typename T>
        const std::list<typename T::value_type> &resolve(T classtype) const
        {
            return std::get<std::list<typename T::value_type>>(tup);
        }
    };

    template <typename Tuple, size_t... Is>
    using ActorListImpl = ActorListVariadic<tuple_element_t<Is, Tuple>...>;

    namespace Classes
    {
        typedef DecorateDoc::RttiID ID;

        struct Actor                 { ID id = ID(2);    using value_type = DecorateDoc::Actor;      const char *name = "Actor";      enum { tuplei = 2 };  using parent_type = Actor;       void (*reconcile_properties)(const DecorateDoc::Actor &,        DecorateDoc::Actor &)      = DecorateDoc::PropertyReconciler::DoActorProperties;       };
        struct Inventory             { ID id = ID(1);    using value_type = DecorateDoc::Inventory;  const char *name = "Inventory";  enum { tuplei = 1 };  using parent_type = Actor;       void (*reconcile_properties)(const DecorateDoc::Inventory &,    DecorateDoc::Inventory &)  = DecorateDoc::PropertyReconciler::DoInventoryProperties;   };
        struct Weapon                { ID id = ID(0);    using value_type = DecorateDoc::Weapon;     const char *name = "Weapon";     enum { tuplei = 0 };  using parent_type = Inventory;   void (*reconcile_properties)(const DecorateDoc::Weapon &,       DecorateDoc::Weapon &)     = DecorateDoc::PropertyReconciler::DoWeaponProperties;      };

        using Tuple = std::tuple<Weapon, Inventory, Actor>;
        using ActorList = DecorateDoc::ActorListImpl<Tuple, 0, 1, 2>;
    }

    template <typename ActorClass>
    struct ActorClassInfo
    {
    };

    template <>
    struct ActorClassInfo<Actor>
    {
        using class_type = Classes::Actor;
    };

    template <>
    struct ActorClassInfo<Inventory>
    {
        using class_type = Classes::Inventory;
    };

    template <>
    struct ActorClassInfo<Weapon>
    {
        using class_type = Classes::Weapon;
    };

    namespace ActionCalls
    {
        typedef DecorateDoc::RttiID ID;

        template <int N, class ClassType, typename Args>
        struct Base
        {
            ID            id              = ID(N);
            using         class_type      = ClassType;
            using         args_type       = Args;
        };

        struct NOP               : public Base<0,   Classes::Actor,         int> { };
        struct A_Look            : public Base<1,   Classes::Actor,         std::tuple<int,double,double,double,double,std::string>> { };
        struct A_Chase           : public Base<2,   Classes::Actor,         std::tuple<std::string,std::string,int>> { };
        struct A_FaceTarget      : public Base<3,   Classes::Actor,         std::tuple<double,double>> { };
        struct A_WolfAttack      : public Base<4,   Classes::Actor,         std::tuple<int,std::string,double,int,int,int,int,double>> { };
        struct A_Scream          : public Base<5,   Classes::Actor,         int> { };
        struct A_Fall            : public Base<6,   Classes::Actor,         int> { };
        struct A_JumpIf          : public Base<7,   Classes::Actor,         std::tuple<bool,std::string>> { };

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
            std::vector<Expr>               args;

            FuncDecl() : id(NOP().id)
            {
            }

            explicit FuncDecl(ID id_) : id(id_)
            {
            }
        };

        extern std::map<ID, FuncDecl> funcDecls;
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
            std::string           statelabel;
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

    namespace InventoryFlags
    {
        static const uint64_t alwayspickup    = (uint64_t)1 << 10;
        static const uint64_t autoactivate    = (uint64_t)1 << 11;
        static const uint64_t invbar          = (uint64_t)1 << 12;
    }

    namespace WeaponFlags
    {
        static const uint64_t alwaysgrin      = (uint64_t)1 << 13;
        static const uint64_t dontbob         = (uint64_t)1 << 14;
        static const uint64_t noalert         = (uint64_t)1 << 15;
        static const uint64_t noautofire      = (uint64_t)1 << 16;
        static const uint64_t nogrin          = (uint64_t)1 << 17;
    }

    template <typename T>
    class ActorProp
    {
        std::pair<bool, T> p;

    public:
        ActorProp() { }

        ActorProp(T x) : p(std::make_pair(true, x))
        {
        }

        ActorProp &operator=(T x)
        {
            p = std::make_pair(true, x);
            return *this;
        }

        operator T() const
        {
            return p.second;
        }

        bool isset(void) const
        {
            return p.first;
        }

        T &ref()
        {
            p.first = true;
            return p.second;
        }
    };

    template <typename T>
    class ActorSeqProp : public ActorProp<std::vector<T>>
    {
    public:
        using size_type = typename std::vector<T>::size_type;

        void push_back(const T &x)
        {
            this->ref().push_back(x);
        }

        T &back()
        {
            return this->ref().back();
        }

        T &operator[](size_type ind)
        {
            return this->ref()[ind];
        }

        void clear()
        {
            return this->ref().clear();
        }
    };

    class ClassPointer
    {
    public:
        Classes::ID      id;
        const Actor     *actor;

        ClassPointer() : actor(0)
        {
        }

        explicit ClassPointer(Classes::ID id_, const Actor *actor_) :
            id(id_), actor(actor_)
        {
        }
    };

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

        virtual ~Actor() { }

        Classes::ID                    classid;
        std::string                    name;
        ClassPointer                   basecls;
        ActorProp<int32_t>             health;
        ActorProp<int>                 height;
        ActorProp<fixed>               radius;
        ActorProp<int>                 points;
        ActorProp<uint16_t>            sighttime;
        ActorProp<uint8_t>             sightrandom;
        ActorProp<int32_t>             speed;
        ActorProp<int32_t>             runspeed;
        ActorSeqProp<DropItem>         dropitems;
        ActorProp<std::string>         attacksound;
        ActorProp<std::string>         deathsound;
        ActorProp<std::string>         secretdeathsound;
        ActorProp<std::string>         seesound;
        ActorProp<fixed>               missilefrequency;
        ActorProp<uint16_t>            minmissilechance;
        ActorProp<fixed>               meleerange;
        ActorProp<fixed>               scaleX;
        ActorProp<fixed>               scaleY;
        ActorProp<Expr>                damage;
        ActorProp<fixed>               projectilepassheight;
        ActorProp<uint16_t>            painchance;
        ActorSeqProp<Frame>            frames;
        ActorProp<Flags>               flags;
    };

    class Inventory : public Actor
    {
    public:
        ActorProp<unsigned int>  amount;
        ActorProp<unsigned int>  maxamount;
    };

    class Weapon : public Inventory
    {
    public:
        ActorProp<fixed>               yadjust;
    };

    class Document
    {
    public:
        Classes::ActorList     actors;
    };

    void parse(FILE *fp, Document &doc);
}

#endif
