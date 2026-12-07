cmake_minimum_required(VERSION 3.28.2)

# Get version
file(READ ${CMAKE_CURRENT_SOURCE_DIR}/props.json PROPS)
string(JSON VER GET ${PROPS} version)

project(RapidMenu
  DESCRIPTION "Utilize configuration files to create runner scripts."
  VERSION ${VER})

set(CMAKE_CXX_STANDARD 26)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# check if build type is set if it isnt set it to release
if(NOT CMAKE_BUILD_TYPE)
  set(DCKMAKE_BUILD_TYPE Release)
endif()

# Add the path to the source files for RapidMenu
file(GLOB_RECURSE RAPID_MENU_SOURCE_FILES "src/*.cpp")

# add compiler flags
set(CMAKE_CXX_FLAGS_DEBUG "-g")
set(CMAKE_CXX_FLAGS_RELEASE "-O2")

# Add the executable target for RapidMenu
add_executable(RapidMenu ${RAPID_MENU_SOURCE_FILES})
install(TARGETS RapidMenu DESTINATION bin)

# Find and link against Lua and sol2
find_package(PkgConfig REQUIRED)
pkg_check_modules(LUAJIT luajit)
if(LUAJIT_FOUND)
  target_include_directories(RapidMenu PRIVATE ${LUAJIT_INCLUDE_DIRS})
  target_link_libraries(RapidMenu PRIVATE ${LUAJIT_LIBRARIES})
else()
  find_package(Lua REQUIRED)
  if(LUA_VERSION_STRING VERSION_GREATER_EQUAL 5.5)
    message(FATAL_ERROR "sol2 supports Lua <= 5.4, found ${LUA_VERSION_STRING}")
  endif()
  target_include_directories(RapidMenu PRIVATE ${LUA_INCLUDE_DIR})
  target_link_libraries(RapidMenu PRIVATE ${LUA_LIBRARIES})
endif()
include(FetchContent)
FetchContent_Declare(sol2
  GIT_REPOSITORY https://github.com/ThePhD/sol2.git
  GIT_TAG        v3.5.0)
FetchContent_MakeAvailable(sol2)
target_link_libraries(RapidMenu PRIVATE sol2::sol2 ${LUA_LIBRARIES})
target_include_directories(RapidMenu PRIVATE ${LUA_INCLUDE_DIR})

# DEBIAN
set(CPACK_DEBIAN_PACKAGE_MAINTAINER "DRAGONTOS")
set(CPACK_DEBIAN_PACKAGE_DEPENDS "liblua5.4-0")
set(CPACK_DEBIAN_PACKAGE_LICENSE "GPLv3")
set(CPACK_DEBIAN_PACKAGE_DESCRIPTION ${DESCRIPTION})
set(CPACK_DEBIAN_PACKAGE_RELEASE_DIST ON)
set(CPACK_GENERATOR DEBIAN)
set(CPACK_PACKAGING_INSTALL_PREFIX "/usr")
# RPM
set(CPACK_PACKAGE_VENDOR "DRAGONTOS")
set(CPACK_RPM_PACKAGE_REQUIRES "lua")
set(CPACK_RPM_PACKAGE_LICENSE "GPLv3")
set(CPACK_RPM_PACKAGE_DESCRIPTION ${DESCRIPTION})
set(CPACK_RPM_FILE_NAME "RPM-DEFAULT")
set(CPACK_RPM_PACKAGE_RELEASE_DIST ON)
set(CPACK_GENERATOR RPM)
set(CPACK_PACKAGING_INSTALL_PREFIX "/usr")
include(CPack)
