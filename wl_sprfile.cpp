#include "version.h"

#include <sstream>
#include "wl_def.h"

namespace SprFile
{
    Map m;

    void loadCustom(void)
    {
        std::stringstream ss;
#ifdef USE_METAGAME
        ss << METADIR << USE_METAGAME << "/" << "sprfile.xml" << ";";
#endif
        ss << METADIR << "sprfile.xml" << ":" << GAMEPAKDIR "ee.pak";

        lwlib::Stream stream(ss.str().c_str(), lwlib::StreamDirection::in,
            lwlib::StreamFormat::text);
        if (stream.fp != NULL)
        {
            stream & m;
        }

#ifdef USE_METAGAME
        {
            std::stringstream ss;
            ss << METADIR << "sprfile." << USE_METAGAME << ".xml" << ":" << GAMEPAKDIR "ee.pak";

            lwlib::Stream stream(ss.str().c_str(), lwlib::StreamDirection::in,
                lwlib::StreamFormat::text);
            if (stream.fp != NULL)
            {
                Map m2;
                stream & m2;
                m.insert(m2.begin(), m2.end());
            }
        }
#endif
    }
}
