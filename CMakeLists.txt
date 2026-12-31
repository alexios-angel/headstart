cmake_minimum_required(VERSION 3.16...4.3)
project(
  headstart
  VERSION 0.1.0
  DESCRIPTION "A standard library for C++17 and later that needs nothing below it"
  HOMEPAGE_URL "https://github.com/alexios-angel/headstart"
  LANGUAGES CXX)

if(CMAKE_SOURCE_DIR STREQUAL PROJECT_SOURCE_DIR)
  set(HEADSTART_IS_TOP ON)
else()
  set(HEADSTART_IS_TOP OFF)
endif()
option(HEADSTART_BUILD_TESTS "Build the tests, which ctest runs" ${HEADSTART_IS_TOP})
option(HEADSTART_STRICT "Treat warnings as errors, for work on Headstart itself" OFF)

include(CMakePackageConfigHelpers)
include(GNUInstallDirs)

# It has only headers, so there is nothing to build.
add_library(headstart INTERFACE)
add_library(headstart::headstart ALIAS headstart)
target_compile_features(headstart INTERFACE cxx_std_17)
target_include_directories(headstart INTERFACE $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include>
                                               $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>)

if(HEADSTART_BUILD_TESTS)
  enable_testing()
  add_subdirectory(tests)
endif()

# What find_package(headstart) and pkg-config read. Before 1.0 each second number
# may change what a program sees.
set(HEADSTART_CMAKE_DIR ${CMAKE_INSTALL_LIBDIR}/cmake/headstart)
write_basic_package_version_file(headstart-config-version.cmake COMPATIBILITY SameMinorVersion
                                 ARCH_INDEPENDENT)
install(TARGETS headstart EXPORT headstart-config)
install(EXPORT headstart-config NAMESPACE headstart:: DESTINATION ${HEADSTART_CMAKE_DIR})
install(FILES ${PROJECT_BINARY_DIR}/headstart-config-version.cmake DESTINATION ${HEADSTART_CMAKE_DIR})
install(DIRECTORY include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR} FILES_MATCHING PATTERN *.hpp)
install(FILES LICENSE NOTICE DESTINATION ${CMAKE_INSTALL_DOCDIR})
configure_file(cmake/headstart.pc.in headstart.pc @ONLY)
install(FILES ${PROJECT_BINARY_DIR}/headstart.pc DESTINATION ${CMAKE_INSTALL_DATADIR}/pkgconfig)

# cpack -G DEB, RPM, TGZ or ZIP makes a package from a build folder. It has only
# text in it, which is the same for every system and processor.
if(HEADSTART_IS_TOP)
  set(CPACK_PACKAGE_FILE_NAME ${PROJECT_NAME}-${PROJECT_VERSION})
  set(CPACK_PACKAGE_CONTACT "${PROJECT_HOMEPAGE_URL}/issues")
  set(CPACK_DEBIAN_PACKAGE_NAME libheadstart-dev)
  set(CPACK_DEBIAN_PACKAGE_ARCHITECTURE all)
  set(CPACK_DEBIAN_FILE_NAME DEB-DEFAULT)
  set(CPACK_RPM_PACKAGE_NAME libheadstart-devel)
  set(CPACK_RPM_PACKAGE_ARCHITECTURE noarch)
  include(CPack)
endif()
