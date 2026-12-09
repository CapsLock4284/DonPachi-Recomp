# Name:        CMakeLists.txt
# Description: the build of DonPachi's port: the board's runtime, the decompiled program (src/), the headless
#              checks and, with SDL2, the game in a window
# Version:     0.1.0 (draft)
# Created:     09-11-2026
#
# Modelled on tmntarcade-decomp's CMakeLists.txt (BSD-3-Clause, Sebastian Toyos).
#
#   cmake -S . -B build/msvc                          (Windows)
#   cmake --build build/msvc --config Release
#   cmake -S . -B build/linux -DCMAKE_BUILD_TYPE=Release     (Linux)
#   cmake --build build/linux -j
#
# The executables go to build/bin (Windows) or build/bin-linux (Linux, so both can be built in one folder):
# donpachi_headless (no window), and donpachi (a window, with SDL2: on Windows its development package,
# SDL2-devel-2.x.x-VC.zip, unpacked in build/downloads/sdl2; on Linux the system's, e.g. libsdl2-dev). Both read
# the player's own ROM set, MAME's donpachi.zip (--rom PATH, default rom: the folder holding it).
cmake_minimum_required(VERSION 3.20)
# The version: the one place it is set (the main menu shows it; tools/make_release.ps1 names the package from it)
project(donpachi VERSION 0.19.1 LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

if(WIN32)
	set(DONPACHI_BIN_DEFAULT ${CMAKE_SOURCE_DIR}/build/bin)
else()
	string(TOLOWER "${CMAKE_SYSTEM_NAME}" DONPACHI_SYSTEM)
	set(DONPACHI_BIN_DEFAULT ${CMAKE_SOURCE_DIR}/build/bin-${DONPACHI_SYSTEM})
endif()
set(DONPACHI_BIN_DIR ${DONPACHI_BIN_DEFAULT} CACHE PATH "Where the executables go")
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
	set(CMAKE_BUILD_TYPE Release)    # (a single-configuration build, as on Linux: optimised unless asked otherwise)
endif()
foreach(config IN ITEMS "" _DEBUG _RELEASE _RELWITHDEBINFO _MINSIZEREL)
	set(CMAKE_RUNTIME_OUTPUT_DIRECTORY${config} ${DONPACHI_BIN_DIR})
endforeach()

if(MSVC)
	# the C runtime built into the executables: a player needs no Visual C++ Redistributable installed
	set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
	add_compile_options(/W3 /utf-8)
	add_compile_definitions(_CRT_SECURE_NO_WARNINGS)
endif()

# The board: its memory map, the EEPROM, the picture, the sound, the ROM set's reader
add_library(donpachi_runtime STATIC
	runtime/src/machine.c
	runtime/src/video.c
	runtime/src/rom_set.c
	runtime/src/inflate.c
	runtime/src/cheats.c
	runtime/src/sound.c
	runtime/src/free_play.c
	runtime/src/boards/donpachi.c    # (the SDK's description of the board: its bus, ROM set, picture, sound)
)
target_include_directories(donpachi_runtime PUBLIC runtime/include PRIVATE runtime/src)
if(NOT MSVC)
	target_link_libraries(donpachi_runtime PUBLIC m)    # (sound.c: pow, floor, lrint)
endif()

# The game: the decompiled 68000 program (tools/decompile.py writes src/) on its runtime (game_program.c: the
# frames, the interrupt, the program's data and tables from the ROM set; tasks.c: the program's own stack)
set(DONPACHI_DECOMPILED_DIR ${CMAKE_SOURCE_DIR}/src CACHE PATH "The game's C (tools/decompile.py)")
file(GLOB DONPACHI_DECOMPILED CONFIGURE_DEPENDS ${DONPACHI_DECOMPILED_DIR}/*.c ${DONPACHI_DECOMPILED_DIR}/*/*.c)
if(NOT DONPACHI_DECOMPILED)
	message(FATAL_ERROR "No decompiled program in ${DONPACHI_DECOMPILED_DIR}: run python tools/decompile.py first")
endif()
add_library(donpachi_game STATIC runtime/src/game_program.c runtime/src/tasks.c ${DONPACHI_DECOMPILED})
target_include_directories(donpachi_game PUBLIC runtime/include ${DONPACHI_DECOMPILED_DIR})
target_link_libraries(donpachi_game PUBLIC donpachi_runtime)
if(MSVC)
	# (one source file of 2.4 MB; the decompiler's casts between widths)
	target_compile_options(donpachi_game PRIVATE /bigobj /wd4244 /wd4146 /wd4018 /wd4554)
else()
	target_compile_options(donpachi_game PRIVATE -fno-strict-aliasing)
endif()

# The Japanese program (python tools/decompile.py --set japan writes src_jpn/): in the game beside the US one when it
# is there, its names as jpn_NAME (src_jpn/jpn_names.h, included before each of its files) and its own headers; the
# runtime runs the one the ROM set loaded has (runtime/src/game_program.c, DONPACHI_JAPAN_PROGRAM)
set(DONPACHI_JAPAN_DIR ${CMAKE_SOURCE_DIR}/src_jpn CACHE PATH
	"The Japanese program's C (tools/decompile.py --set japan)")
file(GLOB DONPACHI_JAPAN_C CONFIGURE_DEPENDS ${DONPACHI_JAPAN_DIR}/*.c ${DONPACHI_JAPAN_DIR}/*/*.c)
if(DONPACHI_JAPAN_C AND EXISTS ${DONPACHI_JAPAN_DIR}/jpn_names.h)
	add_library(donpachi_game_jpn STATIC ${DONPACHI_JAPAN_C})
	target_include_directories(donpachi_game_jpn PRIVATE ${DONPACHI_JAPAN_DIR} runtime/include)
	if(MSVC)
		target_compile_options(donpachi_game_jpn PRIVATE "/FI${DONPACHI_JAPAN_DIR}/jpn_names.h" /bigobj /wd4244 /wd4146
			/wd4018 /wd4554)
	else()
		target_compile_options(donpachi_game_jpn PRIVATE -include ${DONPACHI_JAPAN_DIR}/jpn_names.h -fno-strict-aliasing)
	endif()
	target_compile_definitions(donpachi_game PUBLIC DONPACHI_JAPAN_PROGRAM)
	# (each calls the other: the runtime starts the program, the program calls the runtime's frame and bus)
	target_link_libraries(donpachi_game PUBLIC donpachi_game_jpn)
	target_link_libraries(donpachi_game_jpn INTERFACE donpachi_game)
	message(STATUS "The Japanese program (${DONPACHI_JAPAN_DIR}) is in the game")
else()
	message(STATUS "No Japanese program in ${DONPACHI_JAPAN_DIR} (python tools/decompile.py --set japan): "
		"the US one alone")
endif()

add_executable(donpachi_headless ports/headless/main.c)
target_link_libraries(donpachi_headless PRIVATE donpachi_game)

# The game in a window (ports/sdl2): SDL2 from the system, or on Windows the development package unpacked in
# build/downloads/sdl2, its library copied beside the executable
set(DONPACHI_SDL2_UNPACKED "")
if(WIN32)
	file(GLOB DONPACHI_SDL2_UNPACKED ${CMAKE_SOURCE_DIR}/build/downloads/sdl2/SDL2-*/cmake)
endif()
find_package(SDL2 CONFIG QUIET HINTS ${DONPACHI_SDL2_UNPACKED})
if(SDL2_FOUND)
	set(DONPACHI_SDL2 SDL2::SDL2)
	if(TARGET SDL2::SDL2main)
		list(APPEND DONPACHI_SDL2 SDL2::SDL2main)
	endif()
elseif(NOT WIN32)
	find_package(PkgConfig QUIET)    # (a system with SDL2's pkg-config file but no CMake one)
	if(PKG_CONFIG_FOUND)
		pkg_check_modules(SDL2 QUIET IMPORTED_TARGET sdl2)
		if(SDL2_FOUND)
			set(DONPACHI_SDL2 PkgConfig::SDL2)
		endif()
	endif()
endif()
if(SDL2_FOUND)
	# (the SDK's port kit, runtime/port: what every game's port shares, as it is; its paths.c takes the game's
	# names from CAVE_PORT_FOLDER and CAVE_PORT_STEM)
	set(CAVE_PORT_KIT runtime/port/paths.c runtime/port/updater.c runtime/port/crt.c runtime/port/scaler.c
		runtime/port/layer_filter.c runtime/port/file_save.c runtime/port/gadget_canvas.c runtime/port/cd_audio.c
		runtime/port/hq_music.c runtime/port/flac_write.c runtime/port/music_extract.c)
	# (libchdr, BSD-3-Clause, in the port kit: the player's .chd for the home versions' music, cd_audio.c; FLAC
	# through its dr_flac; its own lzma, miniz and zstd, built as it builds them)
	set(CHDR_WANT_TESTS OFF CACHE BOOL "" FORCE)
	add_subdirectory(runtime/port/third_party/libchdr EXCLUDE_FROM_ALL)
	add_executable(donpachi WIN32 ports/sdl2/main.c ports/sdl2/settings.c ports/sdl2/pads.c ports/sdl2/menu.c ports/sdl2/hitbox.c
		ports/sdl2/widgets.c ports/sdl2/hiscore.c ports/sdl2/training.c ports/sdl2/rom_drop.c
		ports/sdl2/achievements.c ports/sdl2/ui_sound.c ports/sdl2/stats.c ports/sdl2/replay.c
		ports/sdl2/own_cheats.c ports/sdl2/autobomb.c ports/sdl2/crash_log.c ports/sdl2/ai_player.c
		ports/sdl2/fast_timing.c ports/sdl2/playtest.c ports/sdl2/gadgets.c ports/sdl2/hq_songs.c ${CAVE_PORT_KIT})
	target_include_directories(donpachi PRIVATE runtime/port)
	target_link_libraries(donpachi PRIVATE donpachi_game ${DONPACHI_SDL2} chdr-static)
	target_compile_definitions(donpachi PRIVATE DONPACHI_VERSION="${PROJECT_VERSION}" CAVE_PORT_FOLDER="DonPachi"
		CAVE_PORT_STEM="donpachi")
	add_custom_command(TARGET donpachi POST_BUILD    # (the gamepads' layouts beside the program: pads.h)
		COMMAND ${CMAKE_COMMAND} -E copy_if_different ${CMAKE_SOURCE_DIR}/ports/sdl2/release/gamecontrollerdb.txt
			$<TARGET_FILE_DIR:donpachi>)
	if(WIN32)
		target_sources(donpachi PRIVATE ports/sdl2/icon/donpachi.rc)    # (the .exe's icon)
		target_link_libraries(donpachi PRIVATE winhttp)    # (updater.c: the newest release looked up and downloaded)
		add_custom_command(TARGET donpachi POST_BUILD
			COMMAND ${CMAKE_COMMAND} -E copy_if_different $<TARGET_FILE:SDL2::SDL2> $<TARGET_FILE_DIR:donpachi>)
	elseif(UNIX AND NOT APPLE)
		# SDL2 is the system's (tools/make_release.sh: a distribution's libSDL2 needs many of its other libraries,
		# so it isn't carried); one put beside the program is used first
		set_target_properties(donpachi PROPERTIES BUILD_RPATH "\$ORIGIN" INSTALL_RPATH "\$ORIGIN")
	endif()
else()
	message(STATUS "No SDL2: the window port (donpachi) is not built")
endif()

# The reference (tools/cref): the original program on MAME's 68000 core (tools/core/konami/reference/mame,
# MAME 0.289's, BSD-3-Clause), against the same board model, a frame at a time; tools/cref/compare.py compares its
# --hashes and --dump files with the headless port's. On with -DDONPACHI_REFERENCE=ON (Python writes the core's
# handlers from m68000.lst, as MAME's build does)
option(DONPACHI_REFERENCE "Build tools/cref, the original program on MAME's 68000" OFF)
if(DONPACHI_REFERENCE)
	enable_language(CXX)
	find_package(Python3 REQUIRED COMPONENTS Interpreter)
	set(DONPACHI_MAME68K ${CMAKE_SOURCE_DIR}/tools/core/konami/reference)
	set(DONPACHI_M68000 ${DONPACHI_MAME68K}/mame/m68000)
	set(DONPACHI_M68000_GENERATED ${CMAKE_BINARY_DIR}/generated/cpu/m68000)
	set(DONPACHI_M68000_OUTPUTS "")
	foreach(part header:m68000-head.h decode:m68000-decode.cpp sdf:m68000-sdf.cpp sdp:m68000-sdp.cpp)
		string(REPLACE ":" ";" part "${part}")
		list(GET part 0 mode)
		list(GET part 1 file)
		add_custom_command(OUTPUT ${DONPACHI_M68000_GENERATED}/${file}
			COMMAND ${CMAKE_COMMAND} -E make_directory ${DONPACHI_M68000_GENERATED}
			COMMAND Python3::Interpreter ${DONPACHI_M68000}/m68000gen.py ${mode} ${DONPACHI_M68000}/m68000.lst
				${DONPACHI_M68000_GENERATED}/${file}
			DEPENDS ${DONPACHI_M68000}/m68000gen.py ${DONPACHI_M68000}/m68000.lst
			VERBATIM)
		list(APPEND DONPACHI_M68000_OUTPUTS ${DONPACHI_M68000_GENERATED}/${file})
	endforeach()
	add_executable(cref
		tools/cref/cref.cpp
		${DONPACHI_M68000}/m68000.cpp
		${DONPACHI_M68000}/m68kdasm.cpp
		${DONPACHI_MAME68K}/m68000_spaces.cpp
		${DONPACHI_M68000_OUTPUTS})
	target_include_directories(cref PRIVATE ${DONPACHI_MAME68K}/stub ${DONPACHI_M68000} ${DONPACHI_M68000_GENERATED})
	target_compile_features(cref PRIVATE cxx_std_20)
	target_link_libraries(cref PRIVATE donpachi_runtime)
	if(MSVC)
		target_compile_options(cref PRIVATE /bigobj /wd4244 /wd4267 /wd4100 /wd4146 /wd4127)
	endif()
	# cref_timed: the original at the board's own timing (the VBLANK every frame's worth of 68000 cycles): the
	# arcade's slowdown, measured
	add_executable(cref_timed
		tools/cref/cref_timed.cpp
		${DONPACHI_M68000}/m68000.cpp
		${DONPACHI_M68000}/m68kdasm.cpp
		${DONPACHI_MAME68K}/m68000_spaces.cpp
		${DONPACHI_M68000_OUTPUTS})
	target_include_directories(cref_timed PRIVATE ${DONPACHI_MAME68K}/stub ${DONPACHI_M68000} ${DONPACHI_M68000_GENERATED})
	target_compile_features(cref_timed PRIVATE cxx_std_20)
	target_link_libraries(cref_timed PRIVATE donpachi_runtime)
	if(MSVC)
		target_compile_options(cref_timed PRIVATE /bigobj /wd4244 /wd4267 /wd4100 /wd4146 /wd4127)
	endif()
endif()
