cmake_minimum_required(VERSION 2.8.12)
project(Editor)

set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(SDL REQUIRED)
set(SDL_LIBRARIES ${SDL_LIBRARY})
set(SDL_INCLUDE_DIRS ${SDL_INCLUDE_DIR})
include_directories(${SDL_INCLUDE_DIRS})

set(wxUSE_OPENGL 1)
find_package(wxWidgets REQUIRED gl core base adv OPTIONAL_COMPONENTS net)
include(${wxWidgets_USE_FILE})

find_package(OpenGL REQUIRED)

set(SOURCE_FILES
	wl_myapp.cpp
	wl_main.cpp
	wl_ed.cpp
	wl_act1.cpp
	wl_act2.cpp
	wl_agent.cpp
	wl_atmos.cpp
	wl_cloudsky.cpp
	wl_debug.cpp
	wl_draw.cpp
	wl_floorceiling.cpp
	wl_game.cpp
	wl_inter.cpp
	wl_menu.cpp
	wl_parallax.cpp
	wl_play.cpp
	wl_state.cpp
	wl_text.cpp
	wl_shade.cpp
	wl_dir3dspr.cpp
	wl_goal.cpp
	wl_pathfinder.cpp
	id_ca.cpp
	id_in.cpp
	id_pm.cpp
	id_us_1.cpp
	id_vh.cpp
	id_vl.cpp
	signon.cpp
	asmcomp.cpp
	vieasm.cpp
	lw_edit.cpp
	lw_font.cpp
	lw_fs.cpp
	lw_keys.cpp
	lw_misc.cpp
	lw_vec.cpp
	lw_timer.cpp
	lw_img.cpp
	lw_colorremap.cpp
	lw_maptool.cpp
	lw_tileviewer.cpp
	lw_picviewer.cpp
	lw_gl.cpp
	lw_mouse.cpp
	lw_picker.cpp
	lw_command.cpp
	lw_color.cpp
	lw_uwmftool.cpp
	lw_uwefpicker.cpp
	lw_resourcelib.cpp
	uwefdoc.cpp
	uwef.tab.cc
	uwef.yy.cc
	uwmfdoc.cpp
	uwmf.tab.cc
	uwmf.yy.cc
)

add_executable(Editor ${SOURCE_FILES})
target_link_libraries(Editor ${SDL_LIBRARIES} ${wxWidgets_LIBRARIES} GL png)

#include_directories(deps)

add_definitions(-DUSE_WX -DSDL_TRUE_COLOR -DDISABLE_MIXER)
