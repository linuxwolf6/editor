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
set(SDL12_PREFIX
    "$ENV{HOME}/tasks/tr/sdl_1_2_cross_build/SDL-1.2.15-inst"
)

set(SDL_MIXER_PREFIX
    "$ENV{HOME}/tasks/tr/sdl_1_2_cross_build/SDL_mixer-1.2.12-inst"
)

# ------------------------------------------------------------
# Locate sdl-config (CRITICAL for SDL 1.2 on Windows)
# ------------------------------------------------------------
find_program(SDL12_CONFIG sdl-config
    PATHS ${SDL12_PREFIX}/bin
    NO_DEFAULT_PATH
)

if (NOT SDL12_CONFIG)
    message(FATAL_ERROR "sdl-config not found in ${SDL12_PREFIX}/bin")
endif()

# ------------------------------------------------------------
# Query SDL compile + link flags
# ------------------------------------------------------------
execute_process(
    COMMAND ${SDL12_CONFIG} --cflags
    OUTPUT_VARIABLE SDL12_CFLAGS
    OUTPUT_STRIP_TRAILING_WHITESPACE
)

execute_process(
    COMMAND ${SDL12_CONFIG} --libs
    OUTPUT_VARIABLE SDL12_LIBS
    OUTPUT_STRIP_TRAILING_WHITESPACE
)

message("SDL12_LIBS ${SDL12_LIBS}")

# Convert strings to proper CMake lists
separate_arguments(SDL12_CFLAGS)
separate_arguments(SDL12_LIBS)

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
    lw_mouse.cpp
    lw_picker.cpp
    lw_command.cpp
    lw_camera.cpp
    lw_color.cpp
    lw_nbmap.cpp
    lw_pngwrite.cpp
    asmcomp.cpp
    vieasm.cpp
)

set(JSON_LIB_TARGET)

## Include SDL 1.2 paths depending on the platform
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
target_include_directories(LegacyEditor PRIVATE 
    deps
    ${SDL_MIXER_PREFIX}/include
)

# ------------------------------------------------------------
# Library search paths
# ------------------------------------------------------------
target_link_directories(LegacyEditor PRIVATE
    ${SDL_MIXER_PREFIX}/lib
)

# Link libraries
target_link_libraries(LegacyEditor ${PNG_LIBRARIES} ${OPENGL_LIBRARIES} SDL_mixer ${SDL12_LIBS} ${JSON_LIB_TARGET})

# --- Apply flags ---
target_compile_options(LegacyEditor PRIVATE ${SDL12_CFLAGS})
target_link_options(LegacyEditor PRIVATE -mwindows)
