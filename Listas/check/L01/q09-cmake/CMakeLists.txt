cmake_minimum_required(VERSION 3.20)
project(geomdemo C)

add_library(geom STATIC src/geom.c)
target_include_directories(geom PUBLIC include)
target_compile_definitions(geom PRIVATE GEOM_INTERNAL_CHECKS=1 PUBLIC GEOM_API_VERSION=2)
target_compile_features(geom PUBLIC c_std_17)
target_compile_options(geom PRIVATE -Wall -Wextra -Wpedantic)

add_executable(app app/main.c)
target_link_libraries(app PRIVATE geom)
target_compile_options(app PRIVATE -Wall -Wextra)