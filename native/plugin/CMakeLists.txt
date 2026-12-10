add_executable(orbisboot main.c)
set_target_properties(orbisboot PROPERTIES LINK_FLAGS "-nostartfiles -Wl,-e,module_start")
target_link_libraries(orbisboot SceLibKernel_stub SceKernelThreadMgr_stub SceAppMgr_stub SceIofilemgr_stub SceCtrl_stub SceTouch_stub)
vita_create_self(VitaOrbisBoot.suprx orbisboot CONFIG ${CMAKE_CURRENT_SOURCE_DIR}/exports.yml)
