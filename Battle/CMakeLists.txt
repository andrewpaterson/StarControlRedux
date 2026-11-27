# Linux build of Battle (BaseLib + StandardLib + SupportLib + RasterLib + RenderLib + RasterRenderLib + VulkanLib +
# InputLib + WindowLib + SceneViewLib + X11Lib + WinRefLib + BattleLib + Battle's sources).
# VulkanLib needs Vulkan's headers to build (the SDK, or libvulkan-dev); it loads libvulkan.so.1 when a scene is shown.
#
# Battle shows its window on the X display; BattleRef draws it on WinRefLib's reference screen, in memory with
# nothing on any display (see BattleRef.cpp).
#
# 64-bit only: there is no 32-bit libX11 installed.  Needs libx11-dev and libxext-dev.
#
# From the folder the StarControlRedux repository and CommonLibraries are in:
#
#   cmake -S StarControlRedux/Battle -B build/Battle -G Ninja -DCMAKE_BUILD_TYPE=Release
#   cmake --build build/Battle
#   cd StarControlRedux/Battle/Battle && ../../../build/Battle/Battle
#
# Add -DBASELIB_ASAN=ON for AddressSanitizer and LeakSanitizer.
#
# Source lists are read from the .vcxproj files so Visual Studio stays the source of truth.  Of Battle.vcxproj's
# sources Battle_Windows.cpp (WinMain) is Windows only; Battle_Linux.cpp is the X11 main and BattleRef.cpp the
# reference screen's.

cmake_minimum_required(VERSION 3.19)
project(Battle CXX)


# This repository is beside CommonLibraries.
get_filename_component(BATTLE_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/.." ABSOLUTE)
get_filename_component(CODAPHELA_ROOT "${BATTLE_ROOT}/.." ABSOLUTE)
set(COMMON_DIR "${CODAPHELA_ROOT}/CommonLibraries/Libraries")
set(BASELIB_DIR "${COMMON_DIR}/BaseLib")
set(STANDARDLIB_DIR "${COMMON_DIR}/StandardLib")
set(SUPPORTLIB_DIR "${COMMON_DIR}/SupportLib")
set(RASTERLIB_DIR "${COMMON_DIR}/RasterLib")
set(RENDERLIB_DIR "${COMMON_DIR}/RenderLib")
set(RASTERRENDERLIB_DIR "${COMMON_DIR}/RasterRenderLib")
set(VULKANLIB_DIR "${COMMON_DIR}/VulkanLib")
set(INPUTLIB_DIR "${COMMON_DIR}/InputLib")
set(WINDOWLIB_DIR "${COMMON_DIR}/WindowLib")
set(X11LIB_DIR "${COMMON_DIR}/X11Lib")
set(SCENEVIEWLIB_DIR "${COMMON_DIR}/SceneViewLib")
set(WINREFLIB_DIR "${COMMON_DIR}/WinRefLib")
set(BATTLELIB_DIR "${BATTLE_ROOT}/Libraries/BattleLib")
set(BATTLE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/Battle")

include("${COMMON_DIR}/../CMake/Codaphela.cmake")


vcxproj_sources(BASELIB_SOURCES "${BASELIB_DIR}/BaseLib.vcxproj")
vcxproj_sources(STANDARDLIB_SOURCES "${STANDARDLIB_DIR}/StandardLib.vcxproj")
vcxproj_sources(SUPPORTLIB_SOURCES "${SUPPORTLIB_DIR}/SupportLib.vcxproj")
vcxproj_sources(RASTERLIB_SOURCES "${RASTERLIB_DIR}/RasterLib.vcxproj")
vcxproj_sources(RENDERLIB_SOURCES "${RENDERLIB_DIR}/RenderLib.vcxproj")
vcxproj_sources(RASTERRENDERLIB_SOURCES "${RASTERRENDERLIB_DIR}/RasterRenderLib.vcxproj")
vcxproj_sources(VULKANLIB_SOURCES "${VULKANLIB_DIR}/VulkanLib.vcxproj")
vcxproj_sources(INPUTLIB_SOURCES "${INPUTLIB_DIR}/InputLib.vcxproj")
vcxproj_sources(WINDOWLIB_SOURCES "${WINDOWLIB_DIR}/WindowLib.vcxproj")
vcxproj_sources(X11LIB_SOURCES "${X11LIB_DIR}/X11Lib.vcxproj")
vcxproj_sources(SCENEVIEWLIB_SOURCES "${SCENEVIEWLIB_DIR}/SceneViewLib.vcxproj")
vcxproj_sources(WINREFLIB_SOURCES "${WINREFLIB_DIR}/WinRefLib.vcxproj")
vcxproj_sources(BATTLELIB_SOURCES "${BATTLELIB_DIR}/BattleLib.vcxproj")
vcxproj_sources(BATTLE_SOURCES "${BATTLE_DIR}/Battle.vcxproj" EXCLUDE "Battle_Windows.cpp" "Battle_Linux.cpp")


codaphela_options(ONLY_64 "${COMMON_DIR}" "${BATTLE_ROOT}/Libraries")


# CMutex uses pthreads on Linux.
find_package(Threads REQUIRED)
find_package(X11 REQUIRED)

add_library(BaseLib STATIC ${BASELIB_SOURCES})
target_link_libraries(BaseLib PUBLIC baselib_options Threads::Threads)

add_library(StandardLib STATIC ${STANDARDLIB_SOURCES})
target_link_libraries(StandardLib PUBLIC BaseLib)

add_library(SupportLib STATIC ${SUPPORTLIB_SOURCES})
target_link_libraries(SupportLib PUBLIC StandardLib BaseLib)

add_library(RasterLib STATIC ${RASTERLIB_SOURCES})
target_link_libraries(RasterLib PUBLIC StandardLib BaseLib)

add_library(RenderLib STATIC ${RENDERLIB_SOURCES})
target_link_libraries(RenderLib PUBLIC SupportLib StandardLib BaseLib)

add_library(RasterRenderLib STATIC ${RASTERRENDERLIB_SOURCES})
target_link_libraries(RasterRenderLib PUBLIC RenderLib RasterLib SupportLib StandardLib BaseLib)


# Only Vulkan's headers (the SDK or libvulkan-dev): VulkanLib finds its functions in libvulkan.so.1 while it runs.
find_path(VULKAN_INCLUDE_DIR vulkan/vulkan.h HINTS "$ENV{VULKAN_SDK}/include" REQUIRED)
add_library(VulkanLib STATIC ${VULKANLIB_SOURCES})
target_include_directories(VulkanLib PUBLIC "${VULKAN_INCLUDE_DIR}")
target_link_libraries(VulkanLib PUBLIC RenderLib SupportLib StandardLib BaseLib)

add_library(InputLib STATIC ${INPUTLIB_SOURCES})
target_link_libraries(InputLib PUBLIC StandardLib BaseLib)

add_library(WindowLib STATIC ${WINDOWLIB_SOURCES})
target_link_libraries(WindowLib PUBLIC InputLib SupportLib StandardLib BaseLib)

add_library(X11Lib STATIC ${X11LIB_SOURCES})
target_link_libraries(X11Lib PUBLIC WindowLib InputLib SupportLib StandardLib BaseLib X11::X11 X11::Xext)

add_library(SceneViewLib STATIC ${SCENEVIEWLIB_SOURCES})
target_link_libraries(SceneViewLib PUBLIC WindowLib InputLib VulkanLib RasterRenderLib RenderLib RasterLib SupportLib StandardLib BaseLib)

add_library(WinRefLib STATIC ${WINREFLIB_SOURCES})
target_link_libraries(WinRefLib PUBLIC WindowLib InputLib SupportLib StandardLib BaseLib)

add_library(BattleLib STATIC ${BATTLELIB_SOURCES})
target_link_libraries(BattleLib PUBLIC SceneViewLib WindowLib InputLib VulkanLib RasterRenderLib RenderLib RasterLib SupportLib StandardLib BaseLib)

# Everything but a main.
add_library(BattleApp STATIC ${BATTLE_SOURCES})
target_include_directories(BattleApp PUBLIC "${BATTLE_DIR}")
target_link_libraries(BattleApp PUBLIC BattleLib SceneViewLib WindowLib InputLib VulkanLib RasterRenderLib RenderLib RasterLib SupportLib StandardLib BaseLib)

add_executable(Battle "${BATTLE_DIR}/Battle_Linux.cpp")
target_link_libraries(Battle PRIVATE BattleApp X11Lib)

add_executable(BattleRef "${BATTLE_DIR}/BattleRef.cpp")
target_link_libraries(BattleRef PRIVATE BattleApp WinRefLib)
