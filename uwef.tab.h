/* A Bison parser, made by GNU Bison 3.0.4.  */

/* Bison interface for Yacc-like parsers in C

   Copyright (C) 1984, 1989-1990, 2000-2015 Free Software Foundation, Inc.

   This program is free software: you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation, either version 3 of the License, or
   (at your option) any later version.

   This program is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
   GNU General Public License for more details.

   You should have received a copy of the GNU General Public License
   along with this program.  If not, see <http://www.gnu.org/licenses/>.  */

/* As a special exception, you may create a larger work that contains
   part or all of the Bison parser skeleton and distribute that work
   under terms of your choice, so long as that work isn't itself a
   parser generator using the skeleton or a modified version thereof
   as a parser skeleton.  Alternatively, if you modify or redistribute
   the parser skeleton itself, you may (at your option) remove this
   special exception, which will cause the skeleton and the resulting
   Bison output files to be licensed under the GNU General Public
   License without this special exception.

   This special exception was added by the Free Software Foundation in
   version 2.2 of Bison.  */

#ifndef YY_YYUWEF_UWEF_TAB_H_INCLUDED
# define YY_YYUWEF_UWEF_TAB_H_INCLUDED
/* Debug traces.  */
#ifndef YYDEBUG
# define YYDEBUG 0
#endif
#if YYDEBUG
extern int yyuwefdebug;
#endif

/* Token type.  */
#ifndef YYTOKENTYPE
# define YYTOKENTYPE
  enum yytokentype
  {
    TOK_NUM = 258,
    TOK_STRING = 259,
    TOK_BOOL = 260,
    TOK_DOUBLE = 261,
    TOK_NATIVEGAMEEXT = 262,
    TOK_EXTSPRITEPATH = 263,
    TOK_EXTTEXTUREPATH = 264,
    TOK_MAPPATH = 265,
    TOK_NUMMAPS = 266,
    TOK_NATIVESPRITES = 267,
    TOK_NATIVETEXTURES = 268,
    TOK_EXTSPRITES = 269,
    TOK_EXTTEXTURES = 270,
    TOK_ACTOR = 271,
    TOK_NAME = 272,
    TOK_ROTATIONS = 273,
    TOK_STANDSPRITE = 274,
    TOK_PATROLSPRITE = 275,
    TOK_TEXTUREEAST = 276,
    TOK_TEXTURENORTH = 277,
    TOK_TEXTURESOUTH = 278,
    TOK_TEXTUREWEST = 279
  };
#endif

/* Value type.  */
#if ! defined YYSTYPE && ! defined YYSTYPE_IS_DECLARED

union YYSTYPE
{
#line 19 "uwef.y" /* yacc.c:1909  */

    int num;
    char *lit;
    bool enabled;
    double dnum;

#line 86 "uwef.tab.h" /* yacc.c:1909  */
};

typedef union YYSTYPE YYSTYPE;
# define YYSTYPE_IS_TRIVIAL 1
# define YYSTYPE_IS_DECLARED 1
#endif


extern YYSTYPE yyuweflval;

int yyuwefparse (void);

#endif /* !YY_YYUWEF_UWEF_TAB_H_INCLUDED  */
