#ifndef WL_APPDEF_H
#define WL_APPDEF_H

#include "wx/defs.h"

enum class WolfWxID
{
    YANKMODE = 100,
    YANKMODE_TILE,
    YANKMODE_SECTOR,
    YANKMODE_ZONE,
    YANKMODE_PREVIEW,
    YANKMODE_THING,
    YANKMODE_TRIGGER,
    YANKMODE_TEXTURE,
    YANKMODE_PICKER,
    PICKER,
    PICKER_ACTOR,
    PICKER_TEXTURE,
    PASTETILE,
    ZOOMIN,
    ZOOMOUT,
    TILEMODE,
    TILEMODE_NORTH,
    TILEMODE_SOUTH,
    TILEMODE_EAST,
    TILEMODE_WEST,
    NEXT,
    PREV,
};

void            WolfInit (int argc, char *argv[]);
void            WolfPaint ();
void            WolfResizeCanvas ( int x, int y );
bool            WolfProcessWxKey (std::pair<wxChar, int> wxKey);

void            ReadConfig(void);
void            WriteConfig(void);

#define MAX_CONF_STR 120
extern  char     conf_gamedesc[MAX_CONF_STR];
extern  char     conf_gamepath[MAX_CONF_STR];

#endif
