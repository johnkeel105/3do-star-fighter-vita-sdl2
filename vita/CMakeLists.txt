# Star Fighter - PS Vita build (CMake, VitaSDK).
#
#   export VITASDK=/home/hatch/workspace/vitasdk   (then PATH, separately)
#   cmake -S vita -B build-vita
#   cmake --build build-vita
#
# Produces build-vita/starfighter.vpk (renamed to StarFighter-vita-testN.vpk
# after the audit). The VPK carries the binary + LiveArea only; the game
# data (SF_Resources/, 423 MB) is player-supplied under
# ux0:data/starfighter/SF_Resources/ -- see vita/README.txt in the VPK.
# The LiveArea PNGs under vita/sce_sys/ are generated, not committed:
# run `python3 vita/make_art.py` (needs SF_Resources/Images) before
# configuring, and they are git-ignored.
# Desktop builds use the top-level GNU Makefile, untouched by this file.

cmake_minimum_required(VERSION 3.16)

if(NOT DEFINED CMAKE_TOOLCHAIN_FILE)
  if(DEFINED ENV{VITASDK})
    set(CMAKE_TOOLCHAIN_FILE "$ENV{VITASDK}/share/vita.toolchain.cmake" CACHE PATH "toolchain file")
  else()
    message(FATAL_ERROR "Please define VITASDK to point to your SDK path!")
  endif()
endif()

project(starfighter_vita)
include("${VITASDK}/share/vita.cmake" REQUIRED)

# Release / explicit -O3: the VitaSDK toolchain sets no build type, which
# would silently compile -O0 (guide docs/performance.md).
if(DEFINED VITASDK AND NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

find_package(SDL2 REQUIRED)

set(VITA_APP_NAME "Star Fighter")
set(VITA_TITLEID  "STFI00001")
set(VITA_VERSION  "01.00")

# The port's own required flags (top-level Makefile): unsigned char, wrapping
# signed overflow, no strict aliasing, no FP contraction (the cel engine
# places pixels with float arithmetic; FMA would move pixels and break the
# goldens). Cortex-A9 flags are the toolchain defaults, spelled out so the
# build log records them (guide docs/performance.md).
add_compile_options(-funsigned-char -fwrapv -fno-strict-aliasing
  -ffp-contract=off -Wall -Werror=implicit-function-declaration
  -Wno-unused-function)
if(DEFINED VITASDK)
  add_compile_options(-mcpu=cortex-a9 -mtune=cortex-a9 -mfpu=neon
                      -mfloat-abi=hard)
endif()

# Same sources as the desktop Makefile's wildcard (all of src/*.c except
# the headless platform file plat_null.c). Vita-only code is guarded with
# #ifdef __vita__ inside the shared files, plus src/sf_vita.c.
file(GLOB VITA_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/../src/*.c)
list(REMOVE_ITEM VITA_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/../src/plat_null.c)

add_executable(starfighter ${VITA_SOURCES})
target_include_directories(starfighter PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../src)
target_link_libraries(starfighter SDL2::SDL2 m ScePower_stub)

vita_create_self(starfighter.self starfighter)
vita_create_vpk(starfighter.vpk ${VITA_TITLEID} starfighter.self
  VERSION ${VITA_VERSION}
  NAME ${VITA_APP_NAME}
  FILE sce_sys/icon0.png sce_sys/icon0.png
  FILE sce_sys/pic0.png sce_sys/pic0.png
  FILE sce_sys/livearea/contents/bg.png sce_sys/livearea/contents/bg.png
  FILE sce_sys/livearea/contents/startup.png sce_sys/livearea/contents/startup.png
  FILE sce_sys/livearea/contents/template.xml sce_sys/livearea/contents/template.xml
  FILE README.txt README.txt
)
