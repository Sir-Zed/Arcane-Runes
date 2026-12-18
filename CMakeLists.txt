cmake_minimum_required(VERSION 3.21)

set(VCPKG_TARGET_TRIPLET "x64-windows-static-md" CACHE STRING "")
set(CMAKE_TOOLCHAIN_FILE "${CMAKE_CURRENT_SOURCE_DIR}/extern/vcpkg/scripts/buildsystems/vcpkg.cmake" CACHE FILEPATH "")

project(
    ArcaneRunes
    VERSION 1.0.0
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_INTERPROCEDURAL_OPTIMIZATION OFF)

set(ENABLE_SKYRIM_SE ON CACHE BOOL "" FORCE)
set(ENABLE_SKYRIM_AE ON CACHE BOOL "" FORCE)
set(ENABLE_SKYRIM_VR OFF CACHE BOOL "" FORCE)
set(BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(COMMONLIB_ENABLE_IPO OFF CACHE BOOL "" FORCE)

add_subdirectory(extern/CommonLibSSE-NG)
include("${CMAKE_CURRENT_SOURCE_DIR}/extern/CommonLibSSE-NG/cmake/CommonLibSSE.cmake")

find_package(nlohmann_json CONFIG REQUIRED)
find_package(spdlog CONFIG REQUIRED)

set(PLUGIN_SOURCES
    src/PCH.h
    src/Config.h
    src/Config.cpp
    src/SpellClassifier.h
    src/SpellClassifier.cpp
    src/RuneManager.h
    src/RuneManager.cpp
    src/MenuUI.h
    src/MenuUI.cpp
    src/main.cpp
)

add_commonlibsse_plugin(
    ${PROJECT_NAME}
    AUTHOR "Mehdi"
    VERSION ${PROJECT_VERSION}
    USE_ADDRESS_LIBRARY
    SOURCES ${PLUGIN_SOURCES}
)

target_precompile_headers(${PROJECT_NAME} PRIVATE src/PCH.h)

set(SMF_DIR "${CMAKE_CURRENT_SOURCE_DIR}/extern/SKSE-Menu-Framework-3")

target_include_directories(${PROJECT_NAME} PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
    "${SMF_DIR}/resources"
)

target_link_libraries(${PROJECT_NAME} PRIVATE
    nlohmann_json::nlohmann_json
    spdlog::spdlog
)

target_compile_options(${PROJECT_NAME} PRIVATE
    /MP
    /W4
    /wd4100
    /wd4200
    /wd4201
    /wd4324
)

target_link_options(${PROJECT_NAME} PRIVATE
    /DEBUG:FULL
)

add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory "${CMAKE_CURRENT_SOURCE_DIR}/dist/ArcaneRunes/SKSE/Plugins"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "$<TARGET_FILE:${PROJECT_NAME}>" "${CMAKE_CURRENT_SOURCE_DIR}/dist/ArcaneRunes/SKSE/Plugins/${PROJECT_NAME}.dll"
    COMMENT "Copying ArcaneRunes.dll to dist/ArcaneRunes/SKSE/Plugins/"
)
