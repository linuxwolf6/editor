%{
#include "uwmf.h"
int yylex();
int yyerror(char *s);

extern Uwmf::Document *doc;
extern Uwmf::Tile *tile;
void preparenewtile():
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

%%
document:       globpropseq
              ;

globpropseq:   /* empty */
              | globpropseq globprop
              ;

globprop:       TOK_NAMESPACE '=' TOK_STRING ';' { doc->globProp.ns = $3; }
              | TOK_NAME '=' TOK_STRING ';'      { doc->globProp.name = $3; }
              | TOK_TILESIZE '=' TOK_NUM ';'     { doc->globProp.tileSize = $3; }
              | TOK_WIDTH '=' TOK_NUM ';'        { doc->globProp.width = $3; }
              | TOK_HEIGHT '=' TOK_NUM ';'       { doc->globProp.height = $3; }
              ;

tileseq:       /* empty */
              | tileseq tile
              ;

tile:           TOK_TILE '{' { preparenewtile(); }
                tilepropseq '}'
              ;

tilepropseq:   /* empty */
              | tilepropseq tileprop
              ;

tileprop:       TOK_TEXTUREEAST '=' TOK_STRING ';' { tile->textureEast = $3; }
              | TOK_TEXTURENORTH '=' TOK_STRING ';' { tile->textureNorth = $3; }
              | TOK_TEXTURESOUTH '=' TOK_STRING ';' { tile->textureSouth = $3; }
              | TOK_TEXTUREWEST '=' TOK_STRING ';' { tile->textureWest = $3; }
              | TOK_BLOCKINGEAST '=' TOK_BOOL ';' { tile->blockingEast = $3; }
              | TOK_BLOCKINGNORTH '=' TOK_BOOL ';' { tile->blockingNorth = $3; }
              | TOK_BLOCKINGSOUTH '=' TOK_BOOL ';' { tile->blockingSouth = $3; }
              | TOK_BLOCKINGWEST '=' TOK_BOOL ';' { tile->blockingWest = $3; }
              ;
%%

int yyerror (char *s)
{
    fprintf(stderr, "%s\n", s);
}

Uwmf::Document *doc = new Uwmf::Document();

void preparenewtile()
{
    doc->tiles.push_back(Uwmf::Tile());
    tile = &doc->tiles.back();
}

int main(int argc, char **argv)
{
    yyparse();
    return 0;
}
