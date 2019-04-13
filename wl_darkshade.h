#ifndef _WL_DARKSHADE_H_
#define _WL_DARKSHADE_H_

#include "SDL.h"
#include <map>
#include <string>
#include "version.h"
#include "lw_vec.h"
#include "lw_stream.h"
#include "wl_shade.h"

#if defined(USE_SHADING)
namespace DarkShade
{
    enum e
    {
        none,
        max,
    };

    extern int count(void);
    extern std::string strof(enum e x);
    extern bool strfound(std::string s);
    extern enum e strto(std::string s);
    extern void serialize(lwlib::Stream &stream, enum e &x);
    extern void loadCustom(void);

    class TableStore
    {
    public:
        uint8_t shadetable[SHADE_COUNT][256];
        bool computed;

        TableStore() : computed(false)
        {
            memset(shadetable, 0, sizeof(shadetable));
        }
    };

    class Config
    {
    public:
        typedef std::map<enum e, Config> Map;

        Config();

        int palindex;
        int completeFade;
        int fogStrength;
        bool fromLevel;
        int darken;
        int darkenShadeSky;
        lwlib::Point4f logScale;
        int shadeTableStore;
        int area;
        enum e nextUp;
        enum e nextDown;
        Config *pNextDown;
        TableStore *pTableStore;
        int LSHADE_flag;
        uint8_t *curshades;

        void InitLevelShadeTable();
        int GetShade(int scale);

        void GenerateShadeTable(byte destRed, byte destGreen, byte destBlue,
            SDL_Color *palette, int fog);

        void InitCurShades(int scale);
    };

    extern void serialize(lwlib::Stream &stream, Config &x);

    typedef std::vector<TableStore> TableStoreVec;

    typedef std::vector<Config> ConfigVec;
    extern ConfigVec configs;

    static inline Config &configOf(enum e x)
    {
        return configs[x];
    }

    void initTile(int x, int y, uint16_t tile);

    enum e tileAt(int x, int y);

    void InitLevelShadeTable();

    void InitCurShades(int scale);

    namespace DynamicTileMap
    {
        void cacheCurrent(void);

        void refresh(void);
    }

    void clearAreaBindings (void);

    void bindArea (enum e x, int areanumber);

    int32_t loadGame (FILE *fp, int32_t checksum);

    int32_t saveGame (FILE *fp, int32_t checksum);
}
#endif

#endif
