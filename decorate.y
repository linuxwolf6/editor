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
    extern DropItem *dropitem;

    static void preparenewactor(std::string name);
    static void preparenewdropitem();

    inline Expr makerandomexpr(int min, int max)
    {
        Expr res;
        res.random = std::make_shared<Random::Expression>();
        res.random.min = min;
        res.random.max = max;
        return res;
    }

    template <typename Op>
    Expr makebinaryopexpr(Op op, Expr left, Expr right)
    {
        Expr res;
        res.binaryop = std::make_shared<Expressions::BinaryOperator::Expression>();
        auto &binop = *(res.binaryop);
        binop.left = left;
        binop.right = right;
        SetBinaryOperator(binop, op);
    }
}

namespace DecorateDocBinOps = DecorateDoc::Expressions::BinaryOperator;
%}

%union {
    int num;
    char *lit;
    bool enabled;
    double dnum;
    char *ident;
    int32_t fpnum;
    DecorateDoc::Expr expr;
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
%token TOK_DROPITEM
%token TOK_ATTACKSOUND
%token TOK_DEATHSOUND
%token TOK_SECRETDEATHSOUND
%token TOK_SEESOUND
%token TOK_MISSILEFREQUENCY
%token TOK_MINMISSILECHANCE
%token TOK_MELEERANGE
%token TOK_SCALE
%token TOK_XSCALE
%token TOK_YSCALE
%token TOK_DAMAGE

%type <fpnum> fixednum
%type <expr> expr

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
                    | actorpropdropitem  
                    | TOK_ATTACKSOUND TOK_STRING                              { DecorateDoc::actor->attacksound = $2; }
                    | TOK_DEATHSOUND TOK_STRING                               { DecorateDoc::actor->deathsound = $2; }
                    | TOK_SECRETDEATHSOUND TOK_STRING                         { DecorateDoc::actor->secretdeathsound = $2; }
                    | TOK_SEESOUND TOK_STRING                                 { DecorateDoc::actor->seesound = $2; }
                    | TOK_MISSILEFREQUENCY fixednum                           { DecorateDoc::actor->missilefrequency = $2; }
                    | TOK_MINMISSILECHANCE TOK_NUM                            { DecorateDoc::actor->minmissilechance = 256 - ($2 > 256 ? 256 : ($2 < 0 ? 0 : $2)); }
                    | TOK_MELEERANGE fixednum                                 { DecorateDoc::actor->meleerange = $2/64; }
                    | TOK_SCALE fixednum                                      { DecorateDoc::actor->scaleX = DecorateDoc::actor->scaleY = $2; }
                    | TOK_XSCALE fixednum                                     { DecorateDoc::actor->scaleX = $2; }
                    | TOK_YSCALE fixednum                                     { DecorateDoc::actor->scaleY = $2; }
                    | TOK_DAMAGE '(' expr ')'                                 { DecorateDoc::actor->damage = $3; }
                    ;

actorpropspeed:       fixednum                                                { DecorateDoc::actor->speed = DecorateDoc::actor->runspeed = $1/128; }
                    | fixednum ',' fixednum                                   { DecorateDoc::actor->speed = $1/128; DecorateDoc::actor->runspeed = $3/128; }
                    ;

actorpropsighttime:   TOK_NUM                                                 { DecorateDoc::actor->sighttime = $1; DecorateDoc::actor->sightrandom = 0; }
                    | TOK_NUM ',' TOK_NUM                                     { DecorateDoc::actor->sighttime = $1; DecorateDoc::actor->sightrandom = ($3 <= 255 ? $3 : 0); }
                    ;

actorpropdropitem:    TOK_DROPITEM TOK_STRING                                 { DecorateDoc::preparenewdropitem(); DecorateDoc::dropitem->className = $1; }
                      actorpropdropitem2
                    ;

actorpropdropitem2:   /* empty */
                    | ',' TOK_NUM                                             { DecorateDoc::dropitem->probability = ($2 > 255 ? 255 : ($2 < 0 ? 0 : $2)); }
                      actorpropdropitem3
                    ;

actorpropdropitem3:   /* empty */
                    | ',' TOK_NUM                                             { DecorateDoc::dropitem->amount = $2; }
                    ;

fixednum:             TOK_DOUBLE                                              { $$ = (int32_t)($1*DecorateDoc::FRACUNIT); }
                    | TOK_NUM                                                 { $$ = ((int32_t)$1)*DecorateDoc::FRACUNIT; }
                    ;

stateseq:             /* empty */
                    | stateseq state
                    ;

state:                TOK_IDENTIFIER
                    ;

expr:                 TOK_RANDOM '(' TOK_NUM ',' TOK_NUM ')'                  { $$ = DecorateDoc::makerandomexpr($3, $4); }
                    | expr '+' expr                                           { $$ = DecorateDoc::makebinaryopexpr(DecorateDocBinOps::Add(), $1, $3); }
                    | expr '-' expr                                           { $$ = DecorateDoc::makebinaryopexpr(DecorateDocBinOps::Subtract(), $1, $3); }
                    | expr '*' expr                                           { $$ = DecorateDoc::makebinaryopexpr(DecorateDocBinOps::Multiply(), $1, $3); }
                    | expr '/' expr                                           { $$ = DecorateDoc::makebinaryopexpr(DecorateDocBinOps::Divide(), $1, $3); }
                    | expr '|' expr                                           { $$ = DecorateDoc::makebinaryopexpr(DecorateDocBinOps::BitwiseOR(), $1, $3); }
                    | expr '&' expr                                           { $$ = DecorateDoc::makebinaryopexpr(DecorateDocBinOps::BitwiseAND(), $1, $3); }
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
    DropItem *dropitem;

    static void preparenewactor(std::string name)
    {
        doc->actors.push_back(Actor());
        actor = &doc->actors.back();
        actor->name = name;
    }

    static void preparenewdropitem()
    {
        actor->dropitems.push_back(DropItem());
        dropitem = &actor->dropitems.back();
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
