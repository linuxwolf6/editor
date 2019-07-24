%{
#include <iostream>
#include <stdio.h>
#include "decoratedoc.h"
int yydecoratelex();
int yydecorateerror(char *s);
void yydecoratepushbuffer(FILE *fp);
void yydecoratepopbuffer();

namespace DecorateDoc
{
    extern Document *doc;
}
%}

%union {
    int num;
    char *lit;
    bool enabled;
    double dnum;
    char *ident;
}
%token <num> TOK_NUM
%token <lit> TOK_STRING
%token <ident> TOK_IDENTIFIER
%token <enabled> TOK_BOOL
%token <dnum> TOK_DOUBLE
%token TOK_ACTOR

%type <dnum> getnumber
%type <dnum> tagnum

%%
document:       elemseq
              ;

elemseq:       /* empty */
              | elemseq elem
              ;

elem:           actor
              ;

actor:          TOK_ACTOR TOK_IDENTIFIER '{'                { preparenewactor($2); }
                actorelemseq '}'
              ;

actorelemseq:   /* empty */
              | actorelemseq actorelem
              ;

actorelem:      prop
              | TOK_STATES '{' stateseq '}'
              ;
%%

int yydecorateerror (char *s)
{
    fprintf(stderr, "%s\n", s);
}

namespace DecorateDoc
{
    Document *doc;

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
