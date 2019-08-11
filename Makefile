CONFIG ?= config.default
-include $(CONFIG)

ifneq ($(LEGACYENGINE_CROSSCOMPILE),y)
CFLAGS += -g -O0
endif

#VERSION_WOLF3D := y
#VERSION_SPEAR := y
#VERSION_WOLF3D_SHAREWARE := y

ifeq ($(LEGACYENGINE_CROSSCOMPILE),y)
BINARY    ?= wolf3d.exe
else
BINARY    ?= wolf3d
endif
PREFIX    ?= /usr/local
MANPREFIX ?= $(PREFIX)

INSTALL         ?= install
INSTALL_PROGRAM ?= $(INSTALL) -m 555 -s
INSTALL_MAN     ?= $(INSTALL) -m 444
INSTALL_DATA    ?= $(INSTALL) -m 444

ifeq ($(LEGACYENGINE_CROSSCOMPILE),y)
#CC            = i586-mingw32msvc-g++
CXX            = i686-w64-mingw32-g++-win32
CC             = i686-w64-mingw32-gcc-win32
#CXX            = x86_64-w64-mingw32-g++
#CC             = x86_64-w64-mingw32-gcc
endif

ifeq ($(LEGACYENGINE_CROSSCOMPILE),y)
SDL_CONFIG    ?= /opt/SDL-1.2.13/bin/i586-mingw32msvc-sdl-config
else
SDL_CONFIG    ?= sdl-config
endif
CFLAGS_SDL    ?= $(shell $(SDL_CONFIG) --cflags)
ifeq ($(LEGACYENGINE_CROSSCOMPILE),y)
CFLAGS_SDL    += -I/opt/SDL-1.2.13/include
endif
LDFLAGS_SDL   ?= $(shell $(SDL_CONFIG) --libs)

ifeq ($(USE_GLFW),y)
ifeq ($(LEGACYENGINE_CROSSCOMPILE),y)
GLFW_PKG_PATH=/opt/glfw-3.2.1-i686/lib/pkgconfig
endif
CFLAGS += $(shell env PKG_CONFIG_PATH=$(GLFW_PKG_PATH) pkg-config --cflags glfw3)
LDFLAGS += $(shell env PKG_CONFIG_PATH=$(GLFW_PKG_PATH) pkg-config --static --libs glfw3)
endif

#RES           ?= --res 320 200
#RES           ?= --res 320 240
#RES           ?= --resf 368 240
#RES           ?= --resf 736 480
#RES           ?= --res 640 400
#RES           ?= --res 960 600
#RES           ?= --res 960 720
RES           ?= --res 1280 800
#RES           ?= --res 1600 900
WINDOWED      ?= --windowed --sreboog
EDITMODE      ?= --editmode
#SKILL         ?= --baby
SKILL         ?= --hard
#TEDLEVEL      ?= --tedlevel 0 --nowait $(SKILL)
NOSOUND       ?= --nosound
#ENABLEGL      ?= --gl
#IGNORENUMCHUNKS ?= --ignorenumchunks

VERSION       = V1.00
EXENAME       = Legacy
VERSION_DISPLAY = $(VERSION)
EDITSTATE_FILE ?= editstate.wle
USE_SNOW      = n
USE_SPEARPAL  = y

CFLAGS += -DEXENAME='"$(EXENAME)"'
CFLAGS += -DVERSION_DISPLAY='"$(VERSION_DISPLAY)"'
CFLAGS += -DEDITSTATE_FILE='"$(EDITSTATE_FILE)"'
CFLAGS += -DGAMESPRDIR='"$(GAMESPRDIR)"'
ifeq ($(USE_FLOORCEILINGTEX),y)
CFLAGS += -DUSE_FLOORCEILINGTEX
endif
ifeq ($(USE_GLFW),y)
CFLAGS += -DUSE_GLFW
endif
ifeq ($(USE_HIRES),y)
CFLAGS += -DUSE_HIRES
endif
ifeq ($(USE_BIGMAPS),y)
CFLAGS += -DUSE_BIGMAPS
endif
ifeq ($(USE_NOELEVATORS),y)
CFLAGS += -DUSE_NOELEVATORS
endif
ifneq ($(GAMEFILEEXT),)
CFLAGS += -DGAMEFILEEXT='$(GAMEFILEEXT)'
endif
ifneq ($(USE_LATCHPICS_LUMP_START),)
CFLAGS += -DUSE_LATCHPICS_LUMP_START=$(USE_LATCHPICS_LUMP_START)
endif
ifneq ($(USE_LATCHPICS_LUMP_END),)
CFLAGS += -DUSE_LATCHPICS_LUMP_END=$(USE_LATCHPICS_LUMP_END)
endif
ifneq ($(USE_ENUMEND),)
CFLAGS += -DUSE_ENUMEND=$(USE_ENUMEND)
endif
ifeq ($(USE_DIAGWALLS),y)
CFLAGS += -DUSE_DIAGWALLS
endif

ifeq ($(PROFILING),y)
CFLAGS += -pg
endif

ifeq ($(USE_SNOW),y)
CFLAGS += -DUSE_SNOW
endif

ifeq ($(USE_SPEARPAL),y)
CFLAGS += -DUSE_SPEARPAL
endif

RUN_GAME_DIR  ?= games/spear
CEW3D_DIR ?= chaosedit/mapobjects/Wolfenstein 3D

ifneq ($(LEGACYENGINE_CROSSCOMPILE),y)
CFLAGS += -DNOFADE
CFLAGS += -DLAZY_LOAD_SOUNDS
#CFLAGS += -DGODMODE_DEFAULTON
#CFLAGS += -DVERBOSE_ASMCOMP
#CFLAGS += -DVERBOSE_VIEASM
CFLAGS += -DDEBUG_INJECT
#CFLAGS += -DDEBUG_ALWAYSARMED
#CFLAGS += -DDEBUG_FOOTSTEP
#CFLAGS += -DRGB_LSB_FIRST
#CFLAGS += -DSDL_EDITOR
#CFLAGS += -DDEBUG_OBJECT_MANAGER
#CFLAGS += -DDEBUG_CHECK_OBJINDEXARR
endif
CFLAGS += -DSDL_TRUE_COLOR

RUN_GAME_ARGS ?= $(WINDOWED) $(GAME_RES) $(NOSOUND) \
	$(RES) $(TEDLEVEL) $(ENABLEGL) $(IGNORENUMCHUNKS)
#VALGRIND      := valgrind -v #--tool=massif

CFLAGS += $(CFLAGS_SDL)
CFLAGS += -I./deps

CFLAGS += -Wall -Werror -Wno-unknown-pragmas -Wno-unused-function
#CFLAGS += -W
CFLAGS += -Wpointer-arith
CFLAGS += -Wreturn-type
CFLAGS += -Wno-write-strings
CFLAGS += -Wcast-align
CFLAGS += -std=c++14
ifeq ($(USE_STANDALONEPARSER),y)
CFLAGS += -DSTANDALONEPARSER
endif

CCFLAGS += $(CFLAGS)
CCFLAGS += -std=gnu99
CCFLAGS += -Werror-implicit-function-declaration
CCFLAGS += -Wimplicit-int
CCFLAGS += -Wsequence-point

CXXFLAGS += $(CFLAGS)

LDFLAGS += $(LDFLAGS_SDL)

LDFLAGS += -lSDL_mixer
ifeq ($(USE_GLFW),)
LDFLAGS += -lGL -lGLU
endif
ifeq ($(LEGACYENGINE_CROSSCOMPILE),y)
LDFLAGS += -static-libgcc -static-libstdc++
endif

SRCS :=
SRCS += fmopl.cpp
SRCS += id_ca.cpp
SRCS += id_in.cpp
SRCS += id_pm.cpp
SRCS += id_us_1.cpp
SRCS += id_vh.cpp
SRCS += id_vl.cpp
SRCS += signon.cpp
SRCS += wl_act1.cpp
SRCS += wl_act2.cpp
SRCS += wl_agent.cpp
SRCS += wl_atmos.cpp
SRCS += wl_cloudsky.cpp
SRCS += wl_debug.cpp
SRCS += wl_draw.cpp
SRCS += wl_floorceiling.cpp
SRCS += wl_game.cpp
SRCS += wl_inter.cpp
SRCS += wl_main.cpp
SRCS += wl_menu.cpp
SRCS += wl_parallax.cpp
SRCS += wl_play.cpp
SRCS += wl_state.cpp
SRCS += wl_text.cpp
SRCS += wl_shade.cpp
SRCS += wl_dir3dspr.cpp
SRCS += wl_goal.cpp
SRCS += wl_ed.cpp
SRCS += wl_pathfinder.cpp
SRCS += lw_edit.cpp
SRCS += lw_font.cpp
SRCS += lw_fs.cpp
SRCS += lw_keys.cpp
SRCS += lw_misc.cpp
SRCS += lw_vec.cpp
SRCS += lw_timer.cpp
SRCS += lw_img.cpp
SRCS += lw_colorremap.cpp
SRCS += lw_maptool.cpp
SRCS += lw_tileviewer.cpp
SRCS += lw_picviewer.cpp
SRCS += lw_gl.cpp
SRCS += lw_mouse.cpp
SRCS += lw_picker.cpp
SRCS += lw_command.cpp
SRCS += lw_color.cpp
SRCS += lw_uwmftool.cpp
SRCS += lw_uwefpicker.cpp
SRCS += lw_resourcelib.cpp
SRCS += uwmfdoc.cpp
SRCS += uwefdoc.cpp
SRCS += decoratedoc.cpp
SRCS += decoratecall.cpp
SRCS += decorateutil.cpp
SRCS += asmcomp.cpp
SRCS += vieasm.cpp
ifneq ($(USE_GLFW),)
SRCS += lw_glfw.cpp
endif

DEPS = $(filter %.d, $(SRCS:.c=.d) $(SRCS:.cpp=.d))
OBJS = $(filter %.o, $(SRCS:.c=.o) $(SRCS:.cpp=.o))
ifeq ($(LEGACYENGINE_CROSSCOMPILE),y)
#ICORES  = Legacy.res
endif

PARSERLANGS = uwmf uwef decorate
PARSERSRCS = $(foreach lang,$(PARSERLANGS),$(lang).yy.cc $(lang).tab.cc)
PARSEROBJS = $(foreach lang,$(PARSERLANGS),$(lang).yy.o $(lang).tab.o)
PARSERDEPS = $(foreach lang,$(PARSERLANGS),$(lang).yy.d $(lang).tab.d)
PARSERSRCHEADERS = $(foreach lang,$(PARSERLANGS),$(lang).tab.h)
PARSERS = $(foreach lang,$(PARSERLANGS),$(lang)parser)

getlang = $(patsubst %.$(2),%,$(1))

OBJS += $(PARSEROBJS)
DEPS += $(PARSERDEPS)

.SUFFIXES:
.SUFFIXES: .c .cpp .d .o .cc

Q ?= @

ifeq ($(USE_STANDALONEPARSER),y)
TARGETS += $(PARSERS)
else
TARGETS += $(BINARY)
endif

all: $(TARGETS)

ifndef NO_DEPS
depend: $(DEPS)

ifeq ($(findstring $(MAKECMDGOALS), clean depend Data latest cleanparser),)
-include $(DEPS)
endif
endif

%.tab.h: %.y %doc.h
	@echo '===> BISON $< -> $@'
	$(Q)bison -d -p yy$(call getlang,$<,y) $<
	$(Q)rm $(call getlang,$<,y).tab.c # don't want the C file

%.yy.cc: %.lex %.tab.h
	@echo '===> FLEX $< -> $@'
	$(Q)flex -Pyy$(call getlang,$@,yy.cc) -o$@ $<

# hack below for multiple parsers and my version of bison
%.tab.cc: %.y
	@echo '===> BISON $< -> $@'
	$(Q)bison -p yy$(call getlang,$<,y) $< -o $@ # --debug --verbose
	$(Q)( \
	  PARSELANG="$(call getlang,$<,y)"; \
	  sed -i "s/YY_parse_DEBUG != 0/1/g;s/yynerrs/yy$${PARSELANG}nerrs/g" $@ \
	)

%.yy.o: %.yy.cc
	@echo '===> CXX $<'
	$(Q)$(CXX) $(CXXFLAGS) -c $< -o $@

%.tab.o: %.tab.cc
	@echo '===> CXX $<'
	$(Q)$(CXX) $(CXXFLAGS) -c $< -o $@

decorateparser: decorate.yy.o decorate.tab.o decoratedoc.o decoratecall.o decorateutil.o
	@echo '===> LD $@'
	$(Q)( $(CXX) $(CFLAGS) decorate.yy.o decorate.tab.o decoratedoc.o decoratecall.o decorateutil.o -o decorateparser )

%parser: %.yy.o %.tab.o %doc.o
	@echo '===> LD $@'
	$(Q)( PARSELANG="$(call getlang,$<,yy.o)"; $(CXX) $(CFLAGS) $${PARSELANG}.yy.o $${PARSELANG}.tab.o $${PARSELANG}doc.o -o $${PARSELANG}parser )

cleanparser:
	$(RM) $(PARSEROBJS) $(PARSERSRCS) $(PARSERSRCHEADERS) $(patsubst %,%parser,$(PARSERLANGS))

$(BINARY): $(OBJS) $(ICORES)
	@echo '===> LD $@'
	$(Q)$(CXX) $(CFLAGS) $(OBJS) deps/glad.c $(LDFLAGS) -o $@ $(ICORES)

ifeq ($(LEGACYENGINE_CROSSCOMPILE),y)
ICO = $(EXENAME).rc

$(ICORES): $(ICO)
	@echo '===> WINDRES $<'
	$(Q)i586-mingw32msvc-windres $< -O coff -o $@
endif

.c.o:
	@echo '===> CC $<'
	$(Q)$(CC) $(CCFLAGS) -c $< -o $@

.cpp.o:
	@echo '===> CXX $<'
	$(Q)$(CXX) $(CXXFLAGS) -c $< -o $@

%.yy.o: %.yy.cc
	@echo '===> CXX $<'
	$(Q)$(CXX) $(CXXFLAGS) -c $< -o $@

.c.d:
	@echo '===> DEP $<'
	$(Q)$(CC) $(CCFLAGS) -MM $< | sed 's#^$(@F:%.d=%.o):#$@ $(@:%.d=%.o):#' > $@

.cpp.d:
	@echo '===> DEP $<'
	$(Q)$(CXX) $(CXXFLAGS) -MM $< | sed 's#^$(@F:%.d=%.o):#$@ $(@:%.d=%.o):#' > $@

%.yy.d: %.yy.cc
	@echo '===> DEP $<'
	$(Q)$(CXX) $(CXXFLAGS) -MM $< | sed 's#^$(@F:%.d=%.o):#$@ $(@:%.d=%.o):#' > $@

%.tab.d: %.tab.cc
	@echo '===> DEP $<'
	$(Q)$(CXX) $(CXXFLAGS) -MM $< | sed 's#^$(@F:%.d=%.o):#$@ $(@:%.d=%.o):#' > $@

clean distclean:
	@echo '===> CLEAN'
	$(Q)rm -fr $(DEPS) $(OBJS) $(BINARY) $(ICORES) $(PARSERSRCS) $(PARSERSRCHEADERS) $(patsubst %,%parser,$(PARSERLANGS))

install: $(BINARY)
	@echo '===> INSTALL'
	$(Q)$(INSTALL) -d $(PREFIX)/bin
	$(Q)$(INSTALL_PROGRAM) $(BINARY) $(PREFIX)/bin

run: $(BINARY)
	( cd $(RUN_GAME_DIR); $(VALGRIND) $(shell pwd)/wolf3d $(RUN_GAME_ARGS) )

debug-run: $(BINARY)
	( cd $(RUN_GAME_DIR); gdb --args $(shell pwd)/wolf3d $(RUN_GAME_ARGS) )
