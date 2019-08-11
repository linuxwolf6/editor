#include "decoratecall.h"
using namespace DecorateDoc;

namespace DecorateCall
{
    std::function<int(int,int)> RANDFUNC;

    namespace Values
    {
        void CoerceNative(double sourceValue, double &x)
        {
            x = sourceValue;
        }

        void CoerceNative(int sourceValue, int &x)
        {
            x = sourceValue;
        }

        void CoerceNative(bool sourceValue, bool &x)
        {
            x = sourceValue;
        }

        void CoerceNative(std::string sourceValue, std::string &x)
        {
            x = sourceValue;
        }

        void CoerceNative(int sourceValue, double &x)
        {
            x = sourceValue;
        }

        void CoerceNative(double sourceValue, int &x)
        {
            x = (int)sourceValue;
        }

        void CoerceNative(int sourceValue, bool &x)
        {
            x = (sourceValue ? true : false);
        }

        void CoerceNative(bool sourceValue, int &x)
        {
            x = (sourceValue ? 1 : 0);
        }

        void CoerceNative(double sourceValue, std::string &x)
        {
            std::stringstream ss;
            ss << sourceValue;
            x = ss.str();
        }

        void CoerceNative(int sourceValue, std::string &x)
        {
            std::stringstream ss;
            ss << sourceValue;
            x = ss.str();
        }

        void CoerceNative(bool sourceValue, std::string &x)
        {
            x = (sourceValue ? "true" : "false");
        }
    }
}
