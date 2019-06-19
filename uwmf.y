%{
#include <iostream>
#include <stdio.h>
#include "uwmfdoc.h"
int yylex();
int yyerror(char *s);

namespace UwmfDoc
{
    extern Document *doc;
    extern Tile *tile;
    void preparenewtile();
}
%}

%union {
    int num;
    char *lit;
    bool enabled;
}
%token <num> TOK_NUM
%token <lit> TOK_STRING
%token <enabled> TOK_BOOL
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

%%
document:       elemseq
              ;

elemseq:       /* empty */
              | elemseq elem
              ;

elem:           globprop
              | tile
              ;

globprop:       TOK_NAMESPACE '=' TOK_STRING ';' { UwmfDoc::doc->globProp.ns = $3; }
              | TOK_NAME '=' TOK_STRING ';'      { UwmfDoc::doc->globProp.name = $3; }
              | TOK_TILESIZE '=' TOK_NUM ';'     { UwmfDoc::doc->globProp.tileSize = $3; }
              | TOK_WIDTH '=' TOK_NUM ';'        { UwmfDoc::doc->globProp.width = $3; }
              | TOK_HEIGHT '=' TOK_NUM ';'       { UwmfDoc::doc->globProp.height = $3; }
              ;

tile:           TOK_TILE '{' { UwmfDoc::preparenewtile(); }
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
              | TOK_MAPPED '=' TOK_NUM ';'             { UwmfDoc::tile->mapped.val() = $3; }
              ;
%%

int yyerror (char *s)
{
    fprintf(stderr, "%s\n", s);
}

namespace UwmfDoc
{
    Document *doc = new Document();
    Tile *tile;

    void preparenewtile()
    {
        doc->tiles.push_back(Tile());
        tile = &doc->tiles.back();
    }
}

int main(int argc, char **argv)
{
    yydebug=1;
    yyparse();
    return 0;
}
