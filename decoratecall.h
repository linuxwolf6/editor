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
        template <typename Left, typename Right>
        struct Coerced
        {
            typedef Left result_type;
        };

        template <>
        struct Coerced<int, double>
        {
            typedef double result_type;
        };

        template <>
        struct Coerced<bool, int>
        {
            typedef int result_type;
        };

        template <typename Left>
        struct Coerced<Left, std::string>
        {
            typedef std::string result_type;
        };

        class CannotCoerce : public std::exception
        {
        public:
            virtual const char *what() const throw() 
            {
                return "cannot coerce values!";
            }
        };

        template <typename SourceType, typename T>
        void CoerceNative(SourceType sourceValue, T &x)
        {
            throw CannotCoerce();
        }

        void CoerceNative(double sourceValue, double &x);
        void CoerceNative(int sourceValue, int &x);
        void CoerceNative(bool sourceValue, bool &x);
        void CoerceNative(std::string sourceValue, std::string &x);
        void CoerceNative(int sourceValue, double &x);
        void CoerceNative(double sourceValue, int &x);
        void CoerceNative(int sourceValue, bool &x);
        void CoerceNative(bool sourceValue, int &x);

        void CoerceNative(double sourceValue, std::string &x);
        void CoerceNative(int sourceValue, std::string &x);
        void CoerceNative(bool sourceValue, std::string &x);

        template <typename T>
        void Coerce(Value value, T &x)
        {
            static const std::map<ID, std::function<void(const Value &, T &)>> m =
            {
                { DNum().id,       [](const Value &value, T &x) { CoerceNative(getNativeRef<DNum>(value), x); } },
                { Num().id,        [](const Value &value, T &x) { CoerceNative(getNativeRef<Num>(value), x); } },
                { String().id,     [](const Value &value, T &x) { CoerceNative(getNativeRef<String>(value), x); } },
                { Bool().id,       [](const Value &value, T &x) { CoerceNative(getNativeRef<Bool>(value), x); } },
            };
            auto it = m.find(value.id);
            if (it != m.end())
                it->second(value, x);
        }
    }

    namespace Expressions
    {
        namespace values = DecorateDoc::Values;

        class UnsupportedOperation : public std::exception
        {
        public:
            virtual const char *what() const throw() 
            {
                return "unsupported operation!";
            }
        };

        //
        // R is DecorateDoc::Values::Value
        //

        template <typename T, typename R>
        void Evaluate(const Concrete::Random &random, const T &obj, R &result)
        {
            result = values::Value(RANDFUNC(random.min, random.max));
        }

        template <typename Op, typename NT>
        NT BinaryOpNative(Op op, const NT &left, const NT &right)
        {
            throw UnsupportedOperation();
        }

        double BinaryOpNative(BinaryOperators::Add op, const double &left, const double &right)
        {
            return left + right;
        }

        int BinaryOpNative(BinaryOperators::Add op, const int &left, const int &right)
        {
            return left + right;
        }

        std::string BinaryOpNative(BinaryOperators::Add op, const std::string &left, const std::string &right)
        {
            return left + right;
        }

        double BinaryOpNative(BinaryOperators::Subtract op, const double &left, const double &right)
        {
            return left - right;
        }

        int BinaryOpNative(BinaryOperators::Subtract op, const int &left, const int &right)
        {
            return left - right;
        }

        double BinaryOpNative(BinaryOperators::Multiply op, const double &left, const double &right)
        {
            return left * right;
        }

        int BinaryOpNative(BinaryOperators::Multiply op, const int &left, const int &right)
        {
            return left * right;
        }

        double BinaryOpNative(BinaryOperators::Divide op, const double &left, const double &right)
        {
            return left / right;
        }

        int BinaryOpNative(BinaryOperators::Divide op, const int &left, const int &right)
        {
            return left / right;
        }

        int BinaryOpNative(BinaryOperators::BitwiseAND op, const int &left, const int &right)
        {
            return left & right;
        }

        bool BinaryOpNative(BinaryOperators::BitwiseAND op, const bool &left, const bool &right)
        {
            return left && right;
        }

        int BinaryOpNative(BinaryOperators::BitwiseOR op, const int &left, const int &right)
        {
            return left | right;
        }

        bool BinaryOpNative(BinaryOperators::BitwiseOR op, const bool &left, const bool &right)
        {
            return left || right;
        }

        template <typename Op, typename NT>
        NT UnaryOpNative(Op op, const NT &operand)
        {
            throw UnsupportedOperation();
        }

        double UnaryOpNative(UnaryOperators::Negate op, const double &operand)
        {
            return -operand;
        }

        int UnaryOpNative(UnaryOperators::Negate op, const int &operand)
        {
            return -operand;
        }

        bool UnaryOpNative(UnaryOperators::Negate op, const bool &operand)
        {
            return !operand;
        }

        template <int I, int J, typename Op>
        void BinaryOpCoerce(Op op, const values::Value &left, const values::Value &right, values::Value &result)
        {
            values::tup_t lefttup;
            left.fillTup(lefttup);

            values::tup_t righttup;
            right.fillTup(righttup);

            using left_type = typename std::tuple_element<I, values::tup_t>::type;
            using right_type = typename std::tuple_element<J, values::tup_t>::type;

            using coerced_type = typename values::Coerced<left_type, right_type>::result_type;

            coerced_type coerced_left, coerced_right;
            values::Coerce(left, coerced_left);
            values::Coerce(right, coerced_right);

            auto resultNative = BinaryOpNative(op, coerced_left, coerced_right);
            result = values::Value(resultNative);
        }

        template <int I, typename Op>
        void UnaryOpCoerce(Op op, const values::Value &operand, values::Value &result)
        {
            values::tup_t operandtup;
            operand.fillTup(operandtup);

            using operand_type = typename std::tuple_element<I, values::tup_t>::type;
            using coerced_type = operand_type;

            coerced_type coerced_operand;
            values::Coerce(operand, coerced_operand);

            auto resultNative = UnaryOpNative(op, coerced_operand);
            result = values::Value(resultNative);
        }

        template <typename Op>
        void BinaryOpPerm(Op op, const values::Value &left, const values::Value &right, values::Value &result)
        {
            using binopfn = std::function<void(const values::Value &, const values::Value &, values::Value &)>;
            using ID = values::ID;
            static const std::map<std::pair<ID,ID>, binopfn> m = {
                { { ID(0),ID(0) }, [op](const values::Value &left, const values::Value &right, values::Value &result) { BinaryOpCoerce<0,0>(op, left, right, result); } },
                { { ID(0),ID(1) }, [op](const values::Value &left, const values::Value &right, values::Value &result) { BinaryOpCoerce<0,1>(op, left, right, result); } },
                { { ID(0),ID(2) }, [op](const values::Value &left, const values::Value &right, values::Value &result) { BinaryOpCoerce<0,2>(op, left, right, result); } },
                { { ID(0),ID(3) }, [op](const values::Value &left, const values::Value &right, values::Value &result) { BinaryOpCoerce<0,3>(op, left, right, result); } },
                { { ID(1),ID(0) }, [op](const values::Value &left, const values::Value &right, values::Value &result) { BinaryOpCoerce<1,0>(op, left, right, result); } },
                { { ID(1),ID(1) }, [op](const values::Value &left, const values::Value &right, values::Value &result) { BinaryOpCoerce<1,1>(op, left, right, result); } },
                { { ID(1),ID(2) }, [op](const values::Value &left, const values::Value &right, values::Value &result) { BinaryOpCoerce<1,2>(op, left, right, result); } },
                { { ID(1),ID(3) }, [op](const values::Value &left, const values::Value &right, values::Value &result) { BinaryOpCoerce<1,3>(op, left, right, result); } },
                { { ID(2),ID(0) }, [op](const values::Value &left, const values::Value &right, values::Value &result) { BinaryOpCoerce<2,0>(op, left, right, result); } },
                { { ID(2),ID(1) }, [op](const values::Value &left, const values::Value &right, values::Value &result) { BinaryOpCoerce<2,1>(op, left, right, result); } },
                { { ID(2),ID(2) }, [op](const values::Value &left, const values::Value &right, values::Value &result) { BinaryOpCoerce<2,2>(op, left, right, result); } },
                { { ID(2),ID(3) }, [op](const values::Value &left, const values::Value &right, values::Value &result) { BinaryOpCoerce<2,3>(op, left, right, result); } },
                { { ID(3),ID(0) }, [op](const values::Value &left, const values::Value &right, values::Value &result) { BinaryOpCoerce<3,0>(op, left, right, result); } },
                { { ID(3),ID(1) }, [op](const values::Value &left, const values::Value &right, values::Value &result) { BinaryOpCoerce<3,1>(op, left, right, result); } },
                { { ID(3),ID(2) }, [op](const values::Value &left, const values::Value &right, values::Value &result) { BinaryOpCoerce<3,2>(op, left, right, result); } },
                { { ID(3),ID(3) }, [op](const values::Value &left, const values::Value &right, values::Value &result) { BinaryOpCoerce<3,3>(op, left, right, result); } },
            };
            auto it = m.find(std::make_pair(left.id, right.id));
            if (it != m.end())
                it->second(left, right, result);
        }

        template <typename Op>
        void UnaryOpPerm(Op op, const values::Value &operand, values::Value &result)
        {
            using unopfn = std::function<void(const values::Value &, values::Value &)>;
            using ID = values::ID;
            static const std::map<ID, unopfn> m = {
                { ID(0), [op](const values::Value &operand, values::Value &result) { UnaryOpCoerce<0>(op, operand, result); } },
                { ID(1), [op](const values::Value &operand, values::Value &result) { UnaryOpCoerce<1>(op, operand, result); } },
                { ID(2), [op](const values::Value &operand, values::Value &result) { UnaryOpCoerce<2>(op, operand, result); } },
                { ID(3), [op](const values::Value &operand, values::Value &result) { UnaryOpCoerce<3>(op, operand, result); } },
            };
            auto it = m.find(operand.id);
            if (it != m.end())
                it->second(operand, result);
        }

        template <typename T, typename R>
        void Evaluate(const Concrete::BinaryOp &binary, const T &obj, R &result)
        {
            R left, right;
            Evaluate(binary.left, obj, left);
            Evaluate(binary.right, obj, right);

            static const std::map<BinaryOperators::ID, std::function<void(const R &, const R &, R &)>> m =
            {
                { BinaryOperators::Add().id,            [](const R &left, const R &right, R &result) { BinaryOpPerm(BinaryOperators::Add(), left, right, result); } },
                { BinaryOperators::Subtract().id,       [](const R &left, const R &right, R &result) { BinaryOpPerm(BinaryOperators::Subtract(), left, right, result); } },
                { BinaryOperators::Multiply().id,       [](const R &left, const R &right, R &result) { BinaryOpPerm(BinaryOperators::Multiply(), left, right, result); } },
                { BinaryOperators::Divide().id,         [](const R &left, const R &right, R &result) { BinaryOpPerm(BinaryOperators::Divide(), left, right, result); } },
                { BinaryOperators::BitwiseOR().id,      [](const R &left, const R &right, R &result) { BinaryOpPerm(BinaryOperators::BitwiseOR(), left, right, result); } },
                { BinaryOperators::BitwiseAND().id,     [](const R &left, const R &right, R &result) { BinaryOpPerm(BinaryOperators::BitwiseAND(), left, right, result); } },
            };
            auto it = m.find(binary.id);
            if (it != m.end())
                it->second(left, right, result);
        }

        template <typename T, typename R>
        void Evaluate(const Concrete::UnaryOp &unary, const T &obj, R &result)
        {
            R operand;
            Evaluate(unary.operand, obj, operand);

            static const std::map<UnaryOperators::ID, std::function<void(const R &, R &)>> m =
            {
                { UnaryOperators::Negate().id,            [](const R &operand, R &result) { UnaryOpPerm(UnaryOperators::Negate(), operand, result); } },
            };
            auto it = m.find(unary.id);
            if (it != m.end())
                it->second(operand, result);
            // add more operators here..
        }

        template <typename T, typename Prop, typename R>
        void ReadProperty(const T &obj, Prop prop, R &result)
        {
            typename Prop::native_type resultNative;
            DecorateObject::ReadProperty(obj, prop, resultNative); 
            result = values::Value(resultNative);
        }

        template <typename T, typename R>
        void Evaluate(const Concrete::GetProperty &getproperty, const T &obj, R &result)
        {
            static const std::map<Properties::ID, std::function<void(const T &, R &)>> m =
            {
                { Properties::Health().id,            [](const T &obj, R &result) { ReadProperty(obj, Properties::Health(), result); } },
            };
            auto it = m.find(getproperty.id);
            if (it != m.end())
                it->second(obj, result);
        }

        template <typename T, typename R>
        void Evaluate(const Concrete::Constant &constant, const T &obj, R &result)
        {
            result = constant.value;
        }

        template <typename Expression, typename T, typename R>
        void Evaluate(Expression expression, const Expr &expr, const T &obj, R &result)
        {
            auto p = std::dynamic_pointer_cast<typename Expression::concrete_type>(expr.pimpl);
            Evaluate(*p, obj, result);
        }

        template <typename T, typename R>
        R Evaluate(Expr expr, const T &obj, R &result)
        {
            using args_t = std::tuple<const Expr &, const T &, R &>;
            static const std::map<ID, std::function<void(args_t)>> m = {
                { Random().id,          [](args_t args) { Evaluate(Random(), std::get<0>(args), std::get<1>(args), std::get<2>(args)); } },
                { BinaryOp().id,        [](args_t args) { Evaluate(BinaryOp(), std::get<0>(args), std::get<1>(args), std::get<2>(args)); } },
                { UnaryOp().id,         [](args_t args) { Evaluate(UnaryOp(), std::get<0>(args), std::get<1>(args), std::get<2>(args)); } },
                { GetProperty().id,     [](args_t args) { Evaluate(GetProperty(), std::get<0>(args), std::get<1>(args), std::get<2>(args)); } },
                { Constant().id,        [](args_t args) { Evaluate(Constant(), std::get<0>(args), std::get<1>(args), std::get<2>(args)); } },
            };
            auto it = m.find(expr.id);
            if (it != m.end())
                it->second(std::make_tuple(std::cref(expr),std::cref(obj),std::ref(result)));
            return result;
        }

        template <typename T, typename S>
        S EvaluatePrim(const Expr &expr, const T &obj, S &result)
        {
            values::Value resultValue;
            Evaluate(expr, obj, resultValue);

            values::tup_t tup;
            resultValue.fillTup(tup);

            result = std::get<S>(tup);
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

        inline void InitDefaultArgs(FuncCall &funcCall, const std::vector<Expr> &args)
        {
            while (funcCall.exprs.size() < args.size())
            {
                funcCall.exprs.push_back(args[funcCall.exprs.size()]);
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
            static const std::map<ID, std::function<void(const FuncCall &,T &)>> m =
            {
                //{ NOP().id,               [](const FuncCall &funcCall, T &obj) { Invoke        (funcCall, obj, NOP()); } },
                { A_Look().id,            [](const FuncCall &funcCall, T &obj) { Invoke        (funcCall, obj, A_Look()); } },
                { A_Chase().id,           [](const FuncCall &funcCall, T &obj) { Invoke        (funcCall, obj, A_Chase()); } },
                { A_FaceTarget().id,      [](const FuncCall &funcCall, T &obj) { Invoke        (funcCall, obj, A_FaceTarget()); } },
                { A_WolfAttack().id,      [](const FuncCall &funcCall, T &obj) { Invoke        (funcCall, obj, A_WolfAttack()); } },
                { A_Scream().id,          [](const FuncCall &funcCall, T &obj) { InvokeNoArgs  (funcCall, obj, A_Scream()); } },
                { A_Fall().id,            [](const FuncCall &funcCall, T &obj) { InvokeNoArgs  (funcCall, obj, A_Fall()); } },
                { A_JumpIf().id,          [](const FuncCall &funcCall, T &obj) { Invoke        (funcCall, obj, A_JumpIf()); } },
            };
            auto it = m.find(funcCall.id);
            if (it != m.end())
                it->second(funcCall, obj);
        }
    }
}

#endif
