%{
#include <map>
#include <list>
#include <string>
#include <string.h>
#include "decorate.tab.h"
#define MAX_INCLUDE_DEPTH 10
static YY_BUFFER_STATE include_stack[MAX_INCLUDE_DEPTH];
static int include_stack_ptr = 0;
static char *extractlit(char *p);
static char *extractstatelabel(char *p);
static char *extractident(char *p, int len);
%}

%option always-interactive
%s actorproperties frames
%x actionvarident

	int decorate_startcond;

DIGIT        [0-9]
IDENT        [a-zA-Z_][a-zA-Z_0-9]*

%%

	if (decorate_startcond == 3)
	{
		BEGIN(actionvarident);
	}
	if (decorate_startcond == 2)
	{
		BEGIN(frames);
	}
	else if (decorate_startcond == 1)
	{
		BEGIN(actorproperties);
	}
	else
	{
		BEGIN(INITIAL);
	}

[+-]?[0-9]*[.][0-9]+                                  { yydecoratelval.dnum = strtod(yytext, NULL); return TOK_DOUBLE; }
[+-]?[0-9]+                                           { yydecoratelval.num = atoi(yytext); return TOK_NUM; }
\"(\\.|[^"\\])*\"                                     { yydecoratelval.lit = extractlit(yytext); return TOK_STRING; }
true                                                  { yydecoratelval.enabled = true; return TOK_BOOL; }
false                                                 { yydecoratelval.enabled = false; return TOK_BOOL; }
<*>[/][/].*                                           { /* DO NOTHING */ }

actor                                                 { return TOK_ACTOR; }
native                                                { return TOK_NATIVE; }
action                                                { return TOK_ACTION; }
float                                                 { return TOK_FLOATDECL; }
int                                                   { return TOK_INTEGERDECL; }
string                                                { return TOK_STRINGDECL; }
state                                                 { return TOK_STATEDECL; }
bool                                                  { return TOK_BOOLDECL; }
<frames>goto                                          { return TOK_GOTO; }
<frames>stop                                          { return TOK_STOP; }
<frames>loop                                          { return TOK_LOOP; }
<frames>NOP                                           { return TOK_NOP; }
<frames>bright                                        { return TOK_BRIGHT; }
<actorproperties>states                               { return TOK_STATES; }
<actorproperties>points                               { return TOK_POINTS; }
<actorproperties,frames>health                        { return TOK_HEALTH; }
<actorproperties>height                               { return TOK_HEIGHT; }
<actorproperties>radius                               { return TOK_RADIUS; }
<actorproperties>painchance                           { return TOK_PAINCHANCE; }
<actorproperties>speed                                { return TOK_SPEED; }
<actorproperties>sighttime                            { return TOK_SIGHTTIME; }
<actorproperties>dropitem                             { return TOK_DROPITEM; }
<actorproperties>attacksound                          { return TOK_ATTACKSOUND; }
<actorproperties>deathsound                           { return TOK_DEATHSOUND; }
<actorproperties>secretdeathsound                     { return TOK_SECRETDEATHSOUND; }
<actorproperties>seesound                             { return TOK_SEESOUND; }
<actorproperties>missilefrequency                     { return TOK_MISSILEFREQUENCY; }
<actorproperties>minmissilechance                     { return TOK_MINMISSILECHANCE; }
<actorproperties>meleerange                           { return TOK_MELEERANGE; }
<actorproperties>scale                                { return TOK_SCALE; }
<actorproperties>xscale                               { return TOK_XSCALE; }
<actorproperties>yscale                               { return TOK_YSCALE; }
<actorproperties>damage                               { return TOK_DAMAGE; }
<actorproperties>projectilepassheight                 { return TOK_PROJECTILEPASSHEIGHT; }
<actorproperties,frames>random                        { return TOK_RANDOM; }
<actorproperties>amount                               { return TOK_AMOUNT; }
<actorproperties>maxamount                            { return TOK_MAXAMOUNT; }
<actorproperties>yadjust                              { return TOK_YADJUST; }
<actorproperties>inventory                            { return TOK_INVENTORY; }
<actorproperties>INVENTORY                            { return TOK_INVENTORYUPPER; }
<actorproperties>weapon                               { return TOK_WEAPON; }
<actorproperties>WEAPON                               { return TOK_WEAPONUPPER; }
<actorproperties>MONSTER                              { return TOK_MONSTER; }
<actorproperties>PROJECTILE                           { return TOK_PROJECTILE; }
<actorproperties>STATUSBAR                            { return TOK_STATUSBAR; }
<actorproperties>ALWAYSFAST                           { return TOK_ALWAYSFAST; }
<actorproperties>RANDOMIZE                            { return TOK_RANDOMIZE; }
<actorproperties>OLDRANDOMCHASE                       { return TOK_OLDRANDOMCHASE; }
<actorproperties>ISMONSTER                            { return TOK_ISMONSTER; }
<actorproperties>SHOOTABLE                            { return TOK_SHOOTABLE; }
<actorproperties>CANUSEWALLS                          { return TOK_CANUSEWALLS; }
<actorproperties>COUNTKILL                            { return TOK_COUNTKILL; }
<actorproperties>SOLID                                { return TOK_SOLID; }
<actorproperties>ALWAYSPICKUP                         { return TOK_ALWAYSPICKUP; }
<actorproperties>AUTOACTIVATE                         { return TOK_AUTOACTIVATE; }
<actorproperties>INVBAR                               { return TOK_INVBAR; }
<actorproperties>ALWAYSGRIN                           { return TOK_ALWAYSGRIN; }
<actorproperties>DONTBOB                              { return TOK_DONTBOB; }
<actorproperties>NOALERT                              { return TOK_NOALERT; }
<actorproperties>NOAUTOFIRE                           { return TOK_NOAUTOFIRE; }
<actorproperties>NOGRIN                               { return TOK_NOGRIN; }
<frames>A_Look                                        { return TOK_ACTIONFN_A_LOOK; }
<frames>A_Chase                                       { return TOK_ACTIONFN_A_CHASE; }
<frames>A_FaceTarget                                  { return TOK_ACTIONFN_A_FACETARGET; }
<frames>A_WolfAttack                                  { return TOK_ACTIONFN_A_WOLFATTACK; }
<frames>A_Scream                                      { return TOK_ACTIONFN_A_SCREAM; }
<frames>A_Fall                                        { return TOK_ACTIONFN_A_FALL; }
<frames>A_JumpIf                                      { return TOK_ACTIONFN_A_JUMPIF; }
<frames>{IDENT}[ \t]*:                                { yydecoratelval.ident = extractstatelabel(yytext); return TOK_STATELABEL; }
<*>{IDENT}                                            { yydecoratelval.ident = extractident(yytext, yyleng); return TOK_IDENTIFIER; }
<*>[,{};=()+\-*/&|:.]                                 { return *yytext; }
<*>.|\n|\r                                            { /* NO ECHO */ }

%%

int yydecoratewrap(void)
{
    return 1;
}

void yydecoratepushbuffer(FILE *fp)
{
    if (include_stack_ptr >= MAX_INCLUDE_DEPTH)
    {
        fprintf( stderr, "Includes nested too deeply" );
        exit( 1 );
    }

    include_stack[include_stack_ptr++] = YY_CURRENT_BUFFER;

    yydecoratein = fp;
    yy_switch_to_buffer(yy_create_buffer(yydecoratein, YY_BUF_SIZE));
}

void yydecoratepopbuffer(void)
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

static char *extractstatelabel(char *p)
{
    char *start = p;
    while (*p != ':')
        p++;
    // add nul
    *p = '\0';
    return start;
}

typedef std::list<char *> IdentList;
static IdentList idents;
static std::map<std::string, IdentList::iterator> identmap;

static char *extractident(char *p, int len)
{
    std::string ident(p, len);

    auto it = identmap.find(ident);
    if (it != identmap.end())
        return *(it->second);

    char *str = strdup(ident.c_str());
    identmap[ident] = idents.insert(idents.begin(), str);
    return str;
}
