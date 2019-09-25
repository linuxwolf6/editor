#include "version.h"

#include <sstream>
#include "wl_def.h"

namespace SprFile
{
    Map m;

    void loadCustom(void)
    {
        std::stringstream ss;
        if (param_metagame.size())
            ss << METADIR << param_metagame << "/" << "sprfile.xml" << ";";
        ss << METADIR << "sprfile.xml" << ":" << GAMEPAKDIR "ee.pak";

        lwlib::Stream stream(ss.str().c_str(), lwlib::StreamDirection::in,
            lwlib::StreamFormat::text);
        if (stream.fp != NULL)
        {
            stream & m;
        }

        if (param_metagame.size())
        {
            std::stringstream ss;
            ss << METADIR << "sprfile." << param_metagame << ".xml" << ":" << GAMEPAKDIR "ee.pak";

            lwlib::Stream stream(ss.str().c_str(), lwlib::StreamDirection::in,
                lwlib::StreamFormat::text);
            if (stream.fp != NULL)
            {
                Map m2;
                stream & m2;
                m.insert(m2.begin(), m2.end());
            }
        }
    }
}
