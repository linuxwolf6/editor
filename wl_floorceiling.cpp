#include "version.h"

#ifdef USE_FLOORCEILINGTEX

#include "wl_shade.h"
#include "wl_darkshade.h"
#include "wl_def.h"
#include "fixedptc.h"

static inline byte GetFlatMapTile(int curx, int cury, fixed gu, fixed gv, int ceil)
{
    return (flatmap[curx][cury] >> (ceil ? 8 : 0)) & 0xff;
}

//
// WSJ: apply any animation if used
//
unsigned GetFlatTexture (unsigned texnum)
{
    unsigned flattex = texnum;

    switch (texnum)
    {
        case 185:
        case 221:
            flattex+=(gamestate.TimeCount/10)%3;
            break;
    }

    return flattex;
}

// Textured Floor and Ceiling by DarkOne
// With multi-textured floors and ceilings stored in lower and upper bytes of
// according tile in third mapplane, respectively.
void DrawFloorAndCeiling(byte *vbuf, unsigned vbufPitch, int min_wallheight)
{
    fixed dist;                                // distance to row projection
    fixed tex_step;                            // global step per one screen pixel
    fixed gu, gv, du, dv;                      // global texture coordinates
    int u, v;                                  // local texture coordinates
    byte *toptex, *bottex;
    unsigned lasttoptex = 0xffffffff, lastbottex = 0xffffffff;

    int halfheight = viewheight >> 1;
    int y0 = min_wallheight >> 3;              // starting y value
    if(y0 > halfheight)
        return;                                // view obscured by walls
    if(!y0) y0 = 1;                            // don't let division by zero
    unsigned bot_offset0 = vbufPitch * (halfheight + y0);
    unsigned top_offset0 = vbufPitch * (halfheight - y0 - 1);

    // draw horizontal lines
    for(int y = y0, bot_offset = bot_offset0, top_offset = top_offset0;
        y < halfheight; y++, bot_offset += vbufPitch, top_offset -= vbufPitch)
    {
        dist = (heightnumerator / (y + 1)) << 5;
        gu =  viewx + FixedMul(dist, viewcos);
        gv = -viewy + FixedMul(dist, viewsin);
        tex_step = (dist << 8) / viewwidth / 175;
        du =  FixedMul(tex_step, viewsin);
        dv = -FixedMul(tex_step, viewcos);
        gu -= (viewwidth >> 1) * du;
        gv -= (viewwidth >> 1) * dv; // starting point (leftmost)
#ifdef USE_SHADING
#ifdef USE_DARKSHADING
        DarkShade::InitCurShades(y << 3);
#else
        byte *curshades = shadetable[GetShade(y << 3)];
#endif
#endif
        for(int x = 0, bot_add = bot_offset, top_add = top_offset;
            x < viewwidth; x++, bot_add++, top_add++)
        {
            if
                (
                    wallheight[x] >> 3 <= y
                )
            {
                const int mirbot_add = bot_add;
                const int mirtop_add = top_add;

                int curx = (gu >> TILESHIFT) & (MAPSIZE - 1);
                int cury = (-(gv >> TILESHIFT) - 1) & (MAPSIZE - 1);
                unsigned curtex = MAPSPOT(curx, cury, 2);
                if(curtex)
                {
                    unsigned curtoptex = curtex >> 8;
                    if (curtoptex != lasttoptex)
                    {
                        lasttoptex = curtoptex;
                        toptex = PM_GetTexture(curtoptex);
                    }
                    unsigned curbottex = curtex & 0xff;
                    if (curbottex != lastbottex)
                    {
                        lastbottex = curbottex;
                        bottex = PM_GetTexture(curbottex);
                    }
#ifdef USE_DARKSHADING
                    byte *dscurshades;
                    {
                        int shadex = curx, shadey = cury;
                        int doortile = tilemap[shadex][shadey];
                        if (doortile & 0x80)
                        {
                            if (doorobjlist[doortile & 0x7f].vertical)
                                shadex += ((gu & (TILEGLOBAL-1)) > (TILEGLOBAL/2)) ? 1 : -1;
                            else
                                shadey += ((gv & (TILEGLOBAL-1)) < (TILEGLOBAL/2)) ? 1 : -1;
                        }
                        const DarkShade::e ds = DarkShade::tileAt(shadex, shadey);
                        DarkShade::Config &dsConfig = configOf(ds);
                        dscurshades = dsConfig.curshades;
                    }
#else
#ifdef USE_SHADING
                    byte *dscurshades = curshades;
#endif
#endif
                    u = (gu >> (TILESHIFT - TEXTURESHIFT)) & (TEXTURESIZE - 1);
                    v = (gv >> (TILESHIFT - TEXTURESHIFT)) & (TEXTURESIZE - 1);
                    unsigned texoffs = (u << TEXTURESHIFT) + (TEXTURESIZE - 1) - v;
#ifdef USE_SHADING
                    if(curtoptex && toptex[texoffs] != 0xff)
                        vbuf[mirtop_add] = dscurshades[toptex[texoffs]];
                    if(curbottex && bottex[texoffs] != 0xff)
                    {
                        if 
                            (
                                gamestate.lightning &&
                                (!curtoptex || toptex[texoffs] == 0xff)
                            )
                        {
                            vbuf[mirbot_add] = bottex[texoffs];
                        }
                        else
                            vbuf[mirbot_add] = dscurshades[bottex[texoffs]];
                    }
#else
                    if(curtoptex)
                        vbuf[mirtop_add] = toptex[texoffs];
                    if(curbottex)
                        vbuf[mirbot_add] = bottex[texoffs];
#endif
                }
            }
            gu += du;
            gv += dv;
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
