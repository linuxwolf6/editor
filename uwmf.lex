%{
#include "uwmf.tab.h"
%}

DIGIT        [0-9]

%%

[+-]?[0-9]*[.][0-9]+      { yyuwmflval.dnum = strtod(yytext, NULL); return TOK_DOUBLE; }
[+-]?[0-9]+               { yyuwmflval.num = atoi(yytext); return TOK_NUM; }
\"(\\.|[^"\\])*\"         { yyuwmflval.lit = yytext; return TOK_STRING; }
true                      { yyuwmflval.enabled = true; return TOK_BOOL; }
false                     { yyuwmflval.enabled = false; return TOK_BOOL; }
[/][/].*                  { /* DO NOTHING */ }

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
thing             { return TOK_THING; }
type              { return TOK_TYPE; }
angle             { return TOK_ANGLE; }
ambush            { return TOK_AMBUSH; }
patrol            { return TOK_PATROL; }
skill1            { return TOK_SKILL1; }
skill2            { return TOK_SKILL2; }
skill3            { return TOK_SKILL3; }
skill4            { return TOK_SKILL4; }
action            { return TOK_ACTION; }
arg0              { return TOK_ARG0; }
arg1              { return TOK_ARG1; }
arg2              { return TOK_ARG2; }
arg3              { return TOK_ARG3; }
arg4              { return TOK_ARG4; }
activateEast      { return TOK_ACTIVATEEAST; }
activateNorth     { return TOK_ACTIVATENORTH; }
activateSouth     { return TOK_ACTIVATESOUTH; }
activateWest      { return TOK_ACTIVATEWEST; }
playerCross       { return TOK_PLAYERCROSS; }
monsterUse        { return TOK_MONSTERUSE; }
repeatable        { return TOK_REPEATABLE; }
secret            { return TOK_SECRET; }
trigger           { return TOK_TRIGGER; }
[{};=xyz]         { return *yytext; }

%%

int yyuwmfwrap(void)
{
    return 1;
}
