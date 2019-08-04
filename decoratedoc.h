#ifndef DECORATEDOC_H
#define DECORATEDOC_H

#include <algorithm>
#include <functional>
#include <string>
#include <vector>
#include <memory>
#include <map>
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

    typedef std::vector<DropItem> DropItems;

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

        template <typename VT>
        typename VT::native_type &getNativeRef(Value value)
        {
            return std::dynamic_pointer_cast<
                Concrete::Value<typename VT::native_type>>(value.pimpl)->val;
        }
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
            std::vector<Expr>               args;

            FuncDecl() : id(NOP().id)
            {
            }

            explicit FuncDecl(ID id_) : id(id_)
            {
            }
        };

        class ArgDeclMismatch : public std::exception
        {
        public:
            virtual const char *what() const throw() 
            {
                return "arg declaration mismatch!";
            }
        };

        template <typename DeclType, typename ArgType>
        void ValidateArgDecl(int declargnum, int argnum, ArgType arg)
        {
            if (declargnum == argnum && !std::is_same<DeclType, ArgType>::value)
                throw ArgDeclMismatch();
        }

        template <typename DeclType, typename ArgType, typename... Rest>
        void ValidateArgDecl(int declargnum, int argnum, ArgType arg, Rest... rest)
        {
            ValidateArgDecl<DeclType>(declargnum, argnum, arg);
            ValidateArgDecl<DeclType>(declargnum, argnum + 1, rest...);
        }

        template <typename DeclType, typename A0>
        void ValidateArgDecl(int declargnum, int argnum, const std::tuple<A0> &args)
        {
            ValidateArgDecl<DeclType>(declargnum, argnum, std::get<0>(args));
        }

        template <typename DeclType, typename A0, typename A1>
        void ValidateArgDecl(int declargnum, int argnum, const std::tuple<A0, A1> &args)
        {
            ValidateArgDecl<DeclType>(declargnum, argnum, std::get<0>(args), std::get<1>(args));
        }

        template <typename DeclType, typename A0, typename A1, typename A2>
        void ValidateArgDecl(int declargnum, int argnum, const std::tuple<A0, A1, A2> &args)
        {
            ValidateArgDecl<DeclType>(declargnum, argnum, std::get<0>(args), std::get<1>(args), std::get<2>(args));
        }

        template <typename DeclType, typename A0, typename A1, typename A2, typename A3>
        void ValidateArgDecl(int declargnum, int argnum, const std::tuple<A0, A1, A2, A3> &args)
        {
            ValidateArgDecl<DeclType>(declargnum, argnum, std::get<0>(args), std::get<1>(args), std::get<2>(args), std::get<3>(args));
        }

        template <typename DeclType, typename A0, typename A1, typename A2, typename A3, typename A4>
        void ValidateArgDecl(int declargnum, int argnum, const std::tuple<A0, A1, A2, A3, A4> &args)
        {
            ValidateArgDecl<DeclType>(declargnum, argnum, std::get<0>(args), std::get<1>(args), std::get<2>(args), std::get<3>(args), std::get<4>(args));
        }

        template <typename DeclType, typename A0, typename A1, typename A2, typename A3, typename A4, typename A5>
        void ValidateArgDecl(int declargnum, int argnum, const std::tuple<A0, A1, A2, A3, A4, A5> &args)
        {
            ValidateArgDecl<DeclType>(declargnum, argnum, std::get<0>(args), std::get<1>(args), std::get<2>(args), std::get<3>(args), std::get<4>(args), std::get<5>(args));
        }

        template <typename DeclType, typename A0, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6>
        void ValidateArgDecl(int declargnum, int argnum, const std::tuple<A0, A1, A2, A3, A4, A5, A6> &args)
        {
            ValidateArgDecl<DeclType>(declargnum, argnum, std::get<0>(args), std::get<1>(args), std::get<2>(args), std::get<3>(args), std::get<4>(args), std::get<5>(args), std::get<6>(args));
        }

        template <typename DeclType, typename A0, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7>
        void ValidateArgDecl(int declargnum, int argnum, const std::tuple<A0, A1, A2, A3, A4, A5, A6, A7> &args)
        {
            ValidateArgDecl<DeclType>(declargnum, argnum, std::get<0>(args), std::get<1>(args), std::get<2>(args), std::get<3>(args), std::get<4>(args), std::get<5>(args), std::get<6>(args), std::get<7>(args));
        }

        template <typename DeclType, typename A0, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8>
        void ValidateArgDecl(int declargnum, int argnum, const std::tuple<A0, A1, A2, A3, A4, A5, A6, A7, A8> &args)
        {
            ValidateArgDecl<DeclType>(declargnum, argnum, std::get<0>(args), std::get<1>(args), std::get<2>(args), std::get<3>(args), std::get<4>(args), std::get<5>(args), std::get<6>(args), std::get<7>(args), std::get<8>(args));
        }

        template <typename DeclType, typename A0, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9>
        void ValidateArgDecl(int declargnum, int argnum, const std::tuple<A0, A1, A2, A3, A4, A5, A6, A7, A8, A9> &args)
        {
            ValidateArgDecl<DeclType>(declargnum, argnum, std::get<0>(args), std::get<1>(args), std::get<2>(args), std::get<3>(args), std::get<4>(args), std::get<5>(args), std::get<6>(args), std::get<7>(args), std::get<8>(args), std::get<9>(args));
        }

        template <typename ArgType>
        void ValidateArgDecl(const FuncDecl &funcDecl)
        {
            static const std::map<ID, std::function<void(const FuncDecl &funcDecl)>> m =
            {
                { A_Look().id,          [](const FuncDecl &funcDecl) { ValidateArgDecl<ArgType>(funcDecl.args.size(), 0, A_Look::args_type()); } },
                { A_Chase().id,         [](const FuncDecl &funcDecl) { ValidateArgDecl<ArgType>(funcDecl.args.size(), 0, A_Chase::args_type()); } },
                { A_FaceTarget().id,    [](const FuncDecl &funcDecl) { ValidateArgDecl<ArgType>(funcDecl.args.size(), 0, A_FaceTarget::args_type()); } },
                { A_WolfAttack().id,    [](const FuncDecl &funcDecl) { ValidateArgDecl<ArgType>(funcDecl.args.size(), 0, A_WolfAttack::args_type()); } },
                { A_JumpIf().id,        [](const FuncDecl &funcDecl) { ValidateArgDecl<ArgType>(funcDecl.args.size(), 0, A_JumpIf::args_type()); } },
            };
            auto it = m.find(funcDecl.id);
            if (it != m.end())
                it->second(funcDecl);
        }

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
        fixed                projectilepassheight;
        uint16_t             painchance;
        std::vector<Frame>   frames;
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
