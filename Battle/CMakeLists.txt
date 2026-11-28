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
# The targets are read from Battle.sln (codaphela_solution): the libraries its GCC-x64 rows build, each one's sources
# from its .vcxproj, so Visual Studio stays the source of truth.  Battle.vcxproj's configurations say which main each
# program has: Battle_Linux.cpp the X11 one's, BattleRef.cpp the reference screen's (its Reference configuration),
# whose rows build WinRefLib and no X11Lib.

cmake_minimum_required(VERSION 3.24)
project(Battle CXX)


# This repository is beside CommonLibraries.
get_filename_component(BATTLE_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/.." ABSOLUTE)
get_filename_component(CODAPHELA_ROOT "${BATTLE_ROOT}/.." ABSOLUTE)
set(COMMON_DIR "${CODAPHELA_ROOT}/CommonLibraries/Libraries")

include("${COMMON_DIR}/../CMake/Codaphela.cmake")

find_path(VULKAN_INCLUDE_DIR vulkan/vulkan.h HINTS "$ENV{VULKAN_SDK}/include" REQUIRED)
codaphela_options(ONLY_64 "${COMMON_DIR}" "${BATTLE_ROOT}/Libraries" "${VULKAN_INCLUDE_DIR}")

codaphela_solution("${CMAKE_CURRENT_SOURCE_DIR}/Battle.sln"
	PROGRAMS Battle
	REFERENCE Battle=BattleRef)
