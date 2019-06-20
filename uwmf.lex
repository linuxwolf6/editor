%{
#include "uwmf.tab.h"
%}

DIGIT        [0-9]

%%

{DIGIT}+          { yylval.num = atoi(yytext); return TOK_NUM; }
\"(\\.|[^"\\])*\" { yylval.lit = yytext; return TOK_STRING; }
true              { yylval.enabled = true; return TOK_BOOL; }
false             { yylval.enabled = false; return TOK_BOOL; }
namespace         { return TOK_NAMESPACE; }
name              { return TOK_NAME; }
tileSize          { return TOK_TILESIZE; }
width             { return TOK_WIDTH; }
height            { return TOK_HEIGHT; }
tile              { return TOK_TILE; }
textureEast       { return TOK_TEXTUREEAST; }
textureNorth      { return TOK_TEXTURENORTH; }
textureSouth      { return TOK_TEXTURESOUTH; }
textureWest       { return TOK_TEXTUREWEST; }
blockingEast      { return TOK_BLOCKINGEAST; }
blockingNorth     { return TOK_BLOCKINGNORTH; }
blockingSouth     { return TOK_BLOCKINGSOUTH; }
blockingWest      { return TOK_BLOCKINGWEST; }
offsetVertical    { return TOK_OFFSETVERTICAL; }
offsetHorizontal  { return TOK_OFFSETHORIZONTAL; }
dontOverlay       { return TOK_DONTOVERLAY; }
mapped            { return TOK_MAPPED; }
comment           { return TOK_COMMENT; }
soundSequence     { return TOK_SOUNDSEQUENCE; }
textureOverhead   { return TOK_TEXTUREOVERHEAD; }
sector            { return TOK_SECTOR; }
textureCeiling    { return TOK_TEXTURECEILING; }
textureFloor      { return TOK_TEXTUREFLOOR; }
zone              { return TOK_ZONE; }
plane             { return TOK_PLANE; }
depth             { return TOK_DEPTH; }
planeMap          { return TOK_PLANEMAP; }
[;=]              { return *yytext; }

%%
