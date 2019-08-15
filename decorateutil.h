#ifndef DECORATEUTIL_H
#define DECORATEUTIL_H

#include <set>
#include "decoratedoc.h"

namespace DecorateUtil
{
    using namespace DecorateDoc;

    namespace ActionCalls
    {
        using namespace DecorateDoc::ActionCalls;

        class ArgDeclMismatch : public std::exception
        {
        public:
            virtual const char *what() const throw() 
            {
                return "arg declaration mismatch!";
            }
        };

        template <typename DeclType, typename ArgType>
        void ValidateArgDeclVariadic(int declargnum, int argnum, ArgType arg)
        {
            if (declargnum == argnum && !std::is_same<DeclType, ArgType>::value)
                throw ArgDeclMismatch();
        }

        template <typename DeclType, typename ArgType, typename... Rest>
        void ValidateArgDeclVariadic(int declargnum, int argnum, ArgType arg, Rest... rest)
        {
            ValidateArgDeclVariadic<DeclType>(declargnum, argnum, arg);
            ValidateArgDeclVariadic<DeclType>(declargnum, argnum + 1, rest...);
        }

        template <typename DeclType, class Tuple, size_t... Is>
        void ValidateArgDeclImpl(int declargnum, int argnum, Tuple t, std::index_sequence<Is...>)
        {
            ValidateArgDeclVariadic<DeclType>(declargnum, argnum, std::get<Is>(t)...);
        }

        template <typename DeclType, class Tuple>
        void ValidateArgDecl(int declargnum, int argnum, Tuple t)
        {
            ValidateArgDeclImpl<DeclType>(declargnum, argnum, t, std::make_index_sequence<std::tuple_size<Tuple>::value>{});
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

        class UnexpectedClass : public std::exception
        {
        public:
            virtual const char *what() const throw() 
            {
                return "unexpected class!";
            }
        };
    }

    template <typename... Ti>
    class ClassVariant
    {
    public:
        using Tup = std::tuple<Ti&...>;
        Tup tup;

        ClassVariant(Ti&... t) : tup(t...)
        {
        }

        template <typename ClassType>
        typename std::tuple_element<ClassType::tuplei, Tup>::type &resolve(ClassType x)
        {
            return std::get<ClassType::tuplei>(tup);
        }

        template <typename T>
        void reset(T &t)
        {
            t = T();
        }

        template <typename T, typename... Rest>
        void reset(T &t, Rest&... rest)
        {
            reset(t);
            reset(rest...);
        }

        template <typename Args, size_t... Is>
        void resetImpl(Args &args, std::index_sequence<Is...>)
        {
            return reset(std::get<Is>(args)...);
        }

        void reset()
        {
            resetImpl(tup, std::make_index_sequence<std::tuple_size<Tup>::value>{});
        }
    };

    template <typename... Ti>
    ClassVariant<Ti...> MakeClassVariant(Ti&... t)
    {
        return ClassVariant<Ti...>(t...);
    }

    template <typename ClassType>
    const std::list<typename ClassType::value_type> &GetClassList(ClassType classtype, const Document &doc)
    {
        return doc.actors.resolve(classtype);
    }

    template <typename ClassType>
    ClassPointer LookupClass(const std::string name, const Document &doc)
    {
        const auto &v = GetClassList(ClassType(), doc);
        auto it = std::find_if(v.begin(), v.end(), [&](const typename ClassType::value_type &cls) -> bool {
            return cls.name == name;
        });
        return it != v.end() ? ClassPointer(ClassType().id, &(*it)) : ClassPointer();
    }

    void GetClassChain(const Actor &actor, std::vector<ClassPointer> &clsPointers);

    template <typename... Ti>
    struct ActorClsNamesVariadic
    {
        using Names = std::set<std::string>;
        using Tuple = std::tuple<std::pair<Ti, Names>...>;
        Tuple tup;

        template <typename T>
        void initNamesVariadic(T &x)
        {
            x.second.insert(x.second.begin(), x.first.name);
        }

        template <typename T, typename... Rest>
        void initNamesVariadic(T &x, Rest &... rest)
        {
            initNamesVariadic(x);
            initNamesVariadic(rest...);
        }

        template <typename Args, size_t... Is>
        void initNamesImpl(Args &args, std::index_sequence<Is...>)
        {
            initNamesVariadic(std::get<Is>(args)...);
        }

        ActorClsNamesVariadic()
        {
            initNamesImpl(tup, std::make_index_sequence<std::tuple_size<Tuple>::value>{});
        }

        template <typename T>
        Names &resolve(T classtype)
        {
            return std::get<T::tuplei>(tup).second;
        }
    };

    template <typename Tuple, size_t... Is>
    using ActorClsNamesImpl = ActorClsNamesVariadic<tuple_element_t<Is, Tuple>...>;

    namespace Classes
    {
        namespace docclasses = DecorateDoc::Classes;

        using NativePreparationTuple = docclasses::Tuple;
        using NonNativePreparationTuple = docclasses::Tuple;
        using Names = DecorateUtil::ActorClsNamesImpl<docclasses::Tuple, 0, 1, 2>;

        template <size_t I>
        using ValueOf = typename tuple_element_t<I, docclasses::Tuple>::value_type;

        using ValuePointerVariant = DecorateUtil::ClassVariant<ValueOf<0> *,
            ValueOf<1> *, ValueOf<2> *>;
    }

    class CannotFindActor : public std::exception
    {
    public:
        virtual const char *what() const throw() 
        {
            return "cannot find actor!";
        }
    };

    template <typename ClassType>
    const typename ClassType::value_type &GetActorByName(ClassType classtype, const std::string &name, const DecorateDoc::Document &doc)
    {
        const auto &li = doc.actors.resolve(classtype);
        auto it = std::find_if(li.begin(), li.end(), [&](const typename ClassType::value_type &x) -> bool {
            return (x.name == name);
        });
        if (it == li.end())
            throw CannotFindActor();
        return *it;
    }
}

#endif
