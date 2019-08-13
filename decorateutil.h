#ifndef DECORATEUTIL_H
#define DECORATEUTIL_H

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

	template <typename T1, typename T2, typename T3>
	class ClassVariant
	{
	public:
		T1 &actor;
		T2 &inventory;
		T3 &weapon;

		ClassVariant(T1 &actor_, T2 &inventory_, T3 &weapon_) :
			actor(actor_), inventory(inventory_), weapon(weapon_)
		{
		}

		T1 &resolve(Classes::Actor x)
		{
			return actor;
		}

		T2 &resolve(Classes::Inventory x)
		{
			return inventory;
		}

		T3 &resolve(Classes::Weapon x)
		{
			return weapon;
		}
	};

	template <typename T1, typename T2, typename T3>
	ClassVariant<T1,T2,T3> MakeClassVariant(T1 &actor, T2 &inventory, T3 &weapon)
	{
		return ClassVariant<T1,T2,T3>(actor,inventory,weapon);
	}

    template <typename ClassType>
    const std::list<typename ClassType::value_type> &GetClassList(ClassType classtype, const Document &doc)
    {
        auto varactors = DecorateUtil::MakeClassVariant(doc.actors, doc.inventorys, doc.weapons);
        return varactors.resolve(classtype);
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

        template <typename ClassType>
        void DoActor(ClassType classtype,
            const typename ClassType::value_type &actor,  
            typename ClassType::value_type &res)
        {
            auto var = MakeClassVariant(DoActorProperties, DoInventoryProperties, DoWeaponProperties);
            var.resolve(classtype)(actor, res);
        }
    }
}

#endif
