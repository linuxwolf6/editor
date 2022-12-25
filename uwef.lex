%{
#include "uwef.tab.h"
#define MAX_INCLUDE_DEPTH 10
static YY_BUFFER_STATE include_stack[MAX_INCLUDE_DEPTH];
static int include_stack_ptr = 0;
static char *extractlit(char *p);
%}

%option always-interactive

DIGIT        [0-9]

%%

[+-]?[0-9]*[.][0-9]+      { yyuweflval.dnum = strtod(yytext, NULL); return TOK_DOUBLE; }
[+-]?[0-9]+               { yyuweflval.num = atoi(yytext); return TOK_NUM; }
\"(\\.|[^"\\])*\"         { yyuweflval.lit = extractlit(yytext); return TOK_STRING; }
true                      { yyuweflval.enabled = true; return TOK_BOOL; }
false                     { yyuweflval.enabled = false; return TOK_BOOL; }
[/][/].*                  { /* DO NOTHING */ }

nativeGameExt             { return TOK_NATIVEGAMEEXT; }
extSpritePath             { return TOK_EXTSPRITEPATH; }
extTexturePath            { return TOK_EXTTEXTUREPATH; }
mapPath                   { return TOK_MAPPATH; }
wadPath                   { return TOK_WADPATH; }
numMaps                   { return TOK_NUMMAPS; }
nativeSprites             { return TOK_NATIVESPRITES; }
nativeTextures            { return TOK_NATIVETEXTURES; }
extSprites                { return TOK_EXTSPRITES; }
extTextures               { return TOK_EXTTEXTURES; }
actor                     { return TOK_ACTOR; }
name                      { return TOK_NAME; }
rotations                 { return TOK_ROTATIONS; }
standSprite               { return TOK_STANDSPRITE; }
patrolSprite              { return TOK_PATROLSPRITE; }
oldnum                    { return TOK_OLDNUM; }
textureEast               { return TOK_TEXTUREEAST; }
textureNorth              { return TOK_TEXTURENORTH; }
textureSouth              { return TOK_TEXTURESOUTH; }
textureWest               { return TOK_TEXTUREWEST; }
tileMode                  { return TOK_TILEMODE; }
textureTile               { return TOK_TEXTURETILE; }
textureSector             { return TOK_TEXTURESECTOR; }
textureZone               { return TOK_TEXTUREZONE; }
texturePreview            { return TOK_TEXTUREPREVIEW; }
texturePicker             { return TOK_TEXTUREPICKER; }
textureTileBox            { return TOK_TEXTURETILEBOX; }
textureThing              { return TOK_TEXTURETHING; }
textureTrigger            { return TOK_TEXTURETRIGGER; }
yankMode                  { return TOK_YANKMODE; }
textureFloor              { return TOK_TEXTUREFLOOR; }
textureCeiling            { return TOK_TEXTURECEILING; }
floorCeilingToggle        { return TOK_FLOORCEILINGTOGGLE; }
sidePane                  { return TOK_SIDEPANE; }
[,{};=]                   { return *yytext; }
.|\n|\r                   { /* NO ECHO */ }

%%

int yyuwefwrap(void)
{
    return 1;
}

void yyuwefpushbuffer(FILE *fp)
{
    if (include_stack_ptr >= MAX_INCLUDE_DEPTH)
    {
        fprintf( stderr, "Includes nested too deeply" );
        exit( 1 );
    }

    include_stack[include_stack_ptr++] = YY_CURRENT_BUFFER;

    yyuwefin = fp;
    yy_switch_to_buffer(yy_create_buffer(yyuwefin, YY_BUF_SIZE));
}

void yyuwefpopbuffer(void)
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
