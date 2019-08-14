%{
#include <iostream>
#include <stdio.h>
#if !defined(_WIN32)
#include <stdint.h>
#endif
#include <string.h>
#include <set>
#include "decoratedoc.h"
#include "decorateutil.h"
int yydecoratelex();
int yydecorateerror(const char *s);
void yydecoratepushbuffer(FILE *fp);
void yydecoratepopbuffer();

extern int decorate_startcond;

typedef std::vector<DecorateDoc::Expr> exprvec_t;
typedef size_t exprind_t;

typedef std::vector<DecorateDoc::ActionCalls::FuncCall> actioncallvec_t;
typedef size_t actioncallind_t;

namespace DecorateDoc
{
    extern Actor *      actor;
    extern Inventory *  inventory;
    extern Weapon *     weapon;

    extern Document *doc;
    extern DropItem *dropitem;
    extern exprvec_t exprs;
    extern actioncallvec_t actioncalls;
    extern ActionCalls::FuncCall *actioncall;
    extern ActionCalls::FuncDecl *actiondecl;
    extern std::vector<std::shared_ptr<ConcreteFrames::Normal>> normalframes;
    extern ConcreteFrames::Goto *gotoframe;

    extern char *actorclsname;

    static void preparenewactor(std::string name, std::string basecls, bool native);
    static void preparenewdropitem();
    static void addframe(Frames::Stop frame);
    static void addframe(Frames::Goto frame);
    static void addframe(Frames::Loop frame);
    static void addframes(Frames::Normal frame, std::string statelabel, std::string sprite, std::string letters);
    static void setmonsterflags();

    template <typename ClassType>
    typename ClassType::value_type *validateactor(ClassType classtype)
    {
        auto varactor = DecorateUtil::MakeClassVariant(actor, inventory, weapon);
        auto actor = varactor.resolve(classtype);
        if (!actor)
        {
            std::stringstream ss;
            ss << "cannot validate " << classtype.name;
            const std::string err = ss.str();
            yydecorateerror(err.c_str());
            return NULL;
        }
        return actor;
    }

    inline exprind_t allocexpr()
    {
        exprs.push_back(Expr());
        return exprs.size()-1;
    }

    inline exprind_t makerandomexpr(int min, int max)
    {
        auto exprind = allocexpr();
        Expr &res = exprs[exprind];
        res.id = Expressions::Random().id;
        res.pimpl = std::make_shared<Expressions::Concrete::Random>(min, max);
        return exprind;
    }

    template <typename Op>
    exprind_t makebinaryopexpr(Op op, exprind_t left, exprind_t right)
    {
        auto exprind = allocexpr();
        Expr &res = exprs[exprind];
        res.id = Expressions::BinaryOp().id;
        res.pimpl = std::make_shared<Expressions::Concrete::BinaryOp>(exprs[left], exprs[right], op.id);
        return exprind;
    }

    template <typename Op>
    exprind_t makeunaryopexpr(Op op, exprind_t operand)
    {
        auto exprind = allocexpr();
        Expr &res = exprs[exprind];
        res.id = Expressions::UnaryOp().id;
        res.pimpl = std::make_shared<Expressions::Concrete::UnaryOp>(exprs[operand], op.id);
        return exprind;
    }

    template <typename Prop>
    exprind_t makegetpropertyexpr(Prop prop)
    {
        auto exprind = allocexpr();
        Expr &res = exprs[exprind];
        res.id = Expressions::GetProperty().id;
        res.pimpl = std::make_shared<Expressions::Concrete::GetProperty>(prop.id);
        return exprind;
    }

    template <typename T>
    exprind_t makevalueexpr(T val)
    {
        auto exprind = allocexpr();
        Expr &res = exprs[exprind];
        res = Expressions::MakeFromNativeVal(val);
        return exprind;
    }

    template <typename ClassType>
    void checkinheritsactor(ClassType classtype, std::string name);

    template <typename ActionCall>
    actioncallind_t allocactioncall(ActionCall actionCall)
    {
        checkinheritsactor(typename ActionCall::class_type(), actor->name);
        actioncalls.push_back(ActionCalls::FuncCall(actionCall.id));
        actioncall = &actioncalls.back();
        return actioncalls.size()-1;
    }

    template <typename ActionCall>
    void allocactiondecl(ActionCall actionCall)
    {
        // TODO: check decl belongs to correct class!
        auto &funcDecl = ActionCalls::funcDecls[actionCall.id];
        funcDecl = ActionCalls::FuncDecl(actionCall.id);
        actiondecl = &funcDecl;
    }

    template <typename ArgType>
    void validateargdecl()
    {
        DecorateUtil::ActionCalls::ValidateArgDecl<ArgType>(*actiondecl);
    }
}

namespace docbinaryops    = DecorateDoc::Expressions::BinaryOperators;
namespace docunaryops     = DecorateDoc::Expressions::UnaryOperators;
namespace docproperties   = DecorateDoc::Expressions::Properties;
namespace docactioncalls  = DecorateDoc::ActionCalls;
namespace docflags        = DecorateDoc::ActorFlags;
namespace docinvflags     = DecorateDoc::InventoryFlags;
namespace docweapflags    = DecorateDoc::WeaponFlags;
namespace utilclasses     = DecorateUtil::Classes;
%}

%union {
    int num;
    char *lit;
    bool enabled;
    double dnum;
    char *ident;
    int32_t fpnum;
    size_t exprind;
    size_t actioncallind;
    int64_t actorflag;
}
%token <num> TOK_NUM
%token <lit> TOK_STRING
%token <ident> TOK_IDENTIFIER
%token <enabled> TOK_BOOL
%token <dnum> TOK_DOUBLE
%token <ident> TOK_STATELABEL
%token UMINUS
%token TOK_ACTOR
%token TOK_NATIVE
%token TOK_ACTION
%token TOK_FLOATDECL
%token TOK_INTEGERDECL
%token TOK_STRINGDECL
%token TOK_STATEDECL
%token TOK_BOOLDECL
%token TOK_STATES
%token TOK_POINTS
%token TOK_HEALTH
%token TOK_HEIGHT
%token TOK_RADIUS
%token TOK_PAINCHANCE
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
%token TOK_PROJECTILEPASSHEIGHT
%token TOK_RANDOM
%token TOK_AMOUNT
%token TOK_MAXAMOUNT
%token TOK_YADJUST
%token TOK_INVENTORY
%token TOK_INVENTORYUPPER
%token TOK_WEAPON
%token TOK_WEAPONUPPER
%token TOK_STATELABEL
%token TOK_BRIGHT
%token TOK_GOTO
%token TOK_STOP
%token TOK_LOOP
%token TOK_MONSTER
%token TOK_PROJECTILE
%token TOK_STATUSBAR
%token TOK_ALWAYSFAST
%token TOK_RANDOMIZE
%token TOK_OLDRANDOMCHASE
%token TOK_ISMONSTER
%token TOK_SHOOTABLE
%token TOK_CANUSEWALLS
%token TOK_COUNTKILL
%token TOK_SOLID
%token TOK_ALWAYSPICKUP
%token TOK_AUTOACTIVATE
%token TOK_INVBAR
%token TOK_ALWAYSGRIN
%token TOK_DONTBOB
%token TOK_NOALERT
%token TOK_NOAUTOFIRE
%token TOK_NOGRIN
%token TOK_NOP
%token TOK_ACTIONFN_A_LOOK
%token TOK_ACTIONFN_A_CHASE
%token TOK_ACTIONFN_A_FACETARGET
%token TOK_ACTIONFN_A_WOLFATTACK
%token TOK_ACTIONFN_A_SCREAM
%token TOK_ACTIONFN_A_FALL
%token TOK_ACTIONFN_A_JUMPIF

%type <fpnum>          fixednum
%type <exprind>        expr
%type <actioncallind>  actioncall
%type <actioncallind>  actioncallfn
%type <ident>          statelabel
%type <ident>          actorbase
%type <ident>          framesprite
%type <ident>          frameletters
%type <exprind>        frameduration
%type <exprind>        actorpropexpr
%type <num>            frameflags
%type <actorflag>      actorflag
%type <enabled>        optnative

%left '+' '-'
%left '*' '/'
%left '&' '|'
%right UMINUS

%%
document:             elemseq
                    ;

elemseq:             /* empty */
                    | elemseq elem
                    ;

elem:                 actor
                    ;

actor:                TOK_ACTOR TOK_IDENTIFIER actorbase optnative '{'        { DecorateDoc::preparenewactor($2, $3, $4); decorate_startcond = 1; }
                      actorelemseq '}'                                        { decorate_startcond = 0; }
                    ;

actorbase:            /* empty */                                             { $$ = DecorateDoc::actorclsname; }
                    | ':' TOK_IDENTIFIER                                      { $$ = $2; }
                    ;

optnative:            /* empty */                                             { $$ = false; }
                    | TOK_NATIVE                                              { $$ = true; }
                    ;

actorelemseq:         /* empty */
                    | actorelemseq actorelem
                    ;

actorelem:            actorprop                                                                         /* TODO: do not clear but add to and replace */
                    | TOK_STATES '{'                                          { decorate_startcond = 2; DecorateDoc::actor->frames.clear(); }
                      frameseq '}'                                            { decorate_startcond = 1; }
                    | actiondecl
                    ;

actorprop:            TOK_POINTS TOK_NUM                                      { DecorateDoc::actor->points = $2; }
                    | TOK_HEALTH TOK_NUM                                      { DecorateDoc::actor->health = $2; }
                    | TOK_HEIGHT TOK_NUM                                      { DecorateDoc::actor->height = $2; }
                    | TOK_RADIUS fixednum                                     { DecorateDoc::actor->radius = $2/64; }
                    | TOK_PAINCHANCE TOK_NUM                                  { DecorateDoc::actor->painchance = ($2 > 256 ? 256 : ($2 < 0 ? 0 : $2)); }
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
                    | TOK_DAMAGE actorpropexpr                                { DecorateDoc::actor->damage = DecorateDoc::exprs[$2]; DecorateDoc::exprs.clear(); }
                    | TOK_PROJECTILEPASSHEIGHT fixednum                       { DecorateDoc::actor->projectilepassheight = $2; }
                    | inventoryprop TOK_AMOUNT TOK_NUM                        { DecorateDoc::inventory->amount = (unsigned)$3; }
                    | inventoryprop TOK_MAXAMOUNT TOK_NUM                     { DecorateDoc::inventory->maxamount = (unsigned)$3; }
                    | weaponprop TOK_YADJUST fixednum                         { DecorateDoc::weapon->yadjust = $3; }
                    | TOK_MONSTER                                             { DecorateDoc::setmonsterflags(); }
                    | TOK_PROJECTILE                                          { DecorateDoc::actor->flags.ref().mask |= docflags::missile; }
                    | '+' actorflag                                           { DecorateDoc::actor->flags.ref().mask |= $2; }
                    | '-' actorflag                                           { DecorateDoc::actor->flags.ref().mask &= ~($2); }
                    ;

actorflag:            TOK_ALWAYSFAST                                          { $$ = docflags::alwaysfast; }
                    | TOK_RANDOMIZE                                           { $$ = docflags::randomize; }
                    | TOK_OLDRANDOMCHASE                                      { $$ = docflags::oldrandomchase; }
                    | TOK_ISMONSTER                                           { $$ = docflags::ismonster; }
                    | TOK_SHOOTABLE                                           { $$ = docflags::shootable; }
                    | TOK_CANUSEWALLS                                         { $$ = docflags::canusewalls; }
                    | TOK_COUNTKILL                                           { $$ = docflags::countkill; }
                    | TOK_SOLID                                               { $$ = docflags::solid; }
                    | TOK_STATUSBAR                                           { $$ = docflags::statusbar; }
                    | inventorypropupper TOK_ALWAYSPICKUP                     { $$ = docinvflags::alwayspickup; }
                    | inventorypropupper TOK_AUTOACTIVATE                     { $$ = docinvflags::autoactivate; }
                    | inventorypropupper TOK_INVBAR                           { $$ = docinvflags::invbar; }
                    | weaponpropupper TOK_ALWAYSGRIN                          { $$ = docweapflags::alwaysgrin; }
                    | weaponpropupper TOK_DONTBOB                             { $$ = docweapflags::dontbob; }
                    | weaponpropupper TOK_NOALERT                             { $$ = docweapflags::noalert; }
                    | weaponpropupper TOK_NOAUTOFIRE                          { $$ = docweapflags::noautofire; }
                    | weaponpropupper TOK_NOGRIN                              { $$ = docweapflags::nogrin; }
                    ;

inventoryprop:        TOK_INVENTORY '.'                                       { if (!DecorateDoc::validateactor(Classes::Inventory())) YYABORT; }
                    ;

inventorypropupper:   TOK_INVENTORYUPPER '.'                                  { if (!DecorateDoc::validateactor(Classes::Inventory())) YYABORT; }
                    ;

weaponprop:           TOK_WEAPON '.'                                          { if (!DecorateDoc::validateactor(Classes::Weapon())) YYABORT; }
                    ;

weaponpropupper:      TOK_WEAPONUPPER '.'                                     { if (!DecorateDoc::validateactor(Classes::Weapon())) YYABORT; }
                    ;

actorpropspeed:       fixednum                                                { DecorateDoc::actor->speed = DecorateDoc::actor->runspeed = $1/128; }
                    | fixednum ',' fixednum                                   { DecorateDoc::actor->speed = $1/128; DecorateDoc::actor->runspeed = $3/128; }
                    ;

actorpropsighttime:   TOK_NUM                                                 { DecorateDoc::actor->sighttime = $1; DecorateDoc::actor->sightrandom = 0; }
                    | TOK_NUM ',' TOK_NUM                                     { DecorateDoc::actor->sighttime = $1; DecorateDoc::actor->sightrandom = ($3 <= 255 ? $3 : 0); }
                    ;

actorpropdropitem:    TOK_DROPITEM TOK_STRING                                 { DecorateDoc::preparenewdropitem(); DecorateDoc::dropitem->className = $2; }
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

frameseq:             /* empty */
                    | frameseq frame
                    ;

frame:                statelabel framesprite frameletters frameduration frameflags
                                                                              { 
                                                                                using namespace DecorateDoc;
                                                                                addframes(Frames::Normal(), $1, $2, $3);
                                                                                for (auto f : normalframes)
                                                                                {
                                                                                    f->duration = exprs[$4];
                                                                                    f->flags.mask = $5;
                                                                                }
                                                                                exprs.clear();
                                                                              }
                      actioncalls
                    | TOK_STOP                                                { DecorateDoc::addframe(DecorateDoc::Frames::Stop()); }
                    | TOK_LOOP                                                { DecorateDoc::addframe(DecorateDoc::Frames::Loop()); }
                    | TOK_GOTO TOK_IDENTIFIER                                 {
                                                                                using namespace DecorateDoc;
                                                                                addframe(DecorateDoc::Frames::Goto());
                                                                                gotoframe->statelabel = $2;
                                                                              }
                    ;

statelabel:           /* empty */                                             { static char nulstr[2] = "\0"; $$ = nulstr; }
                    | TOK_STATELABEL                                          { $$ = $1; }
                    ;


framesprite:          TOK_IDENTIFIER                                          { $$ = $1; }
                    ;

frameletters:         TOK_IDENTIFIER                                          { $$ = $1; }
                    ;

frameduration:        expr                                                    { $$ = $1; }
                    ;

frameflags:           /* empty */                                             { $$ = 0; }
                    | TOK_BRIGHT                                              { $$ = DecorateDoc::FrameFlags::fullbright; }
                    ;

actioncall:           TOK_NOP                                                 { $$ = DecorateDoc::allocactioncall(docactioncalls::NOP()); }
                    | actioncallfn actionargs                                 { $$ = $1; }
                    ;

actioncalls:          /* empty */
                    | actioncall                                              {
                                                                                using namespace DecorateDoc;
                                                                                for (auto f : normalframes)
                                                                                {
                                                                                    f->actionfn = actioncalls[$1];
                                                                                }
                                                                                actioncalls.clear();
                                                                                exprs.clear();
                                                                              }
                    | actioncall actioncall                                   {
                                                                                using namespace DecorateDoc;
                                                                                for (auto f : normalframes)
                                                                                {
                                                                                    f->actionfn = actioncalls[$1];
                                                                                    f->thinkfn = actioncalls[$2];
                                                                                }
                                                                                actioncalls.clear();
                                                                                exprs.clear();
                                                                              }
                    ;

actioncallfn:         TOK_ACTIONFN_A_LOOK                                     { $$ = DecorateDoc::allocactioncall(docactioncalls::A_Look()); }
                    | TOK_ACTIONFN_A_CHASE                                    { $$ = DecorateDoc::allocactioncall(docactioncalls::A_Chase()); }
                    | TOK_ACTIONFN_A_FACETARGET                               { $$ = DecorateDoc::allocactioncall(docactioncalls::A_FaceTarget()); }
                    | TOK_ACTIONFN_A_WOLFATTACK                               { $$ = DecorateDoc::allocactioncall(docactioncalls::A_WolfAttack()); }
                    | TOK_ACTIONFN_A_SCREAM                                   { $$ = DecorateDoc::allocactioncall(docactioncalls::A_Scream()); }
                    | TOK_ACTIONFN_A_FALL                                     { $$ = DecorateDoc::allocactioncall(docactioncalls::A_Fall()); }
                    | TOK_ACTIONFN_A_JUMPIF                                   { $$ = DecorateDoc::allocactioncall(docactioncalls::A_JumpIf()); }
                    ;

actionargs:           /* empty */
                    | '(' actionargseq ')'
                    ;

actionargseq:         /* empty */
                    | actionarg
                    | actionargseqne ',' actionarg
                    ;

actionargseqne:       actionarg
                    | actionargseqne ',' actionarg
                    ;

actionarg:            expr                                                    {
                                                                                DecorateDoc::actioncall->exprs.push_back(DecorateDoc::exprs[$1]);
                                                                                DecorateDoc::exprs.clear();
                                                                              }
                    ;

actiondecl:           TOK_ACTION TOK_NATIVE                                   { decorate_startcond = 2; }
                      actiondeclfn '(' actiondeclargseq ')' ';'               { decorate_startcond = 1; }
                    ;

actiondeclfn:         TOK_ACTIONFN_A_LOOK                                     { DecorateDoc::allocactiondecl(docactioncalls::A_Look()); }
                    | TOK_ACTIONFN_A_CHASE                                    { DecorateDoc::allocactiondecl(docactioncalls::A_Chase()); }
                    | TOK_ACTIONFN_A_FACETARGET                               { DecorateDoc::allocactiondecl(docactioncalls::A_FaceTarget()); }
                    | TOK_ACTIONFN_A_WOLFATTACK                               { DecorateDoc::allocactiondecl(docactioncalls::A_WolfAttack()); }
                    | TOK_ACTIONFN_A_SCREAM                                   { DecorateDoc::allocactiondecl(docactioncalls::A_Scream()); }
                    | TOK_ACTIONFN_A_FALL                                     { DecorateDoc::allocactiondecl(docactioncalls::A_Fall()); }
                    | TOK_ACTIONFN_A_JUMPIF                                   { DecorateDoc::allocactiondecl(docactioncalls::A_JumpIf()); }
                    ;

actiondeclargseq:     /* empty */
                    | actiondeclarg
                    | actiondeclargseqne ',' actiondeclarg
                    ;

actiondeclargseqne:   actiondeclarg
                    | actiondeclargseqne ',' actiondeclarg
                    ;

actiondeclarg:        actiondeclvar '=' expr                                  {
                                                                                DecorateDoc::actiondecl->args.push_back(DecorateDoc::exprs[$3]);
                                                                                DecorateDoc::exprs.clear();
                                                                              }
                    | actiondeclvar                                           {
                                                                                /* no default value for this argument */
                                                                                /* TODO: enforce argument in action call when no default provided! */
                                                                                DecorateDoc::actiondecl->args.push_back(DecorateDoc::Expr());
                                                                              }
                    ;

/* TODO: validate the action decl types are a match */
actiondeclvar:        vartype                                                 { decorate_startcond = 3; } /* just accept identifiers */
                      TOK_IDENTIFIER                                          { decorate_startcond = 2; } /* go back to arguments */
                    ;

vartype:              TOK_FLOATDECL                                           { DecorateDoc::validateargdecl<double>(); }
                    | TOK_INTEGERDECL                                         { DecorateDoc::validateargdecl<int>(); }
                    | TOK_BOOLDECL                                            { DecorateDoc::validateargdecl<bool>(); }
                    | TOK_STRINGDECL                                          { DecorateDoc::validateargdecl<std::string>(); }
                    | TOK_STATEDECL                                           { DecorateDoc::validateargdecl<std::string>(); }
                    ;

expr:                 TOK_RANDOM '(' TOK_NUM ',' TOK_NUM ')'                  { $$ = DecorateDoc::makerandomexpr($3, $5); }
                    | TOK_HEALTH                                              { $$ = DecorateDoc::makegetpropertyexpr(docproperties::Health()); }
                    | TOK_NUM                                                 { $$ = DecorateDoc::makevalueexpr($1); }
                    | TOK_DOUBLE                                              { $$ = DecorateDoc::makevalueexpr($1); }
                    | TOK_STRING                                              { $$ = DecorateDoc::makevalueexpr($1); }
                    | expr '+' expr                                           { $$ = DecorateDoc::makebinaryopexpr(docbinaryops::Add(), $1, $3); }
                    | expr '-' expr                                           { $$ = DecorateDoc::makebinaryopexpr(docbinaryops::Subtract(), $1, $3); }
                    | expr '*' expr                                           { $$ = DecorateDoc::makebinaryopexpr(docbinaryops::Multiply(), $1, $3); }
                    | expr '/' expr                                           { $$ = DecorateDoc::makebinaryopexpr(docbinaryops::Divide(), $1, $3); }
                    | expr '|' expr                                           { $$ = DecorateDoc::makebinaryopexpr(docbinaryops::BitwiseOR(), $1, $3); }
                    | expr '&' expr                                           { $$ = DecorateDoc::makebinaryopexpr(docbinaryops::BitwiseAND(), $1, $3); }
                    | '+' expr %prec UMINUS                                   { $$ = $2; }
                    | '-' expr %prec UMINUS                                   { $$ = DecorateDoc::makeunaryopexpr(docunaryops::Negate(), $2); }
                    | '(' expr ')'                                            { $$ = $2; }
                    ;

actorpropexpr:        '(' expr ')'                                            { $$ = $2; }
                    | TOK_RANDOM '(' TOK_NUM ',' TOK_NUM ')'                  { $$ = DecorateDoc::makerandomexpr($3, $5); }
                    | TOK_HEALTH                                              { $$ = DecorateDoc::makegetpropertyexpr(docproperties::Health()); }
                    | TOK_NUM                                                 { $$ = DecorateDoc::makevalueexpr($1); }
                    | TOK_DOUBLE                                              { $$ = DecorateDoc::makevalueexpr($1); }
                    | TOK_STRING                                              { $$ = DecorateDoc::makevalueexpr($1); }
                    ;
%%

int yydecorateerror (const char *s)
{
    fprintf(stderr, "%s\n", s);
    return 0;
}

namespace DecorateDoc
{
    Actor *       actor;
    Inventory *   inventory;
    Weapon *      weapon;

    Document *doc;
    DropItem *dropitem;
    exprvec_t exprs;
    actioncallvec_t actioncalls;
    ActionCalls::FuncCall *actioncall;
    ActionCalls::FuncDecl *actiondecl;
    std::vector<std::shared_ptr<ConcreteFrames::Normal>> normalframes;
    ConcreteFrames::Goto *gotoframe;
    char *actorclsname = strdup("Actor");
    std::set<std::string> actorclsnames        { Classes::Actor().name };
    std::set<std::string> inventoryclsnames    { Classes::Inventory().name };
    std::set<std::string> weaponclsnames       { Classes::Weapon().name };

    template <typename ClassType>
    bool inheritsactor(ClassType classtype, std::string name)
    {
        auto varactorclsname = DecorateUtil::MakeClassVariant(actorclsnames, inventoryclsnames, weaponclsnames);
        const auto &actorclsnames = varactorclsname.resolve(classtype);
        return actorclsnames.find(name) != actorclsnames.end();
    }

    template <typename ClassType>
    void checkinheritsactor(ClassType classtype, std::string name)
    {
        if (!inheritsactor(classtype, name))
        {
            throw DecorateUtil::ActionCalls::UnexpectedClass();
        }
    }

    namespace NonNativePrep
    {
        template <typename ClassType>
        bool preparenewactorsingle(ClassType classtype, std::string name, std::string basecls)
        {
            if (inheritsactor(classtype, basecls))
            {
                auto baseclspointer = DecorateUtil::LookupClass<ClassType>(basecls, *doc);
                auto &actors = doc.actors.resolve(classtype);
                using T = typename ClassType::value_type;
                actors.push_back(T());
                auto varactor = DecorateUtil::MakeClassVariant(actor, inventory, weapon);
                actor = varactor.resolve(classtype) = &actors.back();
                auto varactorclsname = DecorateUtil::MakeClassVariant(actorclsnames, inventoryclsnames, weaponclsnames);
                auto &actorclsnames = varactorclsname.resolve(classtype);
                actorclsnames.insert(actorclsnames.begin(), name);
                actor->basecls = baseclspointer;
                actor->classid = ClassType().id;
                actor->name = name;

                // inherit the property values of base class
                if (baseclspointer.actor)
                {
                    namespace recon = DecorateUtil::PropertyReconciler;
                    const auto &baseactor = *(dynamic_cast<const T *>(baseclspointer.actor));
                    auto varactorref = DecorateUtil::MakeClassVariant(*actor, *inventory, *weapon);
                    recon::DoActor(classtype, baseactor, varactorref.resolve(classtype));
                }
                return true;
            }
            return false;
        }

        template <typename ClassType>
        bool preparenewactorvariadic(std::string name, std::string basecls, ClassType classtype)
        {
            return preparenewactorsingle(classtype, name, basecls);
        }

        template <typename ClassType, typename... ClassTypei>
        bool preparenewactorvariadic(std::string name, std::string basecls, ClassType classtype, ClassTypei... classtyperest)
        {
            if (preparenewactorsingle(name, basecls, classtype))
                return true;
            return preparenewactorvariadic(name, basecls, classtyperest...);
        }

        template <typename Args, size_t... Is>
        bool preparenewactorimpl(std::string name, std::string basecls, Args args, std::index_sequence<Is...>)
        {
            return preparenewactorvariadic(name, basecls, tup, std::get<Is>(args)...);
        }

        template <typename Args>
        bool preparenewactor(std::string name, std::string basecls, Args args)
        {
            preparenewactorimpl(name, basecls, args, std::make_index_sequence<std::tuple_size<Args>::value>());
        }
    }

    namespace NativePrep
    {
        template <typename ClassType>
        bool preparenewactorsingle(ClassType classtype, std::string name, std::string basecls)
        {
            using ParentClassType = utilclasses::Parent<ClassType>;
            if (name == classtype.name)
            {
                if (basecls != ParentClassType().name)
                {
                    // TODO: throw exception!
                    return false;
                }

                auto baseclspointer = DecorateUtil::LookupClass<ParentClassType>(basecls, *doc);
                auto &actors = doc.actors.resolve(classtype);
                using T = typename ClassType::value_type;
                actors.push_back(T());
                auto varactor = DecorateUtil::MakeClassVariant(actor, inventory, weapon);
                actor = varactor.resolve(classtype) = &actors.back();
                auto varactorclsname = DecorateUtil::MakeClassVariant(actorclsnames, inventoryclsnames, weaponclsnames);
                auto &actorclsnames = varactorclsname.resolve(classtype);
                actorclsnames.insert(actorclsnames.begin(), name);
                actor->basecls = baseclspointer;
                actor->classid = ClassType().id;
                actor->name = name;

                // inherit the property values of base class
                if (baseclspointer.actor)
                {
                    namespace recon = DecorateUtil::PropertyReconciler;
                    using T = typename ParentClassType::value_type;
                    const auto &baseactor = *(dynamic_cast<const T *>(baseclspointer.actor));
                    auto varactorref = DecorateUtil::MakeClassVariant(*actor, *inventory, *weapon);
                    recon::DoActor(classtype, baseactor, varactorref.resolve(classtype));
                }
                return true;
            }
            return false;
        }

        template <typename ClassType>
        bool preparenewactorvariadic(std::string name, std::string basecls, ClassType classtype)
        {
            return preparenewactorsingle(classtype, name, basecls);
        }

        template <typename ClassType, typename... ClassTypei>
        bool preparenewactorvariadic(std::string name, std::string basecls, ClassType classtype, ClassTypei... classtyperest)
        {
            if (preparenewactorsingle(name, basecls, classtype))
                return true;
            return preparenewactorvariadic(name, basecls, classtyperest...);
        }

        template <typename Args, size_t... Is>
        bool preparenewactorimpl(std::string name, std::string basecls, Args args, std::index_sequence<Is...>)
        {
            return preparenewactorvariadic(name, basecls, tup, std::get<Is>(args)...);
        }

        template <typename Args>
        bool preparenewactor(std::string name, std::string basecls, Args args)
        {
            preparenewactorimpl(name, basecls, args, std::make_index_sequence<std::tuple_size<Args>::value>());
        }
    }

    static void preparenewactor(std::string name, std::string basecls, bool native)
    {
        actor = inventory = weapon = NULL;
        if (native)
        {
            NativePrep::preparenewactor(name, basecls, utilclasses::NativePreparationTuple());
        }
        else
        {
            NonNativePrep::preparenewactor(name, basecls, utilclasses::NonNativePreparationTuple());
        }
    }

    static void preparenewdropitem()
    {
        actor->dropitems.push_back(DropItem());
        dropitem = &actor->dropitems.back();
    }

    static void addframe(Frames::Stop frame)
    {
        auto f = std::make_shared<ConcreteFrames::Stop>();
        actor->frames.push_back(Frame(frame.id, f));
    }

    static void addframe(Frames::Loop frame)
    {
        auto f = std::make_shared<ConcreteFrames::Loop>();
        actor->frames.push_back(Frame(frame.id, f));
    }

    static void addframe(Frames::Goto frame)
    {
        auto f = std::make_shared<ConcreteFrames::Goto>();
        actor->frames.push_back(Frame(frame.id, f));
        gotoframe = f.get();
    }

    static void addframes(Frames::Normal frame, std::string statelabel, std::string sprite, std::string letters)
    {
        normalframes.clear();
        for (char ch : letters)
        {
            auto f = std::make_shared<ConcreteFrames::Normal>();
            f->sprite = sprite + ch;
            f->statelabel = statelabel;
            normalframes.push_back(f);

            actor->frames.push_back(Frame(Frames::Normal().id, f));

            // only the first frame in group gets the state label if there is one
            statelabel.clear();
        }
    }

    static void setmonsterflags()
    {
        actor->flags.ref().mask |= docflags::ismonster | docflags::shootable | docflags::canusewalls | docflags::countkill | docflags::solid;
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

class AWeapon : public DecorateDoc::Weapon
{
public:
};

namespace DecorateObject
{
    namespace docprop = DecorateDoc::Expressions::Properties;

    void ReadProperty(const AWeapon &weapon, docprop::Health prop, int32_t &result)
    {
        result = weapon.health;
    }

    namespace docactioncalls = DecorateDoc::ActionCalls;

    void ActionHandler(docactioncalls::A_Look func, AWeapon &weapon, int flags, double minseedist, double maxseedist, double maxheardist, double fov, std::string state)
    {
        std::cout << flags << " " << fov << std::endl;
    }
}

#include "decoratecall.h"

int main(int argc, char **argv)
{
    yydecoratedebug=1;

    FILE *fp = argc>=2 ? fopen(argv[1], "r") : stdin;

    DecorateDoc::Document doc;
    parse(fp, doc);

    //DecorateDoc::RANDFUNC = [](int min, int max) -> int
    //{
    //    return (min+max)/2;
    //};

    int res = 0;
    AWeapon weapon;

    namespace callexpr = DecorateCall::Expressions;
    auto it = doc.actors.begin();
    it++;
    callexpr::EvaluatePrim(it->damage, weapon, res);
    std::cerr << res << std::endl;

    it++;
    namespace callaction = DecorateCall::ActionCalls;
    callaction::Invoke(asNormal(it->frames[0])->thinkfn, weapon);

    if (fp != stdin)
        fclose(fp);
    return 0;
}
#endif
