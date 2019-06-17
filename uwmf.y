%{
    #include "uwmf.h"
    extern Uwmf::Document *doc;
%}

%union {
    int num;
    char *lit;
}

%token <num> NUM
%token <lit> STRING
%token NAMESPACE "namespace"
%token NAME      "name"
%token TILESIZE  "tileSize"
%token WIDTH     "width"
%token HEIGHT    "height"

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
