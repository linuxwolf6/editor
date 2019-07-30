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

    template <typename T, typename Args>
    void A_Look(T &obj, Args args)
    {
        throw UnsupportedFunc();
    }

    template <typename T, typename Args>
    void A_Chase(T &obj, Args args)
    {
        throw UnsupportedFunc();
    }

    template <typename T, typename Args>
    void A_FaceTarget(T &obj, Args args)
    {
        throw UnsupportedFunc();
    }

    template <typename T, typename Args>
    void A_WolfAttack(T &obj, Args args)
    {
        throw UnsupportedFunc();
    }

    template <typename T>
    void A_Scream(T &obj)
    {
        throw UnsupportedFunc();
    }

    template <typename T>
    void A_Fall(T &obj)
    {
        throw UnsupportedFunc();
    }

    template <typename T, typename Args>
    void A_JumpIf(T &obj, Args args)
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
        template <typename Value, typename T>
        std::tuple<Value> Transform(const T &obj, const std::vector<Expr> &exprs, Value value)
        {
            return std::make_tuple(exprs.size() > 0 ? Evaluate(exprs[0], obj, value) : value);
        }

        template <typename Value, typename T, typename... Rest>
        std::tuple<Value, Rest...> Transform(const T &obj, const std::vector<Expr> &exprs, Value value, Rest... rest)
        {
            std::vector<Expr> restexprs;
            if (exprs.size() > 1)
                restexprs.insert(restexprs.begin(), exprs.begin() + 1, exprs.end());

            return std::tuple_cat(Transform(obj, exprs, value),
                Transform(obj, restexprs, rest...));
        }

        template <typename T, typename A0>
        std::tuple<A0> Transform(const T &obj, const std::vector<Expr> &exprs, const std::tuple<A0> &args)
        {
            return Transform(obj, exprs, std::get<0>(args));
        }

        template <typename A0, typename A1>
        std::tuple<A0, A1> Transform(const T &obj, const std::vector<Expr> &exprs, const std::tuple<A0, A1> &args)
        {
            return Transform(obj, exprs, std::get<0>(args), std::get<1>(args));
        }

        template <typename A0, typename A1, typename A2>
        std::tuple<A0, A1, A2> Transform(const T &obj, const std::vector<Expr> &exprs, const std::tuple<A0, A1, A2> &args)
        {
            return Transform(obj, exprs, std::get<0>(args), std::get<1>(args), std::get<2>(args));
        }

        template <typename A0, typename A1, typename A2, typename A3>
        std::tuple<A0, A1, A2, A3> Transform(const T &obj, const std::vector<Expr> &exprs, const std::tuple<A0, A1, A2, A3> &args)
        {
            return Transform(obj, exprs, std::get<0>(args), std::get<1>(args), std::get<2>(args), std::get<3>(args));
        }

        template <typename A0, typename A1, typename A2, typename A3, typename A4>
        std::tuple<A0, A1, A2, A3, A4> Transform(const T &obj, const std::vector<Expr> &exprs, const std::tuple<A0, A1, A2, A3, A4> &args)
        {
            return Transform(obj, exprs, std::get<0>(args), std::get<1>(args), std::get<2>(args), std::get<3>(args), std::get<4>(args));
        }

        template <typename A0, typename A1, typename A2, typename A3, typename A4, typename A5>
        std::tuple<A0, A1, A2, A3, A4, A5> Transform(const T &obj, const std::vector<Expr> &exprs, const std::tuple<A0, A1, A2, A3, A4, A5> &args)
        {
            return Transform(obj, exprs, std::get<0>(args), std::get<1>(args), std::get<2>(args), std::get<3>(args), std::get<4>(args), std::get<5>(args));
        }

        template <typename A0, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6>
        std::tuple<A0, A1, A2, A3, A4, A5, A6> Transform(const T &obj, const std::vector<Expr> &exprs, const std::tuple<A0, A1, A2, A3, A4, A5, A6> &args)
        {
            return Transform(obj, exprs, std::get<0>(args), std::get<1>(args), std::get<2>(args), std::get<3>(args), std::get<4>(args), std::get<5>(args), std::get<6>(args));
        }

        template <typename A0, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7>
        std::tuple<A0, A1, A2, A3, A4, A5, A6, A7> Transform(const T &obj, const std::vector<Expr> &exprs, const std::tuple<A0, A1, A2, A3, A4, A5, A6, A7> &args)
        {
            return Transform(obj, exprs, std::get<0>(args), std::get<1>(args), std::get<2>(args), std::get<3>(args), std::get<4>(args), std::get<5>(args), std::get<6>(args), std::get<7>(args));
        }

        template <typename A0, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8>
        std::tuple<A0, A1, A2, A3, A4, A5, A6, A7, A8> Transform(const T &obj, const std::vector<Expr> &exprs, const std::tuple<A0, A1, A2, A3, A4, A5, A6, A7, A8> &args)
        {
            return Transform(obj, exprs, std::get<0>(args), std::get<1>(args), std::get<2>(args), std::get<3>(args), std::get<4>(args), std::get<5>(args), std::get<6>(args), std::get<7>(args), std::get<8>(args));
        }

        template <typename A0, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9>
        std::tuple<A0, A1, A2, A3, A4, A5, A6, A7, A8, A9> Transform(const T &obj, const std::vector<Expr> &exprs, const std::tuple<A0, A1, A2, A3, A4, A5, A6, A7, A8, A9> &args)
        {
            return Transform(obj, exprs, std::get<0>(args), std::get<1>(args), std::get<2>(args), std::get<3>(args), std::get<4>(args), std::get<5>(args), std::get<6>(args), std::get<7>(args), std::get<8>(args), std::get<9>(args));
        }

        template <typename T, typename ActionFunc, typename Args>
        void Invoke(T &obj, const std::vector<Expr> &exprs, ActionFunc actionFunc, Args args)
        {
            args = Transform(obj, exprs, args);

            actionFunc(
                obj, 
                args
                );
        }

        template <typename T>
        void Invoke(T &obj, NOP func, const std::vector<Expr> &exprs)
        {
        }

        template <typename T>
        void Invoke(T &obj, A_Look func, const std::vector<Expr> &exprs)
        {
            using Tup = A_Look::args_type;
            Invoke(obj, exprs, DecorateObject::A_Look<T, Tup>, Tup());
        }

        template <typename T>
        void Invoke(T &obj, A_Chase func, const std::vector<Expr> &exprs)
        {
            using Tup = A_Chase::args_type;
            Invoke(obj, exprs, DecorateObject::A_Chase<T, Tup>, Tup());
        }

        template <typename T>
        void Invoke(T &obj, A_FaceTarget func, const std::vector<Expr> &exprs)
        {
            using Tup = A_FaceTarget::args_type;
            Invoke(obj, exprs, DecorateObject::A_FaceTarget<T, Tup>, Tup());
        }

        template <typename T>
        void Invoke(T &obj, A_WolfAttack func, const std::vector<Expr> &exprs)
        {
            using Tup = A_WolfAttack::args_type;
            Invoke(obj, exprs, DecorateObject::A_WolfAttack<T, Tup>, Tup());
        }

        template <typename T>
        void Invoke(T &obj, A_Scream func, const std::vector<Expr> &exprs)
        {
            DecorateObject::A_Scream(obj);
        }

        template <typename T>
        void Invoke(T &obj, A_Fall func, const std::vector<Expr> &exprs)
        {
            DecorateObject::A_Fall(obj);
        }

        template <typename T>
        void Invoke(T &obj, A_JumpIf func, const std::vector<Expr> &exprs)
        {
            using Tup = A_JumpIf::args_type;
            Invoke(obj, exprs, DecorateObject::A_JumpIf<T, Tup>, Tup());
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
            //Invoke(funcCall, obj, NOP());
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
