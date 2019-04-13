#include "version.h"

#include "wl_shade.h"
#include "wl_darkshade.h"
#include "wl_def.h"

#ifdef USE_FEATUREFLAGS
extern int ffDataTopLeft;
#endif

byte GetColor(byte red, byte green, byte blue, SDL_Color *palette);

#if defined(USE_SHADING)
namespace DarkShade
{
    const char *strs[] =
    {
        "none",
    };

    static std::vector<const char *> strsVec;
    static std::vector<std::string> customStrs;

    typedef std::map<std::string, enum e> StrToMap;
    static StrToMap strToMap;

    ConfigVec configs;
    TableStoreVec tableStores;
    enum e areaTo[NUMAREAS];

    int count(void)
    {
        return strsVec.size();
    }

    std::string strof(enum e x)
    {
        return strsVec[x];
    }

    bool strfound(std::string s)
    {
        StrToMap::const_iterator it = strToMap.find(s);
        return (it != strToMap.end());
    }

    enum e strto(std::string s)
    {
        StrToMap::const_iterator it = strToMap.find(s);
        if (it != strToMap.end())
        {
            return it->second;
        }

        throw lwlib::StreamExceptionFactory().cannotParse(s);
    }

    void serialize(lwlib::Stream &stream, enum e &x)
    {
        std::string s = strof(x);
        stream & s;
        x = strto(s);
    }

    void loadCustom(void)
    {
        std::stringstream ss;
        ss << METADIR << "darkshade.xml" << ":" << GAMEPAKDIR "ee.pak";

        typedef std::vector<std::string> Vec;
        Vec &v = customStrs;

        lwlib::Stream stream(ss.str().c_str(),
            lwlib::StreamDirection::in, lwlib::StreamFormat::text);
        if (stream.fp != NULL)
        {
            stream & v;
        }

        {
            strsVec = std::vector<const char *>(&strs[0], &strs[max]);
            for (Vec::size_type i = 0; i < v.size(); i++)
                strsVec.push_back(v[i].c_str());
        }

        for (int i = 0; i < count(); i++)
            strToMap[strsVec[i]] = (enum e)i;

        if (stream.fp != NULL)
        {
            typedef std::map<enum e, Config> ConfigMap;
            ConfigMap m;

            stream & m;

            std::fill(areaTo, areaTo + NUMAREAS, none);

            configs.resize(m.size());
            for (ConfigMap::const_iterator it = m.begin(); it != m.end(); ++it)
            {
                configs[it->first] = it->second;
                if (it->second.area >= 0 && it->second.area < NUMAREAS)
                    areaTo[it->second.area] = it->first;
            }
        }

        for (ConfigVec::const_iterator it = configs.begin(); it != configs.end(); ++it)
        {
            const Config &config = *it;
            if (config.shadeTableStore >= tableStores.size())
                tableStores.resize(config.shadeTableStore + 1);
        }

        for (ConfigVec::iterator it = configs.begin(); it != configs.end(); ++it)
        {
            Config &config = *it;
            config.pTableStore = &tableStores[config.shadeTableStore];
            config.pNextDown = &configs[config.nextDown];
        }
    }

    Config::Config() : palindex(0), completeFade(0), fogStrength(0),
        fromLevel(false), darken(0), darkenShadeSky(0), shadeTableStore(0),
        area(0), nextUp(none), nextDown(none), pNextDown(0),
        pTableStore(0), LSHADE_flag(0), curshades(0)
    {
    }

    // Fade all colors in 32 steps down to the destination-RGB
    // (use gray for fogging, black for standard shading)
    void Config::GenerateShadeTable(byte destRed, byte destGreen, byte destBlue,
                            SDL_Color *palette, int fog)
    {
        double curRed, curGreen, curBlue, redStep, greenStep, blueStep;
        SDL_Color *palPtr = palette;

        // Set the fog-flag
        LSHADE_flag=fog;

        if (pTableStore->computed)
            return;
        pTableStore->computed = true;

        // Color loop
        for(int i = 0; i < 256; i++, palPtr++)
        {
            // Get original palette color
            curRed   = palPtr->r;
            curGreen = palPtr->g;
            curBlue  = palPtr->b;

            // Calculate increment per step
            redStep   = ((double) destRed   - curRed)   / (SHADE_COUNT + completeFade);
            greenStep = ((double) destGreen - curGreen) / (SHADE_COUNT + completeFade);
            blueStep  = ((double) destBlue  - curBlue)  / (SHADE_COUNT + completeFade);

            // Calc color for each shade of the current color
            for (int shade = 0; shade < SHADE_COUNT; shade++)
            {
                pTableStore->shadetable[shade][i] = GetColor((byte) curRed, (byte) curGreen, (byte) curBlue, palette);

                // Inc to next shade
                curRed   += redStep;
                curGreen += greenStep;
                curBlue  += blueStep;
            }
        }
    }

    void Config::InitLevelShadeTable()
    {
#ifdef USE_SHADING
        if (fromLevel)
        {
            palindex = ffDataTopLeft & 0x00ff;
            fogStrength += ffDataTopLeft >> 8;
        }

        SDL_Color col = gamepal[palindex];
        GenerateShadeTable(col.r, col.g, col.b, gamepal, fogStrength);
#else
        Quit("Should not get here!");
#endif
    }

    inline double logBase(double base, double x)
    {
        return log(x)/log(base);
    }

    int Config::GetShade(int scale)
    {
        int origscale=scale;
        //int shade = (scale >> 1) / (((viewwidth * 3) >> 8) + 1 + LSHADE_flag);  // TODO: reconsider this...
        // y=clip(scale,0,H)
        // Y=F(y)
        // t=c*log(H+1,Y+1)+d  clipped to (0,1)
        // F(y)=ay+b*H         clipped to (0,H)
        //
        if (logScale.v[0] > 0)
        {
            const int iH=(viewheight<<3)/2;
            const double H=iH;
            const double y=lwlib::clip(scale,0,iH);
            double c,d,a,b;
            vec4_get(logScale,c,d,a,b);
            const double Y=lwlib::clip(a*y+b*H,0.0,H);
            const double t=lwlib::clip(logBase(H+1,Y+1)*c+d,0.0,1.0);
            scale=(int)(t*H);
        }
        //std::cerr << scale << " -> " << t << std::endl;
        //if (logScale > 0)
        //    scale=(int)((viewheight*logScale)*log(scale));
        int shade = (scale >> 1) / (((viewwidth * (3 + LSHADE_flag)) >> 8) + 1);
        //int shade = (int)(t*SHADE_COUNT);

        if(shade > SHADE_COUNT) shade = SHADE_COUNT;
        else if(shade < 1) shade = 1;

        if (darken)
        {
            shade += darken;
            if(shade > SHADE_COUNT) shade = SHADE_COUNT;
            else if(shade < 1) shade = 1;
        }
#ifdef USE_SHADING
        if (darkenShadeSky&&(GetFeatureFlags()&FF_SHADESKY))
        {
            shade += darkenShadeSky;
            if(shade > SHADE_COUNT) shade = SHADE_COUNT;
            else if(shade < 1) shade = 1;
        }
#endif

        shade = SHADE_COUNT - shade;

        // next shade down should be darker
        // if not, use it instead
        if (pNextDown && pNextDown!=this)
        {
            int ndShade;
            ndShade=pNextDown->GetShade(origscale);
            if (ndShade<shade)
                shade=ndShade;
        }

        return shade;
    }

    void Config::InitCurShades(int scale)
    {
        curshades = pTableStore->shadetable[GetShade(scale)];
    }

    void serialize(lwlib::Stream &stream, Config &x)
    {
        stream & lwlib::makenvp("palindex", x.palindex);
        stream & lwlib::makenvp("completeFade", x.completeFade);
        stream & lwlib::makenvp("fogStrength", x.fogStrength);
        stream & lwlib::makenvp("fromLevel", x.fromLevel);
        stream & lwlib::makenvp("darken", x.darken);
        stream & lwlib::makenvp("?darkenShadeSky", x.darkenShadeSky);
        stream & lwlib::makenvp("?logScale", x.logScale);
        stream & lwlib::makenvp("shadeTableStore", x.shadeTableStore);
        stream & lwlib::makenvp("area", x.area);
        stream & lwlib::makenvp("nextUp", x.nextUp);
        stream & lwlib::makenvp("nextDown", x.nextDown);
    }

    void initTile(int x, int y, uint16_t tile)
    {
        if (tile < AREATILE)
        {
            word *map;
            map = mapsegs[0];

            static const int dxdy[8][2] =
            {
                { 1, 0 },
                { 1, 1 },
                { 0, 1 },
                { -1, 1 },
                { -1, 0 },
                { -1, -1 },
                { 0, -1 },
                { 1, -1 },
            };

            int i;
            for (i = 0; i < 8; i++)
            {
                const int x2 = dxdy[i][0] + x;
                const int y2 = dxdy[i][1] + y;

                if (TILEINMAP(x2, y2))
                {
                    const word tile = map[(y2 << mapshift) + x2];
                    if (tile >= AREATILE && tile < AREATILE + NUMAREAS &&
                        areaTo[tile - AREATILE] != none)
                    {
                        darkshademap[x][y] = (byte)areaTo[tile - AREATILE];
                        break;
                    }
                }
            }
        }
        else if (tile < AREATILE + NUMAREAS)
        {
            darkshademap[x][y] = (byte)areaTo[tile - AREATILE];
        }
        else
        {
            darkshademap[x][y] = 0;
        }
    }

    enum e tileAt(int x, int y)
    {
        return (enum e)darkshademap[x][y];
    }

    class InitLevelShadeTableFctor
    {
    public:
        void operator()(Config &config)
        {
            config.InitLevelShadeTable();
        }
    };

    void InitLevelShadeTable()
    {
        std::for_each(configs.begin(), configs.end(), InitLevelShadeTableFctor());
    }

    class InitCurShadesFctor
    {
        int scale;

    public:
        explicit InitCurShadesFctor(int scale_) : scale(scale_)
        {
        }

        void operator()(Config &config)
        {
            config.InitCurShades(scale);
        }
    };

    void InitCurShades(int scale)
    {
        std::for_each(configs.begin(), configs.end(), InitCurShadesFctor(scale));
    }

    namespace DynamicTileMap
    {
        byte initial[MAPSIZE][MAPSIZE];
        byte fbmap[MAPSIZE][MAPSIZE];

        void cacheCurrent(void)
        {
            memcpy(initial, darkshademap, sizeof(initial));
        }

        void discoverFullbright(void);

        void refresh(void)
        {
            discoverFullbright();

            int  x,y;
            for (y=0;y<mapheight;y++)
            {
                for (x=0;x<mapwidth;x++)
                {
                    bool hasceil = (MAPSPOT(x,y,2)>>8) ? true : false;
#ifdef USE_SHADING
                    if (GetFeatureFlags()&FF_SHADESKY)
                        hasceil=true;
#endif
                    enum e ds = (enum e)initial[x][y];
                    const byte fb = fbmap[x][y] + (hasceil?0:1);

                    int k;
                    for (k = 0; k < fb; k++)
                    {
                        if (configOf(ds).nextUp == ds)
                            break;
                        ds = configOf(ds).nextUp;
                    }

                    darkshademap[x][y] = (byte)ds;
                }
            }
        }

        void foundFbAt(int x, int y)
        {
            if (TILEINMAP(x, y))
            {
                byte &fb = fbmap[x][y];
                if (fb<2)
                    fb=2;

                static const int dxdy[8][2] =
                {
                    { 1, 0 },
                    { 1, 1 },
                    { 0, 1 },
                    { -1, 1 },
                    { -1, 0 },
                    { -1, -1 },
                    { 0, -1 },
                    { 1, -1 },
                };

                int i;
                for (i = 0; i < 8; i++)
                {
                    const int x2 = dxdy[i][0] + x;
                    const int y2 = dxdy[i][1] + y;

                    if (TILEINMAP(x2, y2))
                    {
                        byte &fb = fbmap[x2][y2];
                        if (fb<1)
                            fb=1;
                    }
                }
            }
        }

        void discoverFullbright(void)
        {
            int      i,least,numvisable,height;
            byte     *tilespot,*visspot;
            unsigned spotloc;

            statobj_t *statptr;
            objtype   *obj;

            memset(fbmap, 0, sizeof(fbmap));

            for (statptr = &statobjlist[0] ; statptr !=laststatobj ; statptr++)
            {
                const uint32_t flags = statptr->flags;
                if ((flags & FL_FULLBRIGHT) != 0 && statptr->shapenum != -1)
                    foundFbAt(statptr->tilex, statptr->tiley);
            }

            for (ITEROBJ(obj, 0))
            {
                const uint32_t flags = obj->flags |
                    (obj->state && obj->state->fullbright ? FL_FULLBRIGHT : 0);
                if (flags & FL_FULLBRIGHT)
                    foundFbAt(obj->x >> TILESHIFT, obj->y >> TILESHIFT);
            }
        }
    }

    void clearAreaBindings (void)
    {
        std::fill(areaTo, areaTo + NUMAREAS, none);
    }

    void bindArea (enum e x, int areanumber)
    {
        areaTo[areanumber] = x;
    }

    int32_t loadGame (FILE *fp, int32_t checksum)
    {
        fread (areaTo,sizeof(areaTo),1,fp);
        checksum = DoChecksum((byte *)areaTo,sizeof(areaTo),checksum);
        return checksum;
    }

    int32_t saveGame (FILE *fp, int32_t checksum)
    {
        fwrite(areaTo,sizeof(areaTo),1,fp);
        checksum = DoChecksum((byte *)areaTo,sizeof(areaTo),checksum);
        return checksum;
    }

}
#endif
