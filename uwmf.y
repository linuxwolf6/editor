%{
%}

%token NUM
%token STRING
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

globprop:       NAMESPACE '=' STRING
              | NAME '=' STRING
              | TILESIZE '=' NUM
              | WIDTH '=' NUM
              | HEIGHT '=' NUM
              ;
