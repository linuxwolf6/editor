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
JSON_CFLAGS   ?= $(shell pkg-config --cflags nlohmann_json 2>/dev/null)
JSON_LIBS     ?= $(shell pkg-config --libs nlohmann_json 2>/dev/null)
GTEST_FLAGS   ?= $(shell pkg-config --cflags --libs gtest 2>/dev/null)

# Dear ImGui (deps/imgui submodule). Core is platform/renderer-agnostic;
# backends require GLFW + OpenGL (USE_GLFW), there is no SDL 1.2 backend.
USE_IMGUI     ?= y
IMGUI_DIR     := deps/imgui
ifeq ($(USE_IMGUI),y)
CFLAGS += -DUSE_IMGUI
CFLAGS += -I$(IMGUI_DIR) -I$(IMGUI_DIR)/backends
IMGUI_SRCS := $(IMGUI_DIR)/imgui.cpp
IMGUI_SRCS += $(IMGUI_DIR)/imgui_draw.cpp
IMGUI_SRCS += $(IMGUI_DIR)/imgui_tables.cpp
IMGUI_SRCS += $(IMGUI_DIR)/imgui_widgets.cpp
IMGUI_SRCS += $(IMGUI_DIR)/imgui_demo.cpp
ifneq ($(USE_GLFW),)
IMGUI_SRCS += $(IMGUI_DIR)/backends/imgui_impl_glfw.cpp
IMGUI_SRCS += $(IMGUI_DIR)/backends/imgui_impl_opengl3.cpp
endif
endif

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
#RES           ?= --res 1280 800
#RES           ?= --res 1600 900
#RES           ?= --res 2560 1600
RES           ?= --res 2240 1400
WINDOWED      ?= --windowed --sreboog
EDITMODE      ?= --editmode
#SKILL         ?= --baby
SKILL         ?= --hard
#TEDLEVEL      ?= --tedlevel 0 --nowait $(SKILL)
NOSOUND       ?= --nosound
#ENABLEGL      ?= --gl
#IGNORENUMCHUNKS ?= --ignorenumchunks
LARGEFONT     ?= --largefont
#GAME_FOLDER   = sod1_eisenXtreme
#GAME_FOLDER   = wolf3d_full
GAME_FOLDER   = valentine_new
#EDITOR_GAME   = sod1_eisenXtreme
EDITOR_GAME   = valentines_pack
GAME_ARG      = --game $(EDITOR_GAME)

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

#RUN_GAME_DIR  ?= games/spear
#RUN_GAME_DIR  ?= $(HOME)/tasks/tr/sodextreme/games/$(GAME_FOLDER)
RUN_GAME_DIR  ?= $(HOME)/tasks/games/$(GAME_FOLDER)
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
	$(RES) $(TEDLEVEL) $(ENABLEGL) $(IGNORENUMCHUNKS) $(LARGEFONT) $(GAME_ARG)
#VALGRIND      := valgrind -v #--tool=massif

CFLAGS += $(CFLAGS_SDL)
CFLAGS += $(JSON_CFLAGS)
CFLAGS += -I.
CFLAGS += -I./deps

CFLAGS += -Wall -Wno-unknown-pragmas -Wno-class-memaccess -Wno-sign-compare
#CFLAGS += -W
CFLAGS += -Wpointer-arith
CFLAGS += -Wreturn-type
CFLAGS += -Wwrite-strings
CFLAGS += -Wcast-align

CCFLAGS += $(CFLAGS)
CCFLAGS += -std=c++17
CCFLAGS += -Werror-implicit-function-declaration
CCFLAGS += -Wimplicit-int
CCFLAGS += -Wsequence-point

CXXFLAGS += $(CFLAGS)

LDFLAGS += $(LDFLAGS_SDL)
LDFLAGS += $(JSON_LIBS)

LDFLAGS += -lSDL_mixer -lpng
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
SRCS += wl_walltileconfig.cpp
SRCS += lw_edit.cpp
SRCS += lw_font.cpp
SRCS += lw_fs.cpp
SRCS += lw_keys.cpp
SRCS += lw_misc.cpp
SRCS += lw_vec.cpp
SRCS += lw_timer.cpp
SRCS += lw_img.cpp
SRCS += lw_colorremap.cpp
SRCS += lw_agent.cpp
SRCS += lw_maptool.cpp
SRCS += lw_tileviewer.cpp
SRCS += lw_picviewer.cpp
SRCS += lw_gl.cpp
SRCS += lw_mouse.cpp
SRCS += lw_picker.cpp
SRCS += lw_command.cpp
SRCS += lw_camera.cpp
SRCS += lw_color.cpp
SRCS += lw_nbmap.cpp
SRCS += lw_pngwrite.cpp
SRCS += asmcomp.cpp
SRCS += vieasm.cpp
ifneq ($(USE_GLFW),)
SRCS += lw_glfw.cpp
endif
ifeq ($(USE_IMGUI),y)
SRCS += lw_imgui.cpp
SRCS += $(IMGUI_SRCS)
endif

DEPS = $(filter %.d, $(SRCS:.c=.d) $(SRCS:.cpp=.d))
OBJS = $(filter %.o, $(SRCS:.c=.o) $(SRCS:.cpp=.o))
ifeq ($(LEGACYENGINE_CROSSCOMPILE),y)
#ICORES  = Legacy.res
endif

.SUFFIXES:
.SUFFIXES: .c .cpp .d .o

Q ?= @

all: $(BINARY)

TESTS := tests/test_walltileconfig tests/test_png_export

test: $(TESTS)

tests/test_walltileconfig: tests/test_walltileconfig.cpp wl_walltileconfig.cpp
	@echo '===> CXX $@'
	$(Q)$(CXX) $(CXXFLAGS) $(JSON_CFLAGS) $^ $(LDFLAGS) $(GTEST_FLAGS) -lpthread -o $@

tests/test_png_export: tests/test_png_export.cpp lw_pngwrite.cpp
	@echo '===> CXX $@'
	$(Q)$(CXX) $(CXXFLAGS) $(JSON_CFLAGS) $^ $(LDFLAGS) $(GTEST_FLAGS) -lpthread -o $@

ifndef NO_DEPS
depend: $(DEPS)

ifeq ($(findstring $(MAKECMDGOALS), clean depend Data latest),)
-include $(DEPS)
endif
endif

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

.c.d:
	@echo '===> DEP $<'
	$(Q)$(CC) $(CCFLAGS) -MM $< | sed 's#^$(@F:%.d=%.o):#$@ $(@:%.d=%.o):#' > $@

.cpp.d:
	@echo '===> DEP $<'
	$(Q)$(CXX) $(CXXFLAGS) -MM $< | sed 's#^$(@F:%.d=%.o):#$@ $(@:%.d=%.o):#' > $@

clean distclean:
	@echo '===> CLEAN'
	$(Q)rm -fr $(DEPS) $(OBJS) $(BINARY) $(ICORES) $(TESTS)

install: $(BINARY)
	@echo '===> INSTALL'
	$(Q)$(INSTALL) -d $(PREFIX)/bin
	$(Q)$(INSTALL_PROGRAM) $(BINARY) $(PREFIX)/bin

run: $(BINARY)
	( cd $(RUN_GAME_DIR); $(VALGRIND) $(shell pwd)/wolf3d $(RUN_GAME_ARGS) )

debug-run: $(BINARY)
	( cd $(RUN_GAME_DIR); gdb --args $(shell pwd)/wolf3d $(RUN_GAME_ARGS) )

NB_GAMEDIR ?= $(HOME)/tasks/tr/nbilling_raycaster/raycaster

run-nb:
	cp data/rawmaps/test.map $(NB_GAMEDIR)/EditorMaps/lw1.map
	cp data/rawmaps/testnb.map $(NB_GAMEDIR)/Maps/lw1.map
	cp data/rawmaps/testnb.map $(NB_GAMEDIR)/Maps/testMap.map
	( cd $(NB_GAMEDIR); ./build/Game )

gen-links-nb:
	@#rm -f data/games/$(EDITOR_GAME)/textures/*.png
	( cd data/games/$(EDITOR_GAME); ../../gen-links-nb.sh $(NB_GAMEDIR) )

get-latest-map:
	cp $(NB_GAMEDIR)/EditorMaps/lw1.map data/rawmaps/test.map 

NB_DROPBOX_DIR ?= $(HOME)/Dropbox/NbShooter/DropboxShared/LatestBuild

nb-sync-to-dropbox:
	rm -rf $(NB_DROPBOX_DIR)/Textures
	rm -rf $(NB_DROPBOX_DIR)/Sfx
	cp -a $(NB_GAMEDIR)/Textures $(NB_DROPBOX_DIR)/
	cp -a $(NB_GAMEDIR)/Sfx $(NB_DROPBOX_DIR)/
	cp -f $(NB_GAMEDIR)/Maps/*.map $(NB_DROPBOX_DIR)/Maps/
	cp -f $(NB_GAMEDIR)/*.ini $(NB_DROPBOX_DIR)/
	cp -f $(NB_GAMEDIR)/../Game.exe $(NB_DROPBOX_DIR)/Game.exe
