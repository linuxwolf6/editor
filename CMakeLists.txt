cmake_minimum_required(VERSION 2.8.12)
project(Editor)

set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(SDL REQUIRED)
#string(TOUPPER "SDL" SDL1_VAR)
set(SDL_LIBRARIES ${SDL_LIBRARY})
set(SDL_INCLUDE_DIRS ${SDL_INCLUDE_DIR})
include_directories(${SDL_INCLUDE_DIRS})

find_package(wxWidgets REQUIRED net gl adv core base)
include(${wxWidgets_USE_FILE})

set(SOURCE_FILES
	wl_myapp.cpp
	#wl_main.cpp
	#wl_ed.cpp
	#lw_edit.cpp
	#lw_font.cpp
	#lw_fs.cpp
	#lw_keys.cpp
	#lw_misc.cpp
	#lw_vec.cpp
	#lw_timer.cpp
	#lw_img.cpp
	#lw_colorremap.cpp
	#lw_maptool.cpp
	#lw_tileviewer.cpp
	#lw_picviewer.cpp
	#lw_gl.cpp
	#lw_mouse.cpp
	#lw_picker.cpp
	#lw_command.cpp
	#lw_color.cpp
	#lw_uwmftool.cpp
	#lw_uwefpicker.cpp
	#lw_resourcelib.cpp
	#uwefdoc.cpp
	#uwef.tab.cc
	#uwmfdoc.cpp
	#uwmf.tab.cc
)

add_executable(Editor ${SOURCE_FILES})
target_link_libraries(Editor ${SDL_LIBRARIES} ${wxWidgets_LIBRARIES})

#include_directories(deps)

add_definitions(-DUSE_WX -DSDL_TRUE_COLOR)
