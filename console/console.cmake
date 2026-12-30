# Copyright (c) 2026 Mikołaj Mikołajczyk
# SPDX-License-Identifier: MIT
#
# Everything a console needs from OpenGothic's build, added from outside: CMake includes this file at the game's
# project() call, through CMAKE_PROJECT_OpenGothic_INCLUDE. The game's own CMake files are upstream's.
orbsdk_verify()

# The engine links "vulkan"; there is no loader, so that name is the driver with its entry points (doc-12).
add_subdirectory("${ORBSDK_ROOT}/runtime/vkloader" ps4-vkloader)
add_library(vulkan ALIAS ps4-vkloader)

# The engine takes windows, input and the Vulkan surface from Tempest's Platforms/SDL2.
set(TEMPEST_EXTERNAL_PLATFORM ON CACHE INTERNAL "")

# OpenAL plays through SDL2 and looks for nothing else.
set(ALSOFT_BACKEND_SDL2 ON CACHE INTERNAL "")
set(ALSOFT_REQUIRE_SDL2 ON CACHE INTERNAL "")
set(ALSOFT_BACKEND_WAVE OFF CACHE INTERNAL "")
set(ALSOFT_BACKEND_OSS OFF CACHE INTERNAL "")
set(ALSOFT_DLOPEN OFF CACHE INTERNAL "")

# The PlayStation 4 reads a mapped file whole, so the archives are read on demand.
set(ZK_ENABLE_LAZY_VFS ON CACHE INTERNAL "")
set(ZK_BUILD_TESTS OFF CACHE INTERNAL "")

set(OG_TITLE_ID "TMPS10025" CACHE STRING "Title id of the PlayStation 4 package")
set(OG_TITLE "OpenGothic slim" CACHE STRING "Title of the PlayStation 4 package")

# Windows, input and sound. Found here so that the engine's and OpenAL's directories and the final link all see it.
set(SDL2_ORBIS_NO_GL_STACK ON)
find_package(SDL2 CONFIG REQUIRED)

# The game builds with -Werror, and CMake's Threads package adds a -pthread that the consoles' clang has no use for.
add_link_options(-Wno-unused-command-line-argument)

set(OG_CONSOLE_DIR "${CMAKE_CURRENT_LIST_DIR}")
function(og_console_package)
  target_sources(Gothic2Notr PRIVATE "${OG_CONSOLE_DIR}/launch.cpp" "${OG_CONSOLE_DIR}/../lib/Tempest/Platforms/SDL2/platform.cpp"
    "${OG_CONSOLE_DIR}/pad.cpp")
  target_compile_definitions(Gothic2Notr PRIVATE SDL_MAIN_HANDLED)
  target_link_libraries(Gothic2Notr PRIVATE SDL2::SDL2)
  # The PlayStation 5's sysroot does not have liborbis's headers yet.
  target_include_directories(Gothic2Notr PRIVATE "${ORBSDK_ROOT}/runtime/liborbis/include")
  target_link_options(Gothic2Notr PRIVATE -Wl,--wrap=main)
  set_target_properties(Gothic2Notr PROPERTIES SUFFIX ".elf")
  orbis_create_eboot(Gothic2Notr)
  if(PS4)
    orbis_create_pkg(Gothic2Notr TITLE_ID "${OG_TITLE_ID}" TITLE "${OG_TITLE}" CONTENT_LABEL TEMPESTOPENGOTHI
      ICON "${OG_CONSOLE_DIR}/icon0.png")
  endif()
endfunction()
cmake_language(DEFER CALL og_console_package)
