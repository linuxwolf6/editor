#ifndef DECORATECALL_H
#define DECORATECALL_H

#include "decoratedoc.h"

namespace DecorateObject
{
    class UnsupportedProperty : public std::exception
    {
    public:
        virtual const char *what() const throw() 
        {
            return "unsupported property!";
        }
    };

    template <typename T, typename Prop, typename R>
    void ReadProperty(const T &obj, Prop prop, R &result)
    {
        throw UnsupportedProperty();
    }

    class UnsupportedFunc : public std::exception
    {
    public:
        virtual const char *what() const throw() 
        {
            return "unsupported function!";
        }
    };

    template <typename T>
    void A_Look(
        T &          obj, 
        int          flags,
        double       minseedist,
        double       maxseedist,
        double       maxheardist,
        double       fov,
        std::string  state)
    {
        throw UnsupportedFunc();
    }
}

namespace DecorateDoc
{
    namespace Expressions
    {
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
        void Evaluate(const GetProperty::Expr &getproperty, const T &obj, R &result)
        {
            if (getproperty.id == GetProperty::Health().id)
                DecorateObject::ReadProperty(obj, GetProperty::Health(), result);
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
        R Evaluate(const Expr &expr, const T &obj, R &result)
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
            return result;
        }
    }

    namespace ActionCalls
    {
        template<typename S>
        struct signature;

        template<typename R, typename... Args>
        struct signature<R(Args...)>
        {
            using return_type = R;
            using argument_type = std::tuple<Args...>;
        };

        template <typename Args, typename T, typename ActionFunc>
        void Invoke1(T &obj, ActionFunc actionFunc, const std::vector<Expr> &exprs)
        {
            typename Args::argument_type args;

            actionFunc(
                obj,
                Evaluate(exprs[0], obj, std::get<0>(args))
                );
        }

        template <typename T>
        void Invoke(T &obj, A_Look func, const std::vector<Expr> &exprs)
        {
            Invoke6<decltype(DecorateObject::A_Look<T>              )>(obj, DecorateObject::A_Look<T>,          exprs);
        }

        template <typename T>
        void Invoke(T &obj, A_Chase func, const std::vector<Expr> &exprs)
        {
            std::string             melee;
            std::string             missile;
            int                     flags;

            DecorateObject::A_Chase(
                obj,
                Evaluate(exprs[0], obj, flags),
                Evaluate(exprs[1], obj, minseedist),
                Evaluate(exprs[2], obj, maxseedist),
                Evaluate(exprs[3], obj, maxheardist),
                Evaluate(exprs[4], obj, fov),
                Evaluate(exprs[5], obj, state)
                );
        }

        inline void InitDefaultArgs(FuncCall &funcCall, const std::vector<ActionArgs> &args)
        {
            while (exprs.size() < args.size())
            {
                funcCall.exprs.push_back(Expr());
                args[funcCall.exprs.size()].InitDefault(funcCall.exprs.back());
            }
        }

        template <typename T, typename ActionCall>
        void Invoke(FuncCall funcCall, T &obj, ActionCall actionCall)
        {
            if (funcCall.id == actionCall.id)
            {
                InitDefaultArgs(funcCall, funcDecls[actionCall.id].args);
                Invoke(obj, actionCall, funcCall.exprs);
            }
        }

        template <typename T>
        void Invoke(FuncCall funcCall, T &obj)
        {
            Invoke(funcCall, obj, NOP());
            Invoke(funcCall, obj, A_Look());
            Invoke(funcCall, obj, A_Chase());
            Invoke(funcCall, obj, A_FaceTarget());
            Invoke(funcCall, obj, A_WolfAttack());
            Invoke(funcCall, obj, A_Scream());
            Invoke(funcCall, obj, A_Fall());
            Invoke(funcCall, obj, A_JumpIf());
        }
    }
}

#endif


#include <iostream>
#include <type_traits>
#include <tuple>
#include <utility>

template <std::size_t I, class T>
using tuple_element_t = typename std::tuple_element<I, T>::type;

template <typename T, typename Args>
void A_Look(T &obj, Args args)
{
	int foo;
	double bar;
	std::tie(foo,bar) = args;
    std::cout << obj.foo << " " << foo << " " << bar << std::endl;
}

template <typename T>
std::tuple<T> Transform(T t)
{
	t = 1;
	return std::make_tuple(t);
}

template <typename T, typename... Rest>
std::tuple<T, Rest...> Transform(T t, Rest... rest)
{
	return std::tuple_cat(Transform(t), Transform(rest...));
}

template <typename A0>
std::tuple<A0> Transform(const std::tuple<A0> &args)
{
	return Transform(std::get<0>(args));
}

template <typename A0, typename A1>
std::tuple<A0, A1> Transform(const std::tuple<A0, A1> &args)
{
	return Transform(std::get<0>(args), std::get<1>(args));
}

template <typename T, typename ActionFunc, typename Args>
void Invoke(T &obj, ActionFunc actionFunc, Args args)
{
	args = Transform(args);

	actionFunc(
		obj, 
		args
		);
}

class Obj
{
public:
	int foo = 1;
};

int main(int argc, char **argv)
{
    Obj obj;
	{
		using Tup = std::tuple<int,double>;
		Invoke(obj, A_Look<Obj, Tup>, Tup());
	}
    return 0;
}
