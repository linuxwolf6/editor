#include "version.h"

#include <sstream>
#include "wl_def.h"

namespace SprDef
{
    static const std::string strs[SPR_ALL] =
    {
        "SPR_DEMO",
    };

    static std::vector<std::string> strsVec;
    static std::vector<std::string> customStrs;

    typedef std::map<std::string, enum Spr> StrToMap;
    static StrToMap strToMap;

    int count(void)
    {
        return strsVec.size();
    }

    std::string strof(enum Spr x)
    {
        return strsVec[x];
    }

    bool strfound(std::string s)
    {
        StrToMap::const_iterator it = strToMap.find(s);
        return (it != strToMap.end());
    }

    enum Spr strto(std::string s)
    {
        StrToMap::const_iterator it = strToMap.find(s);
        if (it != strToMap.end())
        {
            return it->second;
        }

        const enum Spr x = (enum Spr)strsVec.size();
        strToMap[s] = x;
        strsVec.push_back(s);
        //throw lwlib::StreamExceptionFactory().cannotParse(s);
        return x;
    }

    void serialize(lwlib::Stream &stream, enum Spr &x)
    {
        std::string s = strof(x);
        stream & s;
        x = strto(s);
    }

    void loadCustom(void)
    {
        std::stringstream ss;
        if (param_metagame.size())
            ss << METADIR << param_metagame << "/" << "sprdef.xml" << ";";
        ss << METADIR << "sprdef.xml" << ":" << GAMEPAKDIR "ee.pak";

        typedef std::vector<std::string> Vec;
        Vec &v = customStrs;

        lwlib::Stream stream(ss.str().c_str(), lwlib::StreamDirection::in,
            lwlib::StreamFormat::text);
        if (stream.fp != NULL)
        {
            stream & v;
        }

        {
            strsVec = std::vector<std::string>(&strs[0], &strs[SPR_ALL]);
            for (Vec::size_type i = 0; i < v.size(); i++)
                strsVec.push_back(v[i].c_str());
        }

        for (int i = 0; i < count(); i++)
            strToMap[strsVec[i]] = (enum Spr)i;
    }
}
