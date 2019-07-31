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

    template <typename ActionCall, typename T, typename Args>
    void ActionHandler(ActionCall func, T &obj, Args args)
    {
        throw UnsupportedFunc();
    }
}

namespace DecorateDoc
{
    namespace Values
    {
        namespace BinaryOperator
        {
            struct Add        { };
            struct Subtract   { };
            struct Multiply   { };
            struct Divide     { };
            struct BitwiseOR  { };
            struct BitwiseAND { };
        }

        class UnsupportedOperation : public std::exception
        {
        public:
            virtual const char *what() const throw() 
            {
                return "unsupported operation!";
            }
        };

        template <typename Result, typename Left, typename Right, typename Op>
        Result RunBinaryOp(Left left, Right right, Op op)
        {
            throw UnsupportedOperation();
        }

        inline const Value operator+(const Value &left, const Value &right)
        {
            return RunBinaryOp(left, right, BinaryOperator::Add());
        }

        inline const Value operator-(const Value &left, const Value &right)
        {
            return RunBinaryOp(left, right, BinaryOperator::Subtract());
        }

        inline const Value operator*(const Value &left, const Value &right)
        {
            return RunBinaryOp(left, right, BinaryOperator::Multiply());
        }

        inline const Value operator/(const Value &left, const Value &right)
        {
            return RunBinaryOp(left, right, BinaryOperator::Divide());
        }

        inline const Value operator|(const Value &left, const Value &right)
        {
            return RunBinaryOp(left, right, BinaryOperator::BitwiseOR());
        }

        inline const Value operator&(const Value &left, const Value &right)
        {
            return RunBinaryOp(left, right, BinaryOperator::BitwiseAND());
        }

        inline const Value operator-(const Value &operand)
        {
            return RunUnaryOp(left, right, UnaryOperator::Negate());
        }
    }

    namespace Expressions
    {
        namespace values = DecorateDoc::Values;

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
        void Evaluate(const values::Value &value, const T &obj, R &result)
        {
            result = value;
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
            else if (expr.value)
                Evaluate(*(expr.value), obj, result);
            // add more expressions here..
            return result;
        }

        template <typename T, typename R>
        R EvaluatePrim(const Expr &expr, const T &obj, R &result)
        {
            values::Value resultValue;
            Evaluate(expr, obj, resultValue);
            resultValue.convertToPrim(result);
            return result;
        }
    }

    namespace ActionCalls
    {
        template <typename Value, typename T>
        std::tuple<Value> Transform(const T &obj, const std::vector<Expr> &exprs, Value value)
        {
            return std::make_tuple(exprs.size() > 0 ? EvaluatePrim(exprs[0], obj, value) : value);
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

        template <typename T, typename A0, typename A1>
        std::tuple<A0, A1> Transform(const T &obj, const std::vector<Expr> &exprs, const std::tuple<A0, A1> &args)
        {
            return Transform(obj, exprs, std::get<0>(args), std::get<1>(args));
        }

        template <typename T, typename A0, typename A1, typename A2>
        std::tuple<A0, A1, A2> Transform(const T &obj, const std::vector<Expr> &exprs, const std::tuple<A0, A1, A2> &args)
        {
            return Transform(obj, exprs, std::get<0>(args), std::get<1>(args), std::get<2>(args));
        }

        template <typename T, typename A0, typename A1, typename A2, typename A3>
        std::tuple<A0, A1, A2, A3> Transform(const T &obj, const std::vector<Expr> &exprs, const std::tuple<A0, A1, A2, A3> &args)
        {
            return Transform(obj, exprs, std::get<0>(args), std::get<1>(args), std::get<2>(args), std::get<3>(args));
        }

        template <typename T, typename A0, typename A1, typename A2, typename A3, typename A4>
        std::tuple<A0, A1, A2, A3, A4> Transform(const T &obj, const std::vector<Expr> &exprs, const std::tuple<A0, A1, A2, A3, A4> &args)
        {
            return Transform(obj, exprs, std::get<0>(args), std::get<1>(args), std::get<2>(args), std::get<3>(args), std::get<4>(args));
        }

        template <typename T, typename A0, typename A1, typename A2, typename A3, typename A4, typename A5>
        std::tuple<A0, A1, A2, A3, A4, A5> Transform(const T &obj, const std::vector<Expr> &exprs, const std::tuple<A0, A1, A2, A3, A4, A5> &args)
        {
            return Transform(obj, exprs, std::get<0>(args), std::get<1>(args), std::get<2>(args), std::get<3>(args), std::get<4>(args), std::get<5>(args));
        }

        template <typename T, typename A0, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6>
        std::tuple<A0, A1, A2, A3, A4, A5, A6> Transform(const T &obj, const std::vector<Expr> &exprs, const std::tuple<A0, A1, A2, A3, A4, A5, A6> &args)
        {
            return Transform(obj, exprs, std::get<0>(args), std::get<1>(args), std::get<2>(args), std::get<3>(args), std::get<4>(args), std::get<5>(args), std::get<6>(args));
        }

        template <typename T, typename A0, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7>
        std::tuple<A0, A1, A2, A3, A4, A5, A6, A7> Transform(const T &obj, const std::vector<Expr> &exprs, const std::tuple<A0, A1, A2, A3, A4, A5, A6, A7> &args)
        {
            return Transform(obj, exprs, std::get<0>(args), std::get<1>(args), std::get<2>(args), std::get<3>(args), std::get<4>(args), std::get<5>(args), std::get<6>(args), std::get<7>(args));
        }

        template <typename T, typename A0, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8>
        std::tuple<A0, A1, A2, A3, A4, A5, A6, A7, A8> Transform(const T &obj, const std::vector<Expr> &exprs, const std::tuple<A0, A1, A2, A3, A4, A5, A6, A7, A8> &args)
        {
            return Transform(obj, exprs, std::get<0>(args), std::get<1>(args), std::get<2>(args), std::get<3>(args), std::get<4>(args), std::get<5>(args), std::get<6>(args), std::get<7>(args), std::get<8>(args));
        }

        template <typename T, typename A0, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9>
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

        template <typename T, typename ActionCall>
        void Invoke(T &obj, ActionCall actionCall, const std::vector<Expr> &exprs)
        {
            using Tup = typename ActionCall::args_type;
            auto args = Transform(obj, exprs, Tup());
            DecorateObject::ActionHandler(actionCall, obj, args);
        }

        inline void InitDefaultArgs(FuncCall &funcCall, const std::vector<Values::Value> &args)
        {
            while (funcCall.exprs.size() < args.size())
            {
                funcCall.exprs.push_back(Expr(args[funcCall.exprs.size()]));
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

        template <typename T, typename ActionCall>
        void InvokeNoArgs(FuncCall funcCall, T &obj, ActionCall actionCall)
        {
            if (funcCall.id == actionCall.id)
                DecorateObject::ActionHandler(actionCall, obj, std::make_tuple());
        }

        template <typename T>
        void Invoke(FuncCall funcCall, T &obj)
        {
            //Invoke        (funcCall, obj, NOP());
            Invoke        (funcCall, obj, A_Look());
            Invoke        (funcCall, obj, A_Chase());
            Invoke        (funcCall, obj, A_FaceTarget());
            Invoke        (funcCall, obj, A_WolfAttack());
            InvokeNoArgs  (funcCall, obj, A_Scream());
            InvokeNoArgs  (funcCall, obj, A_Fall());
            Invoke        (funcCall, obj, A_JumpIf());
        }
    }
}

#endif
