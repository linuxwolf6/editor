%{
#include <iostream>
#include <stdio.h>
#include "uwmfdoc.h"
int yyuwmflex();
int yyuwmferror(char *s);
void yyuwmfpushbuffer(FILE *fp);
void yyuwmfpopbuffer();

namespace UwmfDoc
{
    extern Document *doc;
    extern Tile *tile;
    extern Sector *sector;
    extern Zone *zone;
    extern Plane *plane;
    extern Planemap *planemap;
    extern Thing *thing;
    extern Trigger *trigger;
    void preparenewtile();
    void preparenewsector();
    void preparenewzone();
    void preparenewplane();
    void preparenewplanemap();
    void preparenewthing();
    void preparenewtrigger();
}
%}

%union {
    int num;
    char *lit;
    bool enabled;
    double dnum;
}
%token <num> TOK_NUM
%token <lit> TOK_STRING
%token <enabled> TOK_BOOL
%token <dnum> TOK_DOUBLE
%token TOK_NAMESPACE
%token TOK_NAME
%token TOK_WADNAME
%token TOK_TILESIZE
%token TOK_WIDTH
%token TOK_HEIGHT
%token TOK_TILE
%token TOK_TEXTUREEAST
%token TOK_TEXTURENORTH
%token TOK_TEXTURESOUTH
%token TOK_TEXTUREWEST
%token TOK_BLOCKINGEAST
%token TOK_BLOCKINGNORTH
%token TOK_BLOCKINGSOUTH
%token TOK_BLOCKINGWEST
%token TOK_OFFSETVERTICAL
%token TOK_OFFSETHORIZONTAL
%token TOK_DONTOVERLAY
%token TOK_BRIGHT
%token TOK_DECAL
%token TOK_RAYPASS
%token TOK_MAPPED
%token TOK_COMMENT
%token TOK_SOUNDSEQUENCE
%token TOK_TEXTUREOVERHEAD
%token TOK_SLIDESTYLE
%token TOK_TEXTUREFLIP
%token TOK_SECTOR
%token TOK_TEXTURECEILING
%token TOK_TEXTUREFLOOR
%token TOK_ZONE
%token TOK_PLANE
%token TOK_DEPTH
%token TOK_PLANEMAP
%token TOK_THING
%token TOK_TYPE
%token TOK_ANGLE
%token TOK_AMBUSH
%token TOK_PATROL
%token TOK_SKILL1
%token TOK_SKILL2
%token TOK_SKILL3
%token TOK_SKILL4
%token TOK_ACTION
%token TOK_ARG0
%token TOK_ARG1
%token TOK_ARG2
%token TOK_ARG3
%token TOK_ARG4
%token TOK_ACTIVATEEAST
%token TOK_ACTIVATENORTH
%token TOK_ACTIVATESOUTH
%token TOK_ACTIVATEWEST
%token TOK_PLAYERCROSS
%token TOK_PLAYERUSE
%token TOK_MONSTERUSE
%token TOK_MONSTERUSEFILTER
%token TOK_REPEATABLE
%token TOK_SECRET
%token TOK_TRIGGER

%type <dnum> getnumber
%type <dnum> tagnum

%%
document:       elemseq
              ;

elemseq:       /* empty */
              | elemseq elem
              ;

elem:           globprop
              | tile
              | sector
              | zone
              | plane
              | planemap
              | thing
              | trigger
              ;

globprop:       TOK_NAMESPACE '=' TOK_STRING ';' { UwmfDoc::doc->globProp.ns = $3; }
              | TOK_NAME '=' TOK_STRING ';'      { UwmfDoc::doc->globProp.name = $3; }
              | TOK_WADNAME '=' TOK_STRING ';'   { UwmfDoc::doc->globProp.wadName = $3; }
              | TOK_TILESIZE '=' TOK_NUM ';'     { UwmfDoc::doc->globProp.tileSize = $3; }
              | TOK_WIDTH '=' TOK_NUM ';'        { UwmfDoc::doc->globProp.width = $3; }
              | TOK_HEIGHT '=' TOK_NUM ';'       { UwmfDoc::doc->globProp.height = $3; }
              ;

tile:           TOK_TILE '{'                     { UwmfDoc::preparenewtile(); }
                tilepropseq '}'
              ;

tilepropseq:   /* empty */
              | tilepropseq tileprop
              ;

tileprop:       TOK_TEXTUREEAST '=' TOK_STRING ';'     { UwmfDoc::tile->textureEast = $3; }
              | TOK_TEXTURENORTH '=' TOK_STRING ';'    { UwmfDoc::tile->textureNorth = $3; }
              | TOK_TEXTURESOUTH '=' TOK_STRING ';'    { UwmfDoc::tile->textureSouth = $3; }
              | TOK_TEXTUREWEST '=' TOK_STRING ';'     { UwmfDoc::tile->textureWest = $3; }
              | TOK_BLOCKINGEAST '=' TOK_BOOL ';'      { UwmfDoc::tile->blockingEast = $3; }
              | TOK_BLOCKINGNORTH '=' TOK_BOOL ';'     { UwmfDoc::tile->blockingNorth = $3; }
              | TOK_BLOCKINGSOUTH '=' TOK_BOOL ';'     { UwmfDoc::tile->blockingSouth = $3; }
              | TOK_BLOCKINGWEST '=' TOK_BOOL ';'      { UwmfDoc::tile->blockingWest = $3; }
              | TOK_OFFSETVERTICAL '=' TOK_BOOL ';'    { UwmfDoc::tile->offsetVertical = $3; }
              | TOK_OFFSETHORIZONTAL '=' TOK_BOOL ';'  { UwmfDoc::tile->offsetHorizontal = $3; }
              | TOK_DONTOVERLAY '=' TOK_BOOL ';'       { UwmfDoc::tile->dontOverlay = $3; }
              | TOK_BRIGHT '=' TOK_BOOL ';'            { UwmfDoc::tile->bright = $3; }
              | TOK_DECAL '=' TOK_BOOL ';'             { UwmfDoc::tile->decal = $3; }
              | TOK_RAYPASS '=' TOK_BOOL ';'           { UwmfDoc::tile->raypass = $3; }
              | TOK_MAPPED '=' TOK_NUM ';'             { UwmfDoc::tile->mapped.val() = $3; }
              | TOK_COMMENT '=' TOK_STRING ';'         { UwmfDoc::tile->comment = $3; }
              | TOK_SOUNDSEQUENCE '=' TOK_STRING ';'   { UwmfDoc::tile->soundSequence.val() = $3; }
              | TOK_TEXTUREOVERHEAD '=' TOK_STRING ';' { UwmfDoc::tile->textureOverhead.val() = $3; }
              | TOK_SLIDESTYLE '=' TOK_NUM ';'         { UwmfDoc::tile->slideStyle = $3; }
              | TOK_TEXTUREFLIP '=' TOK_BOOL ';'       { UwmfDoc::tile->textureFlip = $3; }
              ;

sector:         TOK_SECTOR '{' { UwmfDoc::preparenewsector(); }
                sectorpropseq '}'
              ;

sectorpropseq:   /* empty */
              | sectorpropseq sectorprop
              ;

sectorprop:     TOK_TEXTURECEILING '=' TOK_STRING ';'  { UwmfDoc::sector->textureCeiling = $3; }
              | TOK_TEXTUREFLOOR '=' TOK_STRING ';'    { UwmfDoc::sector->textureFloor = $3; }
              | TOK_COMMENT '=' TOK_STRING ';'         { UwmfDoc::sector->comment = $3; }
              ;

zone:           TOK_ZONE '{'                           { UwmfDoc::preparenewzone(); }
                zonepropseq '}'
              ;

zonepropseq:    /* empty */
              | zonepropseq zoneprop
              ;

zoneprop:       TOK_COMMENT '=' TOK_STRING ';'         { UwmfDoc::zone->comment = $3; }
              ;

plane:          TOK_PLANE '{'                          { UwmfDoc::preparenewplane(); }
                planepropseq '}'
              ;

planepropseq:   /* empty */
              | planepropseq planeprop
              ;

planeprop:      TOK_COMMENT '=' TOK_STRING ';'         { UwmfDoc::plane->comment = $3; }
              | TOK_DEPTH '=' TOK_NUM ';'              { UwmfDoc::plane->depth = $3; }
              ;

planemap:       TOK_PLANEMAP '{'                       { UwmfDoc::preparenewplanemap(); }
                spotseq '}'
              ;

spotseq:        spot
              | spotseq ',' spot
              ;

spot:           '{' TOK_NUM ',' TOK_NUM ',' TOK_NUM tagnum '}'  { UwmfDoc::planemap->spots.push_back(UwmfDoc::Planemap::Spot($2,$4,$6,$7)); }
              ;

tagnum:         /* empty */                            { $$ = 0; }
              | ',' TOK_NUM                            { $$ = $2; }
              ;

thing:          TOK_THING '{'                          { UwmfDoc::preparenewthing(); }
                thingpropseq '}'
              ;

thingpropseq:   /* empty */
              | thingpropseq thingprop
              ;

thingprop:      TOK_TYPE '=' TOK_STRING ';'            { UwmfDoc::thing->type = $3; }
              | 'x' '=' getnumber ';'                  { UwmfDoc::thing->x = $3; }
              | 'y' '=' getnumber ';'                  { UwmfDoc::thing->y = $3; }
              | 'z' '=' getnumber ';'                  { UwmfDoc::thing->z = $3; }
              | TOK_ANGLE '=' TOK_NUM ';'              { UwmfDoc::thing->angle = $3; }
              | TOK_AMBUSH '=' TOK_BOOL ';'            { UwmfDoc::thing->ambush = $3; }
              | TOK_PATROL '=' TOK_BOOL ';'            { UwmfDoc::thing->patrol = $3; }
              | TOK_SKILL1 '=' TOK_BOOL ';'            { UwmfDoc::thing->skill1 = $3; }
              | TOK_SKILL2 '=' TOK_BOOL ';'            { UwmfDoc::thing->skill2 = $3; }
              | TOK_SKILL3 '=' TOK_BOOL ';'            { UwmfDoc::thing->skill3 = $3; }
              | TOK_SKILL4 '=' TOK_BOOL ';'            { UwmfDoc::thing->skill4 = $3; }
              | TOK_COMMENT '=' TOK_STRING ';'         { UwmfDoc::thing->comment = $3; }
              ;

getnumber:      TOK_NUM                                { $$ = (double)$1; }
              | TOK_DOUBLE
              ;

trigger:        TOK_TRIGGER '{'                        { UwmfDoc::preparenewtrigger(); }
                triggerpropseq '}'
              ;

triggerpropseq:   /* empty */
              | triggerpropseq triggerprop
              ;

triggerprop:    'x' '=' TOK_NUM ';'                    { UwmfDoc::trigger->x = $3; }
              | 'y' '=' TOK_NUM ';'                    { UwmfDoc::trigger->y = $3; }
              | 'z' '=' TOK_NUM ';'                    { UwmfDoc::trigger->z = $3; }
              | TOK_ACTION '=' TOK_STRING ';'          { UwmfDoc::trigger->action = $3; }
              | TOK_ARG0 '=' TOK_NUM ';'               { UwmfDoc::trigger->arg0 = $3; }
              | TOK_ARG1 '=' TOK_NUM ';'               { UwmfDoc::trigger->arg1 = $3; }
              | TOK_ARG2 '=' TOK_NUM ';'               { UwmfDoc::trigger->arg2 = $3; }
              | TOK_ARG3 '=' TOK_NUM ';'               { UwmfDoc::trigger->arg3 = $3; }
              | TOK_ARG4 '=' TOK_NUM ';'               { UwmfDoc::trigger->arg4 = $3; }
              | TOK_ACTIVATEEAST '=' TOK_BOOL ';'      { UwmfDoc::trigger->activateEast = $3; }
              | TOK_ACTIVATENORTH '=' TOK_BOOL ';'     { UwmfDoc::trigger->activateNorth = $3; }
              | TOK_ACTIVATESOUTH '=' TOK_BOOL ';'     { UwmfDoc::trigger->activateSouth = $3; }
              | TOK_ACTIVATEWEST '=' TOK_BOOL ';'      { UwmfDoc::trigger->activateWest = $3; }
              | TOK_PLAYERCROSS '=' TOK_BOOL ';'       { UwmfDoc::trigger->playerCross = $3; }
              | TOK_PLAYERUSE '=' TOK_BOOL ';'         { UwmfDoc::trigger->playerUse = $3; }
              | TOK_MONSTERUSE '=' TOK_BOOL ';'        { UwmfDoc::trigger->monsterUse = $3; }
              | TOK_MONSTERUSEFILTER '=' TOK_NUM ';'   { UwmfDoc::trigger->monsterUseFilter = $3; }
              | TOK_REPEATABLE '=' TOK_BOOL ';'        { UwmfDoc::trigger->repeatable = $3; }
              | TOK_SECRET '=' TOK_BOOL ';'            { UwmfDoc::trigger->secret = $3; }
              ;
%%

int yyuwmferror (char *s)
{
    fprintf(stderr, "%s\n", s);
}

namespace UwmfDoc
{
    Document *doc;
    Tile *tile;
    Sector *sector;
    Zone *zone;
    Plane *plane;
    Planemap *planemap;
    Thing *thing;
    Trigger *trigger;

    void preparenewtile()
    {
        doc->tiles.push_back(Tile());
        tile = &doc->tiles.back();
    }

    void preparenewsector()
    {
        doc->sectors.push_back(Sector());
        sector = &doc->sectors.back();
    }

    void preparenewzone()
    {
        doc->zones.push_back(Zone());
        zone = &doc->zones.back();
    }

    void preparenewplane()
    {
        doc->planes.push_back(Plane());
        plane = &doc->planes.back();
    }

    void preparenewplanemap()
    {
        doc->planemaps.push_back(Planemap());
        planemap = &doc->planemaps.back();
    }

    void preparenewthing()
    {
        doc->things.push_back(Thing());
        thing = &doc->things.back();
    }

    void preparenewtrigger()
    {
        doc->triggers.push_back(Trigger());
        trigger = &doc->triggers.back();
    }

    void parse(FILE *fp, Document &out)
    {
        doc = &out;

        yyuwmfpushbuffer(fp);
        yyuwmfparse();
        yyuwmfpopbuffer();
    }
}

#ifdef STANDALONEPARSER
int main(int argc, char **argv)
{
    yyuwmfdebug=1;

    FILE *fp = argc>=2 ? fopen(argv[1], "r") : stdin;

    UwmfDoc::Document doc;
    parse(fp, doc);

    if (fp != stdin)
        fclose(fp);
    return 0;
}
#endif
