cmake_minimum_required(VERSION 3.14)
set(CMAKE_GENERATOR_PLATFORM "x64" CACHE STRING "" FORCE)
PROJECT(YohaneBIDModLoader)
set(CMAKE_CXX_STANDARD 20)
ENABLE_LANGUAGE(C CXX ASM_MASM)


include_directories(${PROJECT_SOURCE_DIR})
file(GLOB SRC_FILES ${PROJECT_SOURCE_DIR}/src/*.cpp
    ${PROJECT_SOURCE_DIR}/src/YOHANE_BID/*.cpp
    ${PROJECT_SOURCE_DIR}/src/ModLoader/*.cpp
    ${PROJECT_SOURCE_DIR}/src/logging/*.cpp)
file(GLOB HEADER_FILES ${PROJECT_SOURCE_DIR}/src/*.h
    ${PROJECT_SOURCE_DIR}/src/YOHANE_BID/*.h
    ${PROJECT_SOURCE_DIR}/src/YOHANE_BID/classes/*.h
    ${PROJECT_SOURCE_DIR}/src/logging/*.h)
set(DINPUT8_FILES src/dinput8/dinput8_asm.asm src/dinput8/dinput8.h src/dinput8/dinput8.def)
source_group(TREE ${PROJECT_SOURCE_DIR}/src PREFIX "Source Files" FILES ${SRC_FILES})
source_group(TREE ${PROJECT_SOURCE_DIR}/src PREFIX "Header Files" FILES ${HEADER_FILES})
source_group(dinput8 FILES ${DINPUT8_FILES})
ADD_LIBRARY(YohaneBIDModLoader SHARED ${DINPUT8_FILES} ${SRC_FILES} ${HEADER_FILES})
if (MSVC)
  # Async exception handling
  # default CMAKE_CXX_FLAGS forces /EHsc so we need to clean it there
  string(REPLACE "/EHsc" "/EHa" CMAKE_CXX_FLAGS ${CMAKE_CXX_FLAGS})
endif()

enable_testing()

file(GLOB TEST_SRC_FILES ${PROJECT_SOURCE_DIR}/tests/*.cpp
    ${PROJECT_SOURCE_DIR}/tests/YOHANE_BID/*.cpp
    ${PROJECT_SOURCE_DIR}/tests/ModLoader/*.cpp
    ${PROJECT_SOURCE_DIR}/tests/logging/*.cpp)
file(GLOB TEST_HEADER_FILES ${PROJECT_SOURCE_DIR}/tests/*.h
    ${PROJECT_SOURCE_DIR}/tests/YOHANE_BID/*.h
    ${PROJECT_SOURCE_DIR}/tests/YOHANE_BID/classes/*.h
    ${PROJECT_SOURCE_DIR}/tests/logging/*.h)
source_group(TREE ${PROJECT_SOURCE_DIR}/tests PREFIX "Source Files" FILES ${TEST_SRC_FILES})
source_group(TREE ${PROJECT_SOURCE_DIR}/tests PREFIX "Header Files" FILES ${TEST_HEADER_FILES})
add_executable(YohaneBIDModLoader_test ${TEST_SRC_FILES} ${TEST_HEADER_FILES})

#if(ENABLE_DOCTEST)
    include(FetchContent)
    FetchContent_Declare(DocTest GIT_REPOSITORY "https://github.com/doctest/doctest" GIT_TAG 2d0a9359a60c51affe2a9bebb1be1dca47868151)
    FetchContent_MakeAvailable(DocTest)
    target_include_directories(YohaneBIDModLoader_test PUBLIC ${DOCTEST_INCLUDE_DIR})
#endif()

list(APPEND CMAKE_CTEST_ARGUMENTS "--output-on-failure")

if(MSVC)
  add_compile_options(/W4 /WX)
else()
  add_compile_options(-Wall -Wextra -Wpedantic -Werror)
endif()
target_link_libraries(YohaneBIDModLoader_test PUBLIC doctest)
include(${doctest_SOURCE_DIR}/scripts/cmake/doctest.cmake)
doctest_discover_tests(YohaneBIDModLoader_test)
