cmake_minimum_required(VERSION 3.20)
project(gen_rune_nifs LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/../extern/nifly" nifly_build)

add_executable(gen_rune_nifs gen_rune_nifs.cpp)
target_link_libraries(gen_rune_nifs PRIVATE nifly)
target_include_directories(gen_rune_nifs PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../extern/nifly/include")
