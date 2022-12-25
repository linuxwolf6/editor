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
    extern Actor *actor;
    extern std::vector<std::string> *sprites;
    void preparenewactor();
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
%token TOK_NATIVEGAMEEXT
%token TOK_EXTSPRITEPATH
%token TOK_EXTTEXTUREPATH
%token TOK_MAPPATH
%token TOK_WADPATH
%token TOK_NUMMAPS
%token TOK_NATIVESPRITES
%token TOK_NATIVETEXTURES
%token TOK_EXTSPRITES
%token TOK_EXTTEXTURES
%token TOK_ACTOR
%token TOK_NAME
%token TOK_ROTATIONS
%token TOK_STANDSPRITE
%token TOK_PATROLSPRITE
%token TOK_OLDNUM
%token TOK_TEXTUREEAST
%token TOK_TEXTURENORTH
%token TOK_TEXTURESOUTH
%token TOK_TEXTUREWEST
%token TOK_TILEMODE
%token TOK_TEXTURETILE
%token TOK_TEXTURESECTOR
%token TOK_TEXTUREZONE
%token TOK_TEXTUREPREVIEW
%token TOK_TEXTUREPICKER
%token TOK_TEXTURETILEBOX
%token TOK_TEXTURETHING
%token TOK_TEXTURETRIGGER
%token TOK_YANKMODE
%token TOK_TEXTUREFLOOR
%token TOK_TEXTURECEILING
%token TOK_FLOORCEILINGTOGGLE
%token TOK_SIDEPANE

%%
document:       elemseq
              ;

elemseq:       /* empty */
              | elemseq elem
              ;

elem:           globprop
              | nativespriteseq
              | nativetextureseq
              | extspriteseq
              | exttextureseq
              | actor
              | sidepane
              ;

sidepane:       TOK_SIDEPANE '{' tilemode yankmode floorceilingtoggle '}'
              ;

nativespriteseq:   TOK_NATIVESPRITES          { UwefDoc::sprites = &UwefDoc::doc->nativeSprites; }
                   '{' spriteseq '}'
                 ;

nativetextureseq:  TOK_NATIVETEXTURES         { UwefDoc::sprites = &UwefDoc::doc->nativeTextures; }
                   '{' spriteseq '}'
                 ;

extspriteseq:      TOK_EXTSPRITES             { UwefDoc::sprites = &UwefDoc::doc->extSprites; }
                   '{' spriteseq '}'
                 ;

exttextureseq:     TOK_EXTTEXTURES            { UwefDoc::sprites = &UwefDoc::doc->extTextures; }
                   '{' spriteseq '}'
                 ;

spriteseq:       /* empty */
               | sprite spriteseq2
               ;

spriteseq2:      /* empty */
               | ',' sprite spriteseq2
               ;

sprite:          TOK_STRING                            { UwefDoc::sprites->push_back($1); }
               ;

globprop:        TOK_NATIVEGAMEEXT '=' TOK_STRING ';'  { UwefDoc::doc->nativeGameExt = $3; }
               | TOK_EXTSPRITEPATH '=' TOK_STRING ';'  { UwefDoc::doc->extSpritePath = $3; }
               | TOK_EXTTEXTUREPATH '=' TOK_STRING ';' { UwefDoc::doc->extTexturePath = $3; }
               | TOK_MAPPATH '=' TOK_STRING ';'        { UwefDoc::doc->mapPath = $3; }
               | TOK_WADPATH '=' TOK_STRING ';'        { UwefDoc::doc->wadPath = $3; }
               | TOK_NUMMAPS '=' TOK_NUM ';'           { UwefDoc::doc->numMaps = $3; }
               ;

actor:           TOK_ACTOR '{'                         { UwefDoc::preparenewactor(); }
                 actorpropseq '}'
               ;

actorpropseq:    /* empty */
               | actorpropseq actorprop
               ;

actorprop:       TOK_NAME '=' TOK_STRING ';'           { UwefDoc::actor->name = $3; }
               | TOK_ROTATIONS '=' TOK_NUM ';'         { UwefDoc::actor->rotations = $3; }
               | TOK_STANDSPRITE '=' TOK_STRING ';'    { UwefDoc::actor->standSprite = $3; }
               | TOK_PATROLSPRITE '=' TOK_STRING ';'   { UwefDoc::actor->patrolSprite = $3; }
               | TOK_OLDNUM '=' TOK_NUM ';'            { UwefDoc::actor->oldnum = $3; }
               ;

tilemode:        TOK_TILEMODE '{' tilemodepropseq '}'
               ;

tilemodepropseq: /* empty */
               | tilemodepropseq tilemodeprop
               ;

tilemodeprop:    TOK_TEXTUREEAST '=' TOK_STRING ';'     { UwefDoc::doc->tileMode.textureEast = $3; }
               | TOK_TEXTURENORTH '=' TOK_STRING ';'    { UwefDoc::doc->tileMode.textureNorth = $3; }
               | TOK_TEXTURESOUTH '=' TOK_STRING ';'    { UwefDoc::doc->tileMode.textureSouth = $3; }
               | TOK_TEXTUREWEST '=' TOK_STRING ';'     { UwefDoc::doc->tileMode.textureWest = $3; }
               ;

yankmode:        TOK_YANKMODE '{' yankmodepropseq '}'
               ;

yankmodepropseq: /* empty */
               | yankmodepropseq yankmodeprop
               ;

yankmodeprop:    TOK_TEXTURETILE '=' TOK_STRING ';'     { UwefDoc::doc->yankMode.textureTile = $3; }
               | TOK_TEXTURESECTOR '=' TOK_STRING ';'   { UwefDoc::doc->yankMode.textureSector = $3; }
               | TOK_TEXTUREZONE '=' TOK_STRING ';'     { UwefDoc::doc->yankMode.textureZone = $3; }
               | TOK_TEXTUREPREVIEW '=' TOK_STRING ';'  { UwefDoc::doc->yankMode.texturePreview = $3; }
               | TOK_TEXTUREPICKER '=' TOK_STRING ';'   { UwefDoc::doc->yankMode.texturePicker = $3; }
               | TOK_TEXTURETILEBOX '=' TOK_STRING ';'  { UwefDoc::doc->yankMode.textureTileBox = $3; }
               | TOK_TEXTURETHING '=' TOK_STRING ';'    { UwefDoc::doc->yankMode.textureThing = $3; }
               | TOK_TEXTURETRIGGER '=' TOK_STRING ';'  { UwefDoc::doc->yankMode.textureTrigger = $3; }
               ;

floorceilingtoggle:             TOK_FLOORCEILINGTOGGLE '{' floorceilingtogglepropseq '}'
                              ;

floorceilingtogglepropseq:      /* empty */
                              | floorceilingtogglepropseq floorceilingtoggleprop
                              ;

floorceilingtoggleprop:         TOK_TEXTUREFLOOR '=' TOK_STRING ';'    { UwefDoc::doc->floorCeilingToggle.textureFloor = $3; }
                              | TOK_TEXTURECEILING '=' TOK_STRING ';'  { UwefDoc::doc->floorCeilingToggle.textureCeiling = $3; }
                              ;
%%

int yyuweferror (char *s)
{
    fprintf(stderr, "%s\n", s);
}

namespace UwefDoc
{
    Document *doc;
    Actor *actor;
    std::vector<std::string> *sprites;

    void preparenewactor()
    {
        doc->actors.push_back(Actor());
        actor = &doc->actors.back();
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
