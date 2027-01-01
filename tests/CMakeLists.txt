# Each folder tests/CHAPTER/AREA is one program, test-AREA. One of the first
# lines of a file may be
#
#   // needs: c++20           It is left out when an older C++ is chosen.
#   // needs: googlemock      It is left out without GoogleTest.
#   // refused: some words    It must not compile, and these words say why.
#
# Each file in its folder `alone` is a program without a C library, and each one
# in `shared` a shared library that hides its names, for the area's program.
cmake_minimum_required(VERSION 3.24...4.3)

option(HEADSTART_GOOGLETEST "Test with GoogleTest. OFF is for compilers that are too old for it" ON)
set(CMAKE_CXX_SCAN_FOR_MODULES OFF) # which takes as long as building small tests
set(CMAKE_CXX_EXTENSIONS OFF)
if(NOT CMAKE_CXX_STANDARD)
  set(CMAKE_CXX_STANDARD 20)
endif()

# set_warnings(TARGET): what no header may cause.
function(set_warnings name)
  target_compile_definitions(${name} PRIVATE HEADSTART_WARNINGS=1)
  if(MSVC)
    target_compile_options(${name} PRIVATE /utf-8 /W4 $<$<BOOL:${HEADSTART_STRICT}>:/WX>)
  else()
    target_compile_options(${name} PRIVATE -Wall -Wextra -Wpedantic -Wshadow -Wconversion
                                           -Wno-sign-conversion
                                           $<$<BOOL:${HEADSTART_STRICT}>:-Werror>)
    if(CMAKE_CXX_COMPILER_ID STREQUAL GNU AND CMAKE_CXX_COMPILER_VERSION VERSION_LESS 12)
      # It warns of writes that no path does, and looks for the pragma that
      # forbids it in the function that calls. In a user's program it is quiet,
      # because there our headers are those of a system.
      target_compile_options(${name} PRIVATE -Wno-stringop-overflow)
    elseif(CMAKE_CXX_COMPILER_ID STREQUAL GNU AND CMAKE_CXX_COMPILER_VERSION VERSION_LESS 13)
      # It warns of shared_ptr<T[]>(new T[3]), and with std's as well.
      target_compile_options(${name} PRIVATE -Wno-use-after-free)
    elseif(CMAKE_CXX_COMPILER_ID STREQUAL GNU AND CMAKE_CXX_COMPILER_VERSION VERSION_LESS 14)
      # It warns of the memory inside a std::priority_queue that was just made.
      target_compile_options(${name} PRIVATE -Wno-free-nonheap-object)
    endif()
  endif()
endfunction()

add_library(headstart-test-main STATIC main.cpp)
target_compile_features(headstart-test-main PUBLIC cxx_std_17)
target_include_directories(headstart-test-main PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_definitions(headstart-test-main
                           PUBLIC HEADSTART_GOOGLETEST=$<BOOL:${HEADSTART_GOOGLETEST}>)
set_warnings(headstart-test-main)

if(HEADSTART_GOOGLETEST)
  include(FetchContent)
  FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/releases/download/v1.18.0/googletest-1.18.0.tar.gz
    URL_HASH SHA256=6e3191c1455468b3fc35a417fb565c1c5071aee1b7e7f85e30cf48a98d37d8b5
    FIND_PACKAGE_ARGS NAMES GTest)
  set(INSTALL_GTEST OFF)
  set(gtest_force_shared_crt ON) # as every other program with MSVC
    # Newer headers of libstdc++ don't compile as C++20 with clang 14 and 15.
  set(chosen_standard ${CMAKE_CXX_STANDARD})
  set(CMAKE_CXX_STANDARD 17)
  FetchContent_MakeAvailable(googletest)
  set(CMAKE_CXX_STANDARD ${chosen_standard})
  target_link_libraries(headstart-test-main PUBLIC GTest::gmock)
  # Reading GoogleTest takes far longer than reading a test, so it is read once.
  target_precompile_headers(headstart-test-main PRIVATE check.hpp)
endif()
set(HEADSTART_GOOGLEMOCK ${HEADSTART_GOOGLETEST})
if(CMAKE_CXX_COMPILER_ID STREQUAL Clang
   AND CMAKE_CXX_COMPILER_VERSION VERSION_GREATER_EQUAL 17
   AND CMAKE_CXX_COMPILER_VERSION VERSION_LESS 18
   AND CMAKE_CXX_STANDARD GREATER 20)
  # It can't make a mock with the std::tuple of GCC 14 in C++23.
  set(HEADSTART_GOOGLEMOCK OFF)
endif()

# Does start.hpp know this system and this processor?
include(CheckCXXSymbolExists)
set(CMAKE_REQUIRED_INCLUDES ${PROJECT_SOURCE_DIR}/include)
check_cxx_symbol_exists(HEADSTART_ENTRY headstart/detail/target.hpp HEADSTART_STARTS)
if(NOT CMAKE_SYSTEM_NAME STREQUAL Linux) # On others the programs need a library of the system.
  set(HEADSTART_STARTS OFF)
endif()
if(NOT HEADSTART_STARTS)
  message(STATUS "start.hpp doesn't know this target: programs without a C library are left out")
endif()

# read_comment(FILE KEY VARIABLE): what follows "// KEY: " in the first lines.
function(read_comment file key variable)
  file(STRINGS ${file} lines LIMIT_COUNT 5)
  set(${variable} "" PARENT_SCOPE)
  foreach(line IN LISTS lines)
    if(line MATCHES "^// ${key}: (.*)$")
      set(${variable} "${CMAKE_MATCH_1}" PARENT_SCOPE)
    endif()
  endforeach()
endfunction()

# add_refused(AREA FILE TEXT): a file that must not compile.
function(add_refused area file text)
  get_filename_component(name ${file} NAME_WE)
  set(name refused-${area}-${name})
  add_library(${name} OBJECT EXCLUDE_FROM_ALL ${file})
  target_link_libraries(${name} PRIVATE headstart)
  add_test(NAME ${name} COMMAND ${CMAKE_COMMAND} --build ${PROJECT_BINARY_DIR} --target ${name})
  set_tests_properties(${name} PROPERTIES PASS_REGULAR_EXPRESSION "${text}" RESOURCE_LOCK build)
endfunction()

# add_area(FOLDER): the program of an area.
function(add_area folder)
  get_filename_component(area ${folder} NAME)
  if(IS_DIRECTORY ${folder}/shared AND (WIN32 OR CMAKE_EXE_LINKER_FLAGS MATCHES "-static"))
    # A static program can't use a shared library, and one for Windows would
    # need __declspec(dllexport).
    add_custom_target(test-${area})
    add_test(NAME test-${area} COMMAND ${CMAKE_COMMAND} -E echo "skipped: no shared libraries")
    set_tests_properties(test-${area} PROPERTIES SKIP_REGULAR_EXPRESSION "^skipped")
    return()
  endif()
  file(GLOB files CONFIGURE_DEPENDS ${folder}/*.cpp)
  set(sources)
  foreach(file IN LISTS files)
    read_comment(${file} needs needs)
    read_comment(${file} refused refused)
    if((needs MATCHES "c\\+\\+([0-9]+)" AND CMAKE_MATCH_1 GREATER CMAKE_CXX_STANDARD)
       OR (needs MATCHES "googlemock" AND NOT HEADSTART_GOOGLEMOCK))
      continue()
    elseif(refused)
      add_refused(${area} ${file} "${refused}")
    else()
      list(APPEND sources ${file})
    endif()
  endforeach()
  if(NOT sources)
    return()
  endif()
  add_executable(test-${area} ${sources})
  target_link_libraries(test-${area} PRIVATE headstart headstart-test-main)
  set_warnings(test-${area})
  if(HEADSTART_GOOGLETEST)
    target_precompile_headers(test-${area} REUSE_FROM headstart-test-main)
  endif()
  add_test(NAME test-${area} COMMAND test-${area})

  file(GLOB files CONFIGURE_DEPENDS ${folder}/shared/*.cpp)
  foreach(file IN LISTS files)
    get_filename_component(name ${file} NAME_WE)
    set(name shared-${area}-${name})
    add_library(${name} SHARED ${file})
    target_link_libraries(${name} PRIVATE headstart)
    target_include_directories(${name} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    set_warnings(${name})
    # Without RTTI a type has nothing but the address of something to know it by.
    target_compile_options(${name} PRIVATE -fno-rtti)
    set_target_properties(${name} PROPERTIES CXX_VISIBILITY_PRESET hidden
                                             VISIBILITY_INLINES_HIDDEN ON)
    target_link_libraries(test-${area} PRIVATE ${name})
  endforeach()
endfunction()

# add_alone(AREA FILE): a program of its own, without a C library and without any
# header of the compiler. Sanitizers and the measuring of coverage need a
# library, so they are off.
function(add_alone area file)
  set(measures "$<AND:$<CXX_COMPILER_ID:Clang>,$<VERSION_GREATER:$<CXX_COMPILER_VERSION>,13>>")
  get_filename_component(name ${file} NAME_WE)
  set(name test-${area}-${name})
  add_executable(${name} ${file})
  target_link_libraries(${name} PRIVATE headstart)
  set_warnings(${name})
  target_compile_options(${name} PRIVATE -ffreestanding -nostdinc -nostdinc++ -fno-exceptions
    -fno-rtti -fno-sanitize=all
    $<${measures}:-fno-profile-instr-generate -fno-coverage-mapping>)
  target_link_options(${name} PRIVATE -nostdlib -static -fno-sanitize=all
    $<${measures}:-noprofilelib>)
  if(CMAKE_SIZEOF_VOID_P EQUAL 4) # Compilers call libgcc there to divide 64 bits.
    target_link_libraries(${name} PRIVATE gcc)
  endif()
  add_test(NAME ${name} COMMAND ${name})
  add_dependencies(test-${area} ${name})
endfunction()

file(GLOB folders CONFIGURE_DEPENDS LIST_DIRECTORIES true */*)
foreach(folder IN LISTS folders)
  if(IS_DIRECTORY ${folder})
    add_area(${folder})
    file(GLOB files CONFIGURE_DEPENDS ${folder}/alone/*.cpp)
    get_filename_component(area ${folder} NAME)
    foreach(file IN LISTS files)
      if(HEADSTART_STARTS)
        add_alone(${area} ${file})
      endif()
    endforeach()
  endif()
endforeach()

# Each header has to compile alone, and twice in one file. All of them together
# have to come before the headers of C, too.
file(GLOB headers CONFIGURE_DEPENDS RELATIVE ${PROJECT_SOURCE_DIR}/include
     ${PROJECT_SOURCE_DIR}/include/headstart/*.hpp)
set(sources)
foreach(header IN LISTS headers)
  string(MAKE_C_IDENTIFIER ${header} name)
  set(source ${CMAKE_CURRENT_BINARY_DIR}/alone/${name}.cpp)
  file(GENERATE OUTPUT ${source} CONTENT "#include <${header}>\n#include <${header}>\n")
  list(APPEND sources ${source})
endforeach()
add_library(headers-alone OBJECT ${sources} before_c.cpp)
target_link_libraries(headers-alone PRIVATE headstart)
set_warnings(headers-alone)
