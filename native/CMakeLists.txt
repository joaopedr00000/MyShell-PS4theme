cmake_minimum_required(VERSION 3.16)
if(NOT DEFINED CMAKE_TOOLCHAIN_FILE)
  set(CMAKE_TOOLCHAIN_FILE "$ENV{VITASDK}/share/vita.toolchain.cmake" CACHE PATH "Vita toolchain")
endif()
project(VitaOrbis C)
include("$ENV{VITASDK}/share/vita.cmake" REQUIRED)
set(CMAKE_C_STANDARD 11)
set(VITA_APP_NAME "VitaOrbis")
set(VITA_TITLEID "ORBS00001")
set(VITA_VERSION "00.30")
add_executable(orbis src/main.c src/local_mp4.c)
target_compile_options(orbis PRIVATE -O2 -Wall -Wextra)
# Reserve space for SCE metadata at the end of the text segment.
target_link_options(orbis PRIVATE -Wl,--defsym=__sce_headroom=0x4000)
target_link_libraries(orbis vita2d freetype png jpeg z m
  SceDisplay_stub SceGxm_stub SceSysmodule_stub SceCtrl_stub
  ScePgf_stub ScePvf_stub SceCommonDialog_stub SceIme_stub SceIofilemgr_stub
  SceAppMgr_stub SceTouch_stub ScePower_stub SceRtc_stub
  SceKernelThreadMgr_stub SceNet_stub SceHttp_stub SceSsl_stub SceNpManager_stub SceNpBasic_stub SceRegistryMgr_stub SceAudio_stub SceCamera_stub SceAvPlayer_stub SceVideodec_stub SceAudiodec_stub SceSqlite_stub vorbisfile vorbis ogg m)
option(ORBIS_VALCOVER "Experimental external ValCover support" OFF)
set(ORBIS_VALCOVER_STUB "" CACHE FILEPATH "Verified ValCover weak import library")
add_subdirectory(plugin)
if(ORBIS_VALCOVER)
  if(NOT EXISTS "${ORBIS_VALCOVER_STUB}")
    message(FATAL_ERROR "ValCover weak stub is required")
  endif()
  foreach(t orbis orbisboot)
    target_compile_definitions(${t} PRIVATE ORBIS_VALCOVER=1)
    target_link_libraries(${t} SceVshBridge_stub "${ORBIS_VALCOVER_STUB}")
  endforeach()
endif()
vita_create_self(eboot.bin orbis UNSAFE)
vita_create_vpk(VitaOrbis.vpk ${VITA_TITLEID} eboot.bin
  VERSION ${VITA_VERSION} NAME ${VITA_APP_NAME}
  FILE ${CMAKE_CURRENT_SOURCE_DIR}/assets/catalog.json metadata/catalog.json
  FILE ${CMAKE_CURRENT_BINARY_DIR}/plugin/VitaOrbisBoot.suprx plugins/VitaOrbisBoot.suprx)
