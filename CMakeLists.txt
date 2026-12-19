cmake_minimum_required(VERSION 3.13)
project(wiz6 VERSION 0.3 LANGUAGES C)
if(WIN32)
  enable_language(RC)
endif()

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
endif()
option(STATIC_SDL "Put SDL into the program" OFF)
option(SANITIZE "Build with the address and undefined behavior checkers" OFF)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)

# The game, and everything that doesn't depend on the computer it runs on.
set(GAME_SOURCES
  src/game/base.c src/game/cvw1.c src/game/cvw2.c src/game/cvw3.c src/game/dopt.c src/game/event.c
  src/game/exec1.c src/game/exec2.c src/game/init.c src/game/main.c src/game/maze.c
  src/game/mazeview.c src/game/mele.c src/game/msg.c src/game/npc.c src/game/pcmk.c src/game/pops.c
  src/game/shared.c src/game/sound.c src/game/sys.c src/game/tables.c src/game/talk.c src/game/trea.c
  src/game/util.c src/game/vars.c src/game/window.c
  src/port/data.c src/port/files.c src/port/input.c src/port/pictures.c src/port/screen.c
  src/port/sound.c)

# The game was written for a compiler whose char has a sign, and which wraps numbers around.
add_compile_options(-fsigned-char -fwrapv -fno-strict-aliasing -fvisibility=hidden -Wall -Wextra
  -Wno-pointer-sign -Wno-parentheses -Wno-unused-parameter -Wno-unused-but-set-variable
  -Wno-empty-body -Wno-maybe-uninitialized)
if(SANITIZE)
  add_compile_options(-g -O1 -fsanitize=address,undefined -fno-sanitize=alignment)
  add_link_options(-fsanitize=address,undefined)
endif()

# For tests only: plays a file of keys without a window, with the bugs of the original.
if(UNIX)
  add_executable(wiz6-replay ${GAME_SOURCES} src/port/replay.c)
  target_compile_definitions(wiz6-replay PRIVATE ORIGINAL_BUGS)
  if(SANITIZE)
    add_executable(wiz6-replay-fixed ${GAME_SOURCES} src/port/replay.c)
  endif()
endif()

find_package(SDL2 QUIET CONFIG)
if(SDL2_FOUND)
  add_executable(wiz6 WIN32 ${GAME_SOURCES} src/port/sdl.c)
  if(WIN32)
    target_sources(wiz6 PRIVATE packaging/wiz6.rc)
    set_source_files_properties(packaging/wiz6.rc PROPERTIES COMPILE_OPTIONS "-I${CMAKE_SOURCE_DIR}/packaging")
    target_link_options(wiz6 PRIVATE -static-libgcc)
    if(STATIC_SDL)
      target_link_options(wiz6 PRIVATE -static)
    endif()
  endif()
  if(STATIC_SDL AND TARGET SDL2::SDL2-static)
    set(SDL SDL2::SDL2-static)
  else()
    set(SDL SDL2::SDL2)
  endif()
  if(TARGET SDL2::SDL2main)
    target_link_libraries(wiz6 PRIVATE SDL2::SDL2main)
  endif()
  target_link_libraries(wiz6 PRIVATE ${SDL})
  install(TARGETS wiz6 RUNTIME DESTINATION bin)
else()
  message(WARNING "SDL 2 wasn't found: only wiz6-replay, for tests, will be built")
endif()
