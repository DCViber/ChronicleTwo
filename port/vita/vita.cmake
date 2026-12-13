# The PS Vita build of Dark Chronicle, included by port/CMakeLists.txt with VitaSDK's toolchain
# ($VITASDK/share/vita.toolchain.cmake). Kazarov's cmake/KazarovVita.cmake supplies the shared Vita platform layer
# (entry point, arena memory, thread contexts, data archive); this file names the game and supplies its renderer.
# Build with port/vita/build.sh.

set(KZ_VITA_APPLICATION_NAME "Dark Chronicle")
set(KZ_VITA_TITLEID "DCHR20001")
set(KZ_VITA_ROOT "ux0:data/chronicletwo")
set(KZ_VITA_DATA_INSTRUCTIONS "Copy data.zip, data.json, scripts/, glyphs/ and fonts/ into ux0:data/chronicletwo.")
include(${KZ_ROOT}/cmake/KazarovVita.cmake)

set(CT_VITA_DIR ${CMAKE_CURRENT_LIST_DIR})
# The tests and the PC-only pieces are not built for the Vita.
set(CT_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(CT_LTO off CACHE STRING "" FORCE)
set(CT_SYMBOLS embedded CACHE STRING "" FORCE)

# CT_VITA_RENDERER: null draws nothing (the first bring-up: the game boots and runs its logic); vgl is the
# vitaGL renderer.
set(CT_VITA_RENDERER null CACHE STRING "The Vita renderer: null or vgl")
set_property(CACHE CT_VITA_RENDERER PROPERTY STRINGS null vgl)

function(ct_vita_host target)
    target_sources(${target} PRIVATE ${CT_VITA_DIR}/src/gfx_${CT_VITA_RENDERER}.cpp)
endfunction()

# Sources that use the game's headers (ct_port's include paths).
function(ct_vita_port target)
    target_sources(${target} PRIVATE ${CT_VITA_DIR}/src/exit_hook.cpp)
endfunction()

# CT_VITA_VITAGL: vitaGL built from source (port/vita/README.md); VitaSDK's packaged one lacks
# vglSetupRenderTargetScenesNum and vglSetFramebufferStoreLoadMode.
set(CT_VITA_VITAGL "${CMAKE_SOURCE_DIR}/external/vitaGL/libvitaGL.a" CACHE FILEPATH "vitaGL library for the vgl renderer")

function(ct_vita_vpk target)
    if(CT_VITA_RENDERER STREQUAL "vgl")
        target_link_libraries(${target} PRIVATE ${CT_VITA_VITAGL} vitashark SceShaccCgExt mathneon taihen_stub
            SceShaccCg_stub SceGxm_stub SceDisplay_stub SceKernelDmacMgr_stub SceAppMgr_stub)
    endif()
    kz_vita_vpk(${target} NAME "${KZ_VITA_APPLICATION_NAME}" TITLEID ${KZ_VITA_TITLEID} VERSION 00.01
        OUTPUT darkchronicle.vpk)
endfunction()
