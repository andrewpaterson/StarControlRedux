# Linux build of Melee (BaseLib + StandardLib + SupportLib + RasterLib + RenderLib + RasterRenderLib + VulkanLib +
# InputLib + WindowLib + SceneViewLib + X11Lib + WinRefLib + MeleeLib + Melee's sources).
# VulkanLib needs Vulkan's headers to build (the SDK, or libvulkan-dev); it loads libvulkan.so.1 when a scene is shown.
#
# Melee shows its window on the X display; MeleeRef draws it on WinRefLib's reference screen, in memory with
# nothing on any display (see MeleeRef.cpp).
#
# 64-bit only: there is no 32-bit libX11 installed.  Needs libx11-dev and libxext-dev.
#
# From the folder the StarControlRedux repository and CommonLibraries are in:
#
#   cmake -S StarControlRedux/Melee -B build/Melee -DCMAKE_BUILD_TYPE=Release
#   cmake --build build/Melee
#   cd StarControlRedux/Melee/Melee && ../../../build/Melee/Melee
#
# Its arguments are in MeleeApp.h (CMeleeApp): --demo has the computer fly both ships, and --snapshot <file> --exit saves
# a picture of its window and closes it.
#
# Add -DBASELIB_ASAN=ON for AddressSanitizer and LeakSanitizer.
#
# The targets are read from Melee.sln (codaphela_solution): the libraries its GCC-x64 rows build, each one's sources
# from its .vcxproj, so Visual Studio stays the source of truth.  Melee.vcxproj's configurations say which main each
# program has: Melee_Linux.cpp the X11 one's, MeleeRef.cpp the reference screen's (its Reference configuration),
# whose rows build WinRefLib and no X11Lib.

cmake_minimum_required(VERSION 3.24)
project(Melee CXX)


# This repository is beside CommonLibraries.
get_filename_component(MELEE_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/.." ABSOLUTE)
get_filename_component(CODAPHELA_ROOT "${MELEE_ROOT}/.." ABSOLUTE)
set(COMMON_DIR "${CODAPHELA_ROOT}/CommonLibraries/Libraries")

include("${COMMON_DIR}/../CMake/Codaphela.cmake")

find_path(VULKAN_INCLUDE_DIR vulkan/vulkan.h HINTS "$ENV{VULKAN_SDK}/include" REQUIRED)
codaphela_options(ONLY_64 "${COMMON_DIR}" "${MELEE_ROOT}/Libraries" "${VULKAN_INCLUDE_DIR}")

codaphela_solution("${CMAKE_CURRENT_SOURCE_DIR}/Melee.sln"
	PROGRAMS Melee
	REFERENCE Melee=MeleeRef)
