cmake_minimum_required(VERSION 3.8)
set(CMAKE_GENERATOR_PLATFORM "x64" CACHE STRING "" FORCE)
PROJECT(YohaneBIDModLoader)
set(CMAKE_CXX_STANDARD 20)
ENABLE_LANGUAGE(C CXX ASM_MASM)


include_directories(${PROJECT_SOURCE_DIR} )
file(GLOB SRC_FILES ${PROJECT_SOURCE_DIR}/src/*.cpp ${PROJECT_SOURCE_DIR}/src/*.h
    ${PROJECT_SOURCE_DIR}/src/YOHANE_BID/*.cpp ${PROJECT_SOURCE_DIR}/src/YOHANE_BID/*.h
    ${PROJECT_SOURCE_DIR}/src/ModLoader/*.cpp ${PROJECT_SOURCE_DIR}/src/ModLoader/*.h
    ${PROJECT_SOURCE_DIR}/src/logging/*.cpp ${PROJECT_SOURCE_DIR}/src/logging/*.h)
ADD_LIBRARY(YohaneBIDModLoader SHARED src/version/version_asm.asm src/version/version.h src/version/version.def ${SRC_FILES})
if (MSVC)
  # Async exception handling
  # default CMAKE_CXX_FLAGS forces /EHsc so we need to clean it there
  string(REPLACE "/EHsc" "/EHa" CMAKE_CXX_FLAGS ${CMAKE_CXX_FLAGS})
endif()
