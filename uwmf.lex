%{
#include "uwmf.tab.h"
#define MAX_INCLUDE_DEPTH 10
static YY_BUFFER_STATE include_stack[MAX_INCLUDE_DEPTH];
static int include_stack_ptr = 0;
static char *extractlit(char *p);
%}

%option always-interactive

DIGIT        [0-9]

%%

[+-]?[0-9]*[.][0-9]+      { yyuwmflval.dnum = strtod(yytext, NULL); return TOK_DOUBLE; }
[+-]?[0-9]+               { yyuwmflval.num = atoi(yytext); return TOK_NUM; }
\"(\\.|[^"\\])*\"         { yyuwmflval.lit = extractlit(yytext); return TOK_STRING; }
true                      { yyuwmflval.enabled = true; return TOK_BOOL; }
false                     { yyuwmflval.enabled = false; return TOK_BOOL; }
[/][/].*                  { /* DO NOTHING */ }

namespace         { return TOK_NAMESPACE; }
name              { return TOK_NAME; }
wadName           { return TOK_WADNAME; }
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
bright            { return TOK_BRIGHT; }
decal             { return TOK_DECAL; }
raypass           { return TOK_RAYPASS; }
mapped            { return TOK_MAPPED; }
comment           { return TOK_COMMENT; }
soundSequence     { return TOK_SOUNDSEQUENCE; }
textureOverhead   { return TOK_TEXTUREOVERHEAD; }
slideStyle        { return TOK_SLIDESTYLE; }
textureFlip       { return TOK_TEXTUREFLIP; }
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
playerUse         { return TOK_PLAYERUSE; }
monsterUse        { return TOK_MONSTERUSE; }
monsterUseFilter  { return TOK_MONSTERUSEFILTER; }
repeatable        { return TOK_REPEATABLE; }
secret            { return TOK_SECRET; }
trigger           { return TOK_TRIGGER; }
[,{};=xyz]        { return *yytext; }
.|\n|\r           { /* NO ECHO */ }

%%

int yyuwmfwrap(void)
{
    return 1;
}

void yyuwmfpushbuffer(FILE *fp)
{
    if (include_stack_ptr >= MAX_INCLUDE_DEPTH)
    {
        fprintf( stderr, "Includes nested too deeply" );
        exit( 1 );
    }

    include_stack[include_stack_ptr++] = YY_CURRENT_BUFFER;

    yyuwmfin = fp;
    yy_switch_to_buffer(yy_create_buffer(yyuwmfin, YY_BUF_SIZE));
}

void yyuwmfpopbuffer(void)
{
    if (--include_stack_ptr >= 0)
    {
        yy_delete_buffer(YY_CURRENT_BUFFER);
        yy_switch_to_buffer(include_stack[include_stack_ptr]);
    }
}

static char *extractlit(char *p)
{
    p++; // skip first double-quote
    char *start = p;
    while (*p != '"')
    {
        if (*p == '\\')
            p++;
        p++;
    }
    // add nul
    *p = '\0';
    return start;
}
