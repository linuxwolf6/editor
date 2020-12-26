#include "version.h"

#ifdef USE_FLOORCEILINGTEX

#include <limits.h>
#include "wl_def.h"
#include "wl_shade.h"
#include "fixedptc.h"

static inline unsigned GetFlatMapTile(int curx, int cury, int ceil)
{
#ifdef USE_UWMFMAP
    return uwmfmap.flatmap[curx*mapheighttm+cury];
#else
    return (flatmap[curx][cury] >> (ceil ? 8 : 0)) & 0xff;
#endif
}

// Textured Floor and Ceiling by DarkOne
// With multi-textured floors and ceilings stored in lower and upper bytes of
// according tile in third mapplane, respectively.
void DrawFloorAndCeiling(byte *vbuf, unsigned vbufPitch, int min_wallheight)
{
    int x, i;
    fixed dist;                                // distance to row projection
    fixed tex_step;                            // global step per one screen pixel
    fixed gu, gv, du, dv;                      // global texture coordinates
    int u, v;                                  // local texture coordinates
    byte *tex = NULL;
    int yd;
    int y;
    int offset;
    int bot, offsetadd;
#ifdef USE_SHADING
    byte *curshades;
#endif

    int halfheight = viewheight >> 1;
    int y0 = min_wallheight >> 3;              // starting y value
    if(y0 > halfheight)
        return;                                // view obscured by walls
    if(!y0) y0 = 1;                            // don't let division by zero
    unsigned bot_offset0 = vbufPitch * (halfheight + WallMidY(y0, 1));
    unsigned top_offset0 = vbufPitch * (halfheight - WallMidY(y0, -1) - 1);
    fixed zoomoffset = focallength/0x5700;    // WSJ: zoom-in texture fix

    // draw horizontal lines
    for (i = 0; i < 2; i++)
    {
        bot = 1 - i * 2;
        unsigned int oldmapx = INT_MAX, oldmapy = INT_MAX;
        for(
            // init
            y = WallMidY(y0, bot), 
            offset = i ? top_offset0 : bot_offset0; 
            // check
            y < halfheight; 
            // iterate
            y++, 
            offset += bot * vbufPitch)
        {
            dist = (heightnumerator / InvWallMidY(y, bot)) << 5;
            gu =  viewx + FixedMul(dist, viewcos);
            gv = -viewy + FixedMul(dist, viewsin);
            tex_step = (dist << 8) / viewwidth / 175;
            if (zoomoffset > 1) tex_step /= (fixed)(zoomoffset*0.645);    // WSJ: zoom-in texture fix
            du =  FixedMul(tex_step, viewsin);
            dv = -FixedMul(tex_step, viewcos);
            gu -= (viewwidth >> 1) * du;
            gv -= (viewwidth >> 1) * dv; // starting point (leftmost)

            oldmapx = oldmapy = INT_MAX;

#ifdef USE_SHADING
            curshades = shadetable[ShadeGlow::off][GetShade(InvWallMidY(y, bot) << 3)];
#endif
            for(x = 0, offsetadd = offset; x < viewwidth; 
                x++, offsetadd++)
            {
                yd = wallheight[x] >> 3;
                if(y >= WallMidY(yd, bot))
                {
                    unsigned int curx = (gu >> TILESHIFT);
                    unsigned int cury = (-(gv >> TILESHIFT) - 1);

                    if(curx != oldmapx || cury != oldmapy)
                    {
                        oldmapx = curx;
                        oldmapy = cury;
                        unsigned curtex = GetFlatMapTile(oldmapx%mapwidthtm, oldmapy%mapheighttm, i);
                        if(curtex)
                        {
#ifdef USE_UWMFMAP
                            tex = uwmfmap.flattexpages[i][curtex];
#else
                            tex = PM_GetTexture(curtex);
#endif
                        }
                        else
                            tex = NULL;
                    }

                    if (tex)
                    {
                        u = (gu >> (TILESHIFT - TEXTURESHIFT)) & 
                            (TEXTURESIZE - 1);
                        v = (gv >> (TILESHIFT - TEXTURESHIFT)) & 
                            (TEXTURESIZE - 1);
                        unsigned texoffs = (u << TEXTURESHIFT) + 
                            (TEXTURESIZE - 1) - v;
#ifdef USE_SHADING
                        if (tex[texoffs] != 0xff)
                            vbuf[offsetadd] = curshades[tex[texoffs]];
#else
                        if (tex[texoffs] != 0xff)
                            vbuf[offsetadd] = tex[texoffs];
#endif
                    }
                }
                gu += du;
                gv += dv;
            }
        }
    }
}

//==========================================================================

static flat_t MapSpotToFlat(int x, int y)
{
    return (flat_t)MAPSPOT(x, y, 2);
}

flat_t GetGameLevelFlat(int x, int y)
{
    return MapSpotToFlat(x, y);
}

#endif
