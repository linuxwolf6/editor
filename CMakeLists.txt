cmake_minimum_required(VERSION 3.10)
project(LegacyEditor)

# CMake C and C++ standards
set(CMAKE_C_STANDARD 99)
set(CMAKE_CXX_STANDARD 17)

set(CMAKE_SYSTEM_NAME Windows)
set(CMAKE_SYSTEM_PROCESSOR x86_64)
#set(CMAKE_C_COMPILER x86_64-w64-mingw32-gcc)
#set(CMAKE_CXX_COMPILER x86_64-w64-mingw32-g++)

# ------------------------------------------------------------
# Install prefixes
# ------------------------------------------------------------
find_package(PkgConfig REQUIRED)
pkg_check_modules(SDL2 REQUIRED IMPORTED_TARGET sdl2)
pkg_check_modules(SDL2_MIXER REQUIRED IMPORTED_TARGET SDL2_mixer)

# ------------------------------------------------------------
# Query SDL compile + link flags
# ------------------------------------------------------------
# Compiler flags
#set(CMAKE_C_FLAGS "-g -O0 -Wall -Werror -Wpointer-arith -Wreturn-type -Wwrite-strings -Wcast-align")
set(CMAKE_C_FLAGS "-g -O0 -DVERSION_DISPLAY='\"V1.00\"' -DEXENAME='\"Editor\"' -DSDL_TRUE_COLOR")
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
    wl_walltileconfig.cpp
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
    lw_imgui.cpp
    lw_session.cpp
    lw_mouse.cpp
    lw_picker.cpp
    lw_command.cpp
    lw_camera.cpp
    lw_color.cpp
    lw_nbmap.cpp
    lw_pngwrite.cpp
    asmcomp.cpp
    vieasm.cpp
    deps/imgui/imgui.cpp
    deps/imgui/imgui_draw.cpp
    deps/imgui/imgui_tables.cpp
    deps/imgui/imgui_widgets.cpp
    deps/imgui/imgui_demo.cpp
    deps/imgui/backends/imgui_impl_sdl2.cpp
    deps/imgui/backends/imgui_impl_opengl3.cpp
)

set(JSON_LIB_TARGET)

## Include platform-specific image and JSON dependencies
if(WIN32)
    # Get the home directory for portability (optional)
    get_filename_component(HOME_DIR "$ENV{HOME}" ABSOLUTE)

    add_subdirectory(thirdparty/zlib)
    # Set ZLIB variables correctly
    set(ZLIB_LIBRARY zlib)
    set(ZLIB_INCLUDE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/thirdparty/zlib")
    
    add_subdirectory(thirdparty/libpng)
    
    # Before adding libpng, ensure zlib has been included.
    target_include_directories(png_static PRIVATE ${ZLIB_INCLUDE_DIR})

    set(PNG_LIBRARIES zlib png_static)

    find_package(nlohmann_json CONFIG REQUIRED)
    set(JSON_LIB_TARGET nlohmann_json::nlohmann_json)

    # Find and include libpng
    #find_package(PNG REQUIRED)
endif()

# Find and include OpenGL
find_package(OpenGL REQUIRED)

# Create executable
add_executable(LegacyEditor ${SRCS} deps/glad.c)

# Include dependencies if necessary
target_include_directories(LegacyEditor PRIVATE deps deps/imgui deps/imgui/backends)
target_compile_definitions(LegacyEditor PRIVATE USE_IMGUI)

# Link libraries
if(WIN32)
    set(SDL2_MAIN_LIB SDL2main)
endif()
target_link_libraries(LegacyEditor ${SDL2_MAIN_LIB} ${PNG_LIBRARIES} ${OPENGL_LIBRARIES} PkgConfig::SDL2 PkgConfig::SDL2_MIXER ${JSON_LIB_TARGET})

# --- Apply flags ---
target_compile_options(LegacyEditor PRIVATE ${SDL2_CFLAGS_OTHER} ${SDL2_MIXER_CFLAGS_OTHER})
target_link_options(LegacyEditor PRIVATE -mwindows)
