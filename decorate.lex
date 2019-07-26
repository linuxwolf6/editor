%{
#include "decorate.tab.h"
#define MAX_INCLUDE_DEPTH 10
static YY_BUFFER_STATE include_stack[MAX_INCLUDE_DEPTH];
static int include_stack_ptr = 0;
static char *extractlit(char *p);
%}

%option always-interactive
%s actorproperties

	int decorate_startcond;

DIGIT        [0-9]

%%

	if (decorate_startcond)
	{
		BEGIN(actorproperties);
	}
	else
	{
		BEGIN(INITIAL);
	}

[+-]?[0-9]*[.][0-9]+                { yydecoratelval.dnum = strtod(yytext, NULL); return TOK_DOUBLE; }
[+-]?[0-9]+                         { yydecoratelval.num = atoi(yytext); return TOK_NUM; }
\"(\\.|[^"\\])*\"                   { yydecoratelval.lit = extractlit(yytext); return TOK_STRING; }
true                                { yydecoratelval.enabled = true; return TOK_BOOL; }
false                               { yydecoratelval.enabled = false; return TOK_BOOL; }
[/][/].*                            { /* DO NOTHING */ }

actor                               { return TOK_ACTOR; }
native                              { return TOK_NATIVE; }
<actorproperties>states             { return TOK_STATES; }
<actorproperties>points             { return TOK_POINTS; }
<actorproperties>health             { return TOK_HEALTH; }
<actorproperties>speed              { return TOK_SPEED; }
<actorproperties>sighttime          { return TOK_SIGHTTIME; }
<actorproperties>dropitem           { return TOK_DROPITEM; }
<actorproperties>attacksound        { return TOK_ATTACKSOUND; }
<actorproperties>deathsound         { return TOK_DEATHSOUND; }
<actorproperties>secretdeathsound   { return TOK_SECRETDEATHSOUND; }
<actorproperties>seesound           { return TOK_SEESOUND; }
<actorproperties>missilefrequency   { return TOK_MISSILEFREQUENCY; }
<actorproperties>minmissilechance   { return TOK_MINMISSILECHANCE; }
<actorproperties>meleerange         { return TOK_MELEERANGE; }
<actorproperties>scale              { return TOK_SCALE; }
<actorproperties>xscale             { return TOK_XSCALE; }
<actorproperties>yscale             { return TOK_YSCALE; }
<actorproperties>damage             { return TOK_DAMAGE; }
<actorproperties>random             { return TOK_RANDOM; }
<actorproperties>amount             { return TOK_AMOUNT; }
<actorproperties>maxamount          { return TOK_MAXAMOUNT; }
<actorproperties>inventory          { return TOK_INVENTORY; }
[a-zA-Z_][a-zA-Z_0-9]*              { yydecoratelval.ident = yytext; return TOK_IDENTIFIER; }
[,{};=()+\-*/&|:.]                  { return *yytext; }
.|\n|\r                             { /* NO ECHO */ }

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
