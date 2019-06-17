%{
#include "uwmf.h"
extern Uwmf::Document *doc;
int yylex();
int yyerror(char *s);
%}

%union {
    int num;
    char *lit;
}
%token <num> NUM
%token <lit> STRING
%token NAMESPACE
%token NAME
%token TILESIZE
%token WIDTH
%token HEIGHT

%%
document:       globpropseq
              ;

globpropseq:   /* empty */
              | globprop
              ;

globprop:       NAMESPACE '=' STRING     { doc->globProp.ns = $3; }
              | NAME '=' STRING          { doc->globProp.name = $3; }
              | TILESIZE '=' NUM         { doc->globProp.tileSize = $3; }
              | WIDTH '=' NUM            { doc->globProp.width = $3; }
              | HEIGHT '=' NUM           { doc->globProp.height = $3; }
              ;
%%

#include <ctype.h>
int yylex ()
{
    int c;

    /* skip white space  */
    while ((c = getchar ()) == ' ' || c == '\t')
        ;
    /* process numbers   */
    if (isdigit (c))
    {
        ungetc (c, stdin);
        scanf ("%d", &yylval.num);
        return NUM;
    }
    /* process literal   */
    if (c == '"')
    {
        ungetc (c, stdin);
        // TODO:
    }
    /* return end-of-file  */
    if (c == EOF)
        return 0;
    /* return single chars */
    return c;
}

int yyerror (char *s)
{
    fprintf(stderr, "%s\n", s);
}

Uwmf::Document *doc = new Uwmf::Document();

int main(int argc, char **argv)
{
    yyparse();
    return 0;
}
