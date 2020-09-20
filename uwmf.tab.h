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

#ifndef YY_YYUWMF_UWMF_TAB_H_INCLUDED
# define YY_YYUWMF_UWMF_TAB_H_INCLUDED
/* Debug traces.  */
#ifndef YYDEBUG
# define YYDEBUG 0
#endif
#if YYDEBUG
extern int yyuwmfdebug;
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
    TOK_NAMESPACE = 262,
    TOK_NAME = 263,
    TOK_TILESIZE = 264,
    TOK_WIDTH = 265,
    TOK_HEIGHT = 266,
    TOK_TILE = 267,
    TOK_TEXTUREEAST = 268,
    TOK_TEXTURENORTH = 269,
    TOK_TEXTURESOUTH = 270,
    TOK_TEXTUREWEST = 271,
    TOK_BLOCKINGEAST = 272,
    TOK_BLOCKINGNORTH = 273,
    TOK_BLOCKINGSOUTH = 274,
    TOK_BLOCKINGWEST = 275,
    TOK_OFFSETVERTICAL = 276,
    TOK_OFFSETHORIZONTAL = 277,
    TOK_DONTOVERLAY = 278,
    TOK_MAPPED = 279,
    TOK_COMMENT = 280,
    TOK_SOUNDSEQUENCE = 281,
    TOK_TEXTUREOVERHEAD = 282,
    TOK_SECTOR = 283,
    TOK_TEXTURECEILING = 284,
    TOK_TEXTUREFLOOR = 285,
    TOK_ZONE = 286,
    TOK_PLANE = 287,
    TOK_DEPTH = 288,
    TOK_PLANEMAP = 289,
    TOK_THING = 290,
    TOK_TYPE = 291,
    TOK_ANGLE = 292,
    TOK_AMBUSH = 293,
    TOK_PATROL = 294,
    TOK_SKILL1 = 295,
    TOK_SKILL2 = 296,
    TOK_SKILL3 = 297,
    TOK_SKILL4 = 298,
    TOK_ACTION = 299,
    TOK_ARG0 = 300,
    TOK_ARG1 = 301,
    TOK_ARG2 = 302,
    TOK_ARG3 = 303,
    TOK_ARG4 = 304,
    TOK_ACTIVATEEAST = 305,
    TOK_ACTIVATENORTH = 306,
    TOK_ACTIVATESOUTH = 307,
    TOK_ACTIVATEWEST = 308,
    TOK_PLAYERCROSS = 309,
    TOK_PLAYERUSE = 310,
    TOK_MONSTERUSE = 311,
    TOK_REPEATABLE = 312,
    TOK_SECRET = 313,
    TOK_TRIGGER = 314
  };
#endif

/* Value type.  */
#if ! defined YYSTYPE && ! defined YYSTYPE_IS_DECLARED

union YYSTYPE
{
#line 30 "uwmf.y" /* yacc.c:1909  */

    int num;
    char *lit;
    bool enabled;
    double dnum;

#line 121 "uwmf.tab.h" /* yacc.c:1909  */
};

typedef union YYSTYPE YYSTYPE;
# define YYSTYPE_IS_TRIVIAL 1
# define YYSTYPE_IS_DECLARED 1
#endif


extern YYSTYPE yyuwmflval;

int yyuwmfparse (void);

#endif /* !YY_YYUWMF_UWMF_TAB_H_INCLUDED  */
