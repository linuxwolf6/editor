# It would be nice if this were a functional cmake project. I am only
# using this file to generate compile_commands.json for the LSP!
cmake_minimum_required(VERSION 3.10)
project(LegacyEngine)

# Determine binary name based on cross-compilation flag
set(BINARY "wolf3d")

# CMake C and C++ standards
set(CMAKE_C_STANDARD 99)
set(CMAKE_CXX_STANDARD 11)

# Compiler flags
set(CMAKE_C_FLAGS "-g -O0 -Wall -Werror -Wpointer-arith -Wreturn-type -Wwrite-strings -Wcast-align")
set(CMAKE_CXX_FLAGS "${CMAKE_C_FLAGS}")

# Source files
set(SRCS
    fmopl.cpp
    id_ca.cpp
    id_in.cpp
    id_pm.cpp
    id_us_1.cpp
    id_vh.cpp
    id_vl.cpp
    signon.cpp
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
    wl_main.cpp
    wl_menu.cpp
    wl_parallax.cpp
    wl_play.cpp
    wl_state.cpp
    wl_text.cpp
    wl_shade.cpp
    wl_dir3dspr.cpp
    wl_goal.cpp
    wl_ed.cpp
    wl_pathfinder.cpp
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
    lw_camera.cpp
    lw_color.cpp
    asmcomp.cpp
    vieasm.cpp
)

# Include dependencies if necessary
include_directories(deps)

# Create executable
add_executable(${BINARY} ${SRCS} deps/glad.c)

# Link libraries
target_link_libraries(${BINARY})
