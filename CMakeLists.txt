cmake_minimum_required(VERSION 3.8)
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
