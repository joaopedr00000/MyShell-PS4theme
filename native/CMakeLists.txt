cmake_minimum_required(VERSION 3.16)
if(NOT DEFINED CMAKE_TOOLCHAIN_FILE)
  set(CMAKE_TOOLCHAIN_FILE "$ENV{VITASDK}/share/vita.toolchain.cmake" CACHE PATH "Vita toolchain")
endif()
project(VitaOrbis C)
include("$ENV{VITASDK}/share/vita.cmake" REQUIRED)
set(CMAKE_C_STANDARD 11)
set(VITA_APP_NAME "VitaOrbis")
set(VITA_TITLEID "ORBS00001")
set(VITA_VERSION "00.22")
add_executable(orbis src/main.c)
target_compile_options(orbis PRIVATE -O2 -Wall -Wextra)
target_link_libraries(orbis vita2d freetype png jpeg z m
  SceDisplay_stub SceGxm_stub SceSysmodule_stub SceCtrl_stub
  ScePgf_stub ScePvf_stub SceCommonDialog_stub SceIofilemgr_stub
  SceAppMgr_stub SceTouch_stub ScePower_stub SceRtc_stub
  SceKernelThreadMgr_stub SceNet_stub SceHttp_stub SceSsl_stub SceNpManager_stub SceNpBasic_stub SceAudio_stub SceAvPlayer_stub vorbisfile vorbis ogg m)
find_library(ORBis_SQLITE sqlite3)
find_path(ORBis_SQLITE_INCLUDE sqlite3.h)
if(ORBis_SQLITE AND ORBis_SQLITE_INCLUDE)
  target_compile_definitions(orbis PRIVATE HAVE_SQLITE3=1)
  target_include_directories(orbis PRIVATE ${ORBis_SQLITE_INCLUDE})
  target_link_libraries(orbis ${ORBis_SQLITE})
  message(STATUS "Read-only app.db discovery enabled")
else()
  message(STATUS "SQLite unavailable; filesystem discovery enabled")
endif()
vita_create_self(eboot.bin orbis UNSAFE)
vita_create_vpk(VitaOrbis.vpk ${VITA_TITLEID} eboot.bin
  VERSION ${VITA_VERSION} NAME ${VITA_APP_NAME}
  FILE ${CMAKE_CURRENT_SOURCE_DIR}/assets/catalog.json metadata/catalog.json)
