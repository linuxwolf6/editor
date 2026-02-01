BUILD_FOLDER ?= build/
BUILD_FOLDER_MINGW ?= build-mingw/

RUN_FLAGS ?= 
#RUN_FLAGS += --noclip
#RUN_FLAGS ?= --nosound
#RUN_FLAGS += --res 2560 1440
#RUN_FLAGS += --res 1920 1080
#RUN_FLAGS += --res 1680 1050
#RUN_FLAGS += --notargetmode
#RUN_FLAGS += --res 1440 900
RUN_FLAGS += --windowed --sreboog  --nosound --res 2560 1600
RUN_FLAGS += --game valentines_pack

RUN_PATH := $(HOME)/tasks/games/valentine_new

all:
	$(MAKE) -C $(BUILD_FOLDER)

run:
	( cd $(RUN_PATH); $(PWD)/$(BUILD_FOLDER)/wolf3d $(RUN_FLAGS) )

cmake:
	$(RM) -rf $(BUILD_FOLDER)/CMakeCache.txt $(BUILD_FOLDER)/CMakeFiles/
	cmake -S . -B $(BUILD_FOLDER) -DCMAKE_EXPORT_COMPILE_COMMANDS=ON

cmake-mingw:
	$(RM) -rf $(BUILD_FOLDER)/CMakeCache.txt $(BUILD_FOLDER)/CMakeFiles/
	@#cmake -S . -B $(BUILD_FOLDER) -DCMAKE_TOOLCHAIN_FILE=../toolchain-mingw64.cmake -DCMAKE_PREFIX_PATH=/usr/local/lib/cmake/SDL2
	cmake -S . -B $(BUILD_FOLDER) -DCMAKE_TOOLCHAIN_FILE=toolchain-mingw64.cmake -DCMAKE_PREFIX_PATH=/usr/local/lib/cmake/SDL2 -DPNG_LIBRARY=/usr/local/lib/libpng.a -DPNG_PNG_INCLUDE_DIR=/usr/local/include/ -DZLIB_LIBRARY=/usr/local/lib/libz.dll.a -DZLIB_INCLUDE_DIR=/usr/local/include/

linux:
	$(RM) -rf build/CMakeCache.txt build/CMakeFiles/
	mkdir -p build/
	cmake -S . -B build/ -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
	make -C build/

mingw-w64:
	$(RM) -rf $(BUILD_FOLDER_MINGW)/CMakeCache.txt $(BUILD_FOLDER_MINGW)/CMakeFiles/
	mkdir -p $(BUILD_FOLDER_MINGW)/
	cmake -S . -B $(BUILD_FOLDER_MINGW)/ -DCMAKE_TOOLCHAIN_FILE=./toolchain-mingw64.cmake
	make -C $(BUILD_FOLDER_MINGW)/
