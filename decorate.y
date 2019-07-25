%{
#include <iostream>
#include <stdio.h>
#if !defined(_WIN32)
#include <stdint.h>
#endif
#include "decoratedoc.h"
int yydecoratelex();
int yydecorateerror(char *s);
void yydecoratepushbuffer(FILE *fp);
void yydecoratepopbuffer();

extern int decorate_enter_ap;

namespace DecorateDoc
{
    extern Document *doc;
    extern Actor *actor;

    void preparenewactor(std::string name);
}
%}

%union {
    int num;
    char *lit;
    bool enabled;
    double dnum;
    char *ident;
    int32_t fpnum;
}
%token <num> TOK_NUM
%token <lit> TOK_STRING
%token <ident> TOK_IDENTIFIER
%token <enabled> TOK_BOOL
%token <dnum> TOK_DOUBLE
%token TOK_ACTOR
%token TOK_STATES
%token TOK_POINTS
%token TOK_HEALTH
%token TOK_SPEED
%token TOK_SIGHTTIME

%type <fpnum> fixednum

%%
document:             elemseq
                    ;

elemseq:             /* empty */
                    | elemseq elem
                    ;

elem:                 actor
                    ;

actor:                TOK_ACTOR TOK_IDENTIFIER '{'                            { DecorateDoc::preparenewactor($2); decorate_enter_ap = 1; }
                      actorelemseq '}'                                        { decorate_enter_ap = 0; }
                    ;

actorelemseq:         /* empty */
                    | actorelemseq actorelem
                    ;

actorelem:            actorprop
                    | TOK_STATES '{'                                          { decorate_enter_ap = 0; }
                      stateseq '}'                                            { decorate_enter_ap = 1; }
                    ;

actorprop:            TOK_POINTS TOK_NUM                                      { DecorateDoc::actor->points = $2; }
                    | TOK_HEALTH TOK_NUM                                      { DecorateDoc::actor->health = $2; }
                    | TOK_SPEED actorpropspeed
                    | TOK_SIGHTTIME actorpropsighttime
                    ;

actorpropspeed:       fixednum                                                { DecorateDoc::actor->speed = DecorateDoc::actor->runspeed = $1/128; }
                    | fixednum ',' fixednum                                   { DecorateDoc::actor->speed = $1/128; DecorateDoc::actor->runspeed = $3/128; }
                    ;

actorpropsighttime:   TOK_NUM                                                 { DecorateDoc::actor->sighttime = $1; DecorateDoc::actor->sightrandom = 0; }
                    | TOK_NUM ',' TOK_NUM                                     { DecorateDoc::actor->sighttime = $1; DecorateDoc::actor->sightrandom = ($3 <= 255 ? $3 : 0); }
                    ;

fixednum:             TOK_NUM                                                 { $$ = (int32_t)$1; }
                    ;

stateseq:             /* empty */
                    | stateseq state
                    ;

state:                TOK_IDENTIFIER
                    ;
%%

int yydecorateerror (char *s)
{
    fprintf(stderr, "%s\n", s);
}

namespace DecorateDoc
{
    Document *doc;
    Actor *actor;

    void preparenewactor(std::string name)
    {
        doc->actors.push_back(Actor());
        actor = &doc->actors.back();
        actor->name = name;
    }

    void parse(FILE *fp, Document &out)
    {
        doc = &out;

        yydecoratepushbuffer(fp);
        yydecorateparse();
        yydecoratepopbuffer();
    }
}

#ifdef STANDALONEPARSER
int main(int argc, char **argv)
{
    yydecoratedebug=1;

    FILE *fp = argc>=2 ? fopen(argv[1], "r") : stdin;

    DecorateDoc::Document doc;
    parse(fp, doc);

    if (fp != stdin)
        fclose(fp);
    return 0;
}
#endif
