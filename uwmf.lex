%{
#include "uwmf.tab.h"
%}

DIGIT        [0-9]

%%

{DIGIT}+          { yylval.num = atoi(yytext); return TOK_NUM; }
\"(\\.|[^"\\])*\" { yylval.lit = yytext; return TOK_STRING; }
namespace         { return TOK_NAMESPACE; }
name              { return TOK_NAME; }
tileSize          { return TOK_TILESIZE; }
width             { return TOK_WIDTH; }
height            { return TOK_HEIGHT; }

%%
