%{
#include <iostream>
#include <stdio.h>
#include "uwefdoc.h"
int yyuweflex();
int yyuweferror(char *s);
void yyuwefpushbuffer(FILE *fp);
void yyuwefpopbuffer();

namespace UwefDoc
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
%token TOK_MAPPED
%token TOK_COMMENT
%token TOK_SOUNDSEQUENCE
%token TOK_TEXTUREOVERHEAD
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
%token TOK_REPEATABLE
%token TOK_SECRET
%token TOK_TRIGGER

%type <dnum> getnumber

%%
document:       elemseq
              ;

elemseq:       /* empty */
              | elemseq elem
              ;

elem:           globprop
              | nativesprites
              | actor
              ;

globprop:       TOK_NATIVEGAMEEXT '=' TOK_STRING ';'   { UwefDoc::doc->nativeGameExt = $3; }
              ;

actor:          TOK_ACTOR '{'                     { UwefDoc::preparenewactor(); }
                actorpropseq '}'
              ;

actorpropseq:   /* empty */
              | actorpropseq actorprop
              ;

actorprop:      TOK_NAME '=' TOK_STRING ';'            { UwefDoc::actor->name = $3; }
              | TOK_ROTATIONS '=' TOK_NUM ';'          { UwefDoc::actor->rotations = $3; }
              | TOK_STANDSPRITE '=' TOK_STRING ';'     { UwefDoc::actor->standSprite = $3; }
              | TOK_PATROLSPRITE '=' TOK_STRING ';'    { UwefDoc::actor->patrolSprite = $3; }
              ;
%%

int yyuweferror (char *s)
{
    fprintf(stderr, "%s\n", s);
}

namespace UwefDoc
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

        yyuwefpushbuffer(fp);
        yyuwefparse();
        yyuwefpopbuffer();
    }
}

#ifdef STANDALONEPARSER
int main(int argc, char **argv)
{
    yyuwefdebug=1;

    FILE *fp = argc>=2 ? fopen(argv[1], "r") : stdin;

    UwefDoc::Document doc;
    parse(fp, doc);

    if (fp != stdin)
        fclose(fp);
    return 0;
}
#endif
