// WL_PATHFINDER.C

#include <algorithm>
#include <iostream>
#include <vector>
#include <stdio.h>
#include <math.h>
#include "wl_def.h"
#pragma hdrstop

namespace PathFinder
{
    typedef uint16_t  CmdInd;
    typedef byte      Cost;

    static const int  SEARCHDATASZPF = 0x20000; // 128KB
    byte              searchdata[SEARCHDATASZPF];
    byte*             sdqstart = searchdata + (maparea * sizeof(CmdInd));

    static inline byte *searchDataAt(int x, int y)
    {
        return searchdata + ((y << mapshift) + x) * sizeof(CmdInd);
    }

    static inline byte *cmdPtr(CmdInd i)
    {
        return sdqstart + i * 4;
    }

    static inline Cost costAt(int x, int y)
    {
        return 0x01;
    }
}

namespace PathFinder
{
    byte actorat[MAPSIZE][MAPSIZE];
    byte travat[MAPSIZE][MAPSIZE];
    int keys = 0;

    boolean TryWalk (objtype *ob);

    boolean CheckTile(objtype *ob, int x, int y, int unused = 0);

    boolean SelectNextDir(objtype *ob, int dtilex, int dtiley);
}

/*
==================================
=
= SelectNextDir
=
= Uses a parallel search algorithm to find and select the next
= direction in as close a path as is possible to the given tile
=
= WSJ: changed to boolean
=
==================================
*/

boolean PathFinder::SelectNextDir(objtype *ob, int dtilex, int dtiley)
{
    byte *p1, *p2, *p3, *p4;
    byte tx, ty;
    byte tdir, tcost;
    int l, t, r, b;

    l = ob->tilex - 1;
    t = ob->tiley - 1;
    r = ob->tilex + 1;
    b = ob->tiley + 1;

    int doorPassage = 0;

    if (!CheckTile(ob, dtilex, dtiley, doorPassage))
    {
        ob->dir = nodir;
        return false;
    }

    if (ob->tilex == dtilex)
    {
        if (ob->tiley == dtiley)
        {
            ob->dir = nodir;
            return false;
        }
        else if (t == dtiley)
        {
            ob->dir = north;
            if (!PathFinder::TryWalk(ob))
            {
                ob->dir = nodir;
                return false;
            }
            return true;
        }
        else if (b == dtiley)
        {
            ob->dir = south;
            if (!PathFinder::TryWalk(ob))
            {
                ob->dir = nodir;
                return false;
            }
            return true;
        }
    }
    else if (ob->tiley == dtiley)
    {
        if (l == dtilex)
        {
            ob->dir = west;
            if (!PathFinder::TryWalk(ob))
            {
                ob->dir = nodir;
                return false;
            }
            return true;
        }
        else if (r == dtilex)
        {
            ob->dir = east;
            if (!PathFinder::TryWalk(ob))
            {
                ob->dir = nodir;
                return false;
            }
            return true;
        }
    }
    p1 = searchdata;
    p3 = searchDataAt(ob->tilex, ob->tiley);
    for (; p1 < p3; p1++)
        *p1 = 0;
    *((CmdInd *)p1) = 1;
    p1 += sizeof(CmdInd);
    for (; p1 < sdqstart; p1++)
        *p1 = 0;
    p2 = p1;

    tx = (byte)ob->tilex;
    ty = (byte)ob->tiley;
    *(p2++) = tx;
    *(p2++) = ty;
    *(p2++) = (byte)nodir;
    *(p2++) = costAt(tx,ty);

    Cost minCost = 0;
    dirtype minDir = nodir;
    Cost nextCost;
    //std::cerr << "**" << std::endl;

    for (; p1 < p2; )
    {
        tx = *(p1++);
        ty = *(p1++);
        tdir = *(p1++);
        tcost = *(p1++);
        //std::cerr << "(" << (int)tx << "," << (int)ty << ") dir=" << (int)tdir << " cost=" << (int)tcost << std::endl;

        if (minDir != nodir && tcost > minCost)
            continue;

        l = tx - 1;
        t = ty - 1;
        r = tx + 1;
        b = ty + 1;

        if 
            (
                (tx + 1 == dtilex && ty == dtiley) ||
                (tx - 1 == dtilex && ty == dtiley) ||
                (tx == dtilex && ty + 1 == dtiley) ||
                (tx == dtilex && ty - 1 == dtiley)
            )
        {
            minCost = tcost;
            minDir = (dirtype)tdir;
            continue;
        }

        if (ty > 0)
        {
            nextCost = (byte)std::min((int)tcost + (int)costAt(tx, t), 255);

            p3 = searchDataAt(tx, t);
            if 
                (
                    (minDir == nodir || nextCost < minCost) &&
                    CheckTile(ob, tx, t, doorPassage) &&
                    p2 + 4 < searchdata + SEARCHDATASZPF &&
                    (
                        *((CmdInd *)p3) == 0 ||
                        nextCost < cmdPtr(*((CmdInd *)p3) - 1)[3]
                    )
                )
            {
                if (*((CmdInd *)p3) != 0)
                {
                    p4 = cmdPtr(*((CmdInd *)p3) - 1);
                    p4[3] = nextCost;
                    p4[2] = (tdir != nodir ? tdir : north);

                    if (p4 < p1)
                    {
                        *((CmdInd *)p3) = ((p2 - sdqstart) / 4) + 1;
                        memcpy(p2, p4, 4);
                        p2 += 4;
                    }
                }
                else
                {
                    *((CmdInd *)p3) = ((p2 - sdqstart) / 4) + 1;
                    *(p2++) = tx;
                    *(p2++) = t;
                    *(p2++) = (tdir != nodir ? tdir : north);
                    *(p2++) = nextCost;
                }
            }
        }

        if (ty < 63)
        {
            nextCost = (byte)std::min((int)tcost + (int)costAt(tx, b), 255);

            p3 = searchDataAt(tx, b);
            if 
                (
                    (minDir == nodir || nextCost < minCost) &&
                    CheckTile(ob, tx, b, doorPassage) &&
                    p2 + 4 < searchdata + SEARCHDATASZPF &&
                    (
                        *((CmdInd *)p3) == 0 ||
                        nextCost < cmdPtr(*((CmdInd *)p3) - 1)[3]
                    )
                )
            {
                if (*((CmdInd *)p3) != 0)
                {
                    p4 = cmdPtr(*((CmdInd *)p3) - 1);
                    p4[3] = nextCost;
                    p4[2] = (tdir != nodir ? tdir : south);

                    if (p4 < p1)
                    {
                        *((CmdInd *)p3) = ((p2 - sdqstart) / 4) + 1;
                        memcpy(p2, p4, 4);
                        p2 += 4;
                    }
                }
                else
                {
                    *((CmdInd *)p3) = ((p2 - sdqstart) / 4) + 1;
                    *(p2++) = tx;
                    *(p2++) = b;
                    *(p2++) = (tdir != nodir ? tdir : south);
                    *(p2++) = nextCost;
                }
            }
        }

        if (tx > 0)
        {
            nextCost = (byte)std::min((int)tcost + (int)costAt(l, ty), 255);

            p3 = searchDataAt(l, ty);
            if 
                (
                    (minDir == nodir || nextCost < minCost) &&
                    CheckTile(ob, l, ty, doorPassage) &&
                    p2 + 4 < searchdata + SEARCHDATASZPF &&
                    (
                        *((CmdInd *)p3) == 0 ||
                        nextCost < cmdPtr(*((CmdInd *)p3) - 1)[3]
                    )
                )
            {
                if (*((CmdInd *)p3) != 0)
                {
                    p4 = cmdPtr(*((CmdInd *)p3) - 1);
                    p4[3] = nextCost;
                    p4[2] = (tdir != nodir ? tdir : west);

                    if (p4 < p1)
                    {
                        *((CmdInd *)p3) = ((p2 - sdqstart) / 4) + 1;
                        memcpy(p2, p4, 4);
                        p2 += 4;
                    }
                }
                else
                {
                    *((CmdInd *)p3) = ((p2 - sdqstart) / 4) + 1;
                    *(p2++) = l;
                    *(p2++) = ty;
                    *(p2++) = (tdir != nodir ? tdir : west);
                    *(p2++) = nextCost;
                }
            }
        }

        if (tx < 63)
        {
            nextCost = (byte)std::min((int)tcost + (int)costAt(r, ty), 255);

            p3 = searchDataAt(r, ty);
            if 
                (
                    (minDir == nodir || nextCost < minCost) &&
                    CheckTile(ob, r, ty, doorPassage) &&
                    p2 + 4 < searchdata + SEARCHDATASZPF &&
                    (
                        *((CmdInd *)p3) == 0 ||
                        nextCost < cmdPtr(*((CmdInd *)p3) - 1)[3]
                    )
                )
            {
                if (*((CmdInd *)p3) != 0)
                {
                    p4 = cmdPtr(*((CmdInd *)p3) - 1);
                    p4[3] = nextCost;
                    p4[2] = (tdir != nodir ? tdir : east);

                    if (p4 < p1)
                    {
                        *((CmdInd *)p3) = ((p2 - sdqstart) / 4) + 1;
                        memcpy(p2, p4, 4);
                        p2 += 4;
                    }
                }
                else
                {
                    *((CmdInd *)p3) = ((p2 - sdqstart) / 4) + 1;
                    *(p2++) = r;
                    *(p2++) = ty;
                    *(p2++) = (tdir != nodir ? tdir : east);
                    *(p2++) = nextCost;
                }
            }
        }
    }

    if (minDir != nodir)
    {
        ob->dir = minDir;
        if (PathFinder::TryWalk(ob))
            return true;
    }

    ob->dir = nodir;
    return false;
}

boolean PathFinder::CheckTile(objtype *ob, int x, int y, int unused)
{
    if (actorat[x][y] & 0x80)
    {
        const int lock = actorat[x][y] & 0x7f;
        if (lock >= dr_lock1 && lock <= dr_lock4)
            return (keys & (1 << (lock - dr_lock1))) != 0;
        return true;
    }

    return actorat[x][y] == 0;
}

#define CHECKSIDE(x,y)                              \
{                                                   \
    if (!PathFinder::CheckTile (ob, x, y))          \
    {                                               \
        return false;                               \
    }                                               \
}

boolean PathFinder::TryWalk (objtype *ob)
{
    switch (ob->dir)
    {
        case north:
            CHECKSIDE(ob->tilex,ob->tiley-1);
            ob->tiley--;
            break;
        case east:
            CHECKSIDE(ob->tilex+1,ob->tiley);
            ob->tilex++;
            break;
        case south:
            CHECKSIDE(ob->tilex,ob->tiley+1);
            ob->tiley++;
            break;
        case west:
            CHECKSIDE(ob->tilex-1,ob->tiley);
            ob->tilex--;
            break;
        case nodir:
            return false;

        default:
            Quit ("Walk: Bad dir");
    }

    return true;
}

namespace PathFinder
{
    class KeyLoc
    {
    public:
        typedef std::vector<KeyLoc> Vec;

        int key;
        lwlib::Point2i tilePos;
        bool tried;

        KeyLoc() : key(0), tried(false)
        {
        }
    };

    KeyLoc::Vec keyLocs;

    class ResetKeyTried
    {
    public:
        void operator()(KeyLoc &x) const
        {
            x.tried = false;
        }
    };

    class KeyNotOwnedOrTried
    {
        int keys;

    public:
        explicit KeyNotOwnedOrTried(int owned) : keys(owned)
        {
        }

        bool operator()(const KeyLoc &x) const
        {
            return !(keys & (1 << x.key)) && !x.tried;
        }
    };
}


void PathFinder::Traverse (int stilex, int stiley, int dtilex, int dtiley)
{
    const int dtilex0 = dtilex;
    const int dtiley0 = dtiley;

    memset(travat, 0, sizeof(travat));

    objtype ob;
    ob.dir = nodir;
    ob.tilex = stilex;
    ob.tiley = stiley;

    byte colbit = 0;

    travat[ob.tilex][ob.tiley] = (1 << colbit);

    keys = 0;

    int keyTarget = 0;
    std::for_each(keyLocs.begin(), keyLocs.end(), ResetKeyTried());

retry:
    while (PathFinder::SelectNextDir (&ob, dtilex, dtiley) && ob.dir != nodir)
    {
        travat[ob.tilex][ob.tiley] |= (1 << colbit);

        if (ob.tilex == dtilex && ob.tiley == dtiley)
        {
            if (keyTarget)
            {
                std::cerr << "found key" << keyTarget << std::endl;
                std::for_each(keyLocs.begin(), keyLocs.end(), ResetKeyTried());
                keys |= keyTarget;
                keyTarget = 0;
                stilex = dtilex;
                stiley = dtiley;
                dtilex = dtilex0;
                dtiley = dtiley0;
                colbit = std::min(colbit + 1, 7);
                goto retry;
            }
            break;
        }
    }

    if (!(ob.tilex == dtilex && ob.tiley == dtiley))
    {
        KeyLoc::Vec::iterator it = std::find_if(keyLocs.begin(), keyLocs.end(),
            KeyNotOwnedOrTried(keys));
        if (it != keyLocs.end())
        {
            KeyLoc &keyLoc = *it;
            keyLoc.tried = true;
            keyTarget = (1 << keyLoc.key);
            std::cerr << "trying key" << keyTarget << std::endl;
            ob.dir = nodir;
            ob.tilex = stilex;
            ob.tiley = stiley;
            vec2_get(keyLoc.tilePos, dtilex, dtiley);
            colbit = std::min(colbit + 1, 7);
            goto retry;
        }
    }
}

void PathFinder::Clear (void)
{
    memset(travat, 0, sizeof(travat));
    keyLocs.clear();
}

void PathFinder::AddKeyLoc (int x, int y, int key)
{
    KeyLoc keyLoc;
    keyLoc.key = key;
    keyLoc.tilePos = lwlib::vec2i(x, y);
    keyLocs.push_back(keyLoc);
}
