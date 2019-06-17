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
%token <num> TOK_NUM
%token <lit> TOK_STRING
%token TOK_NAMESPACE
%token TOK_NAME
%token TOK_TILESIZE
%token TOK_WIDTH
%token TOK_HEIGHT

%%
document:       globpropseq
              ;

globpropseq:   /* empty */
              | globprop
              ;

globprop:       TOK_NAMESPACE '=' TOK_STRING     { doc->globProp.ns = $3; }
              | TOK_NAME '=' TOK_STRING          { doc->globProp.name = $3; }
              | TOK_TILESIZE '=' TOK_NUM         { doc->globProp.tileSize = $3; }
              | TOK_WIDTH '=' TOK_NUM            { doc->globProp.width = $3; }
              | TOK_HEIGHT '=' TOK_NUM           { doc->globProp.height = $3; }
              ;
%%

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
