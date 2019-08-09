#ifndef DECORATEOBJ_H
#define DECORATEOBJ_H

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

    template <typename ActionCall, typename T, typename... Args>
    void ActionHandler(ActionCall func, T &obj, Args... args)
    {
        throw UnsupportedFunc();
    }
}

#endif
