cmake_minimum_required(VERSION 3.13.0)
project(LTW VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)

find_package(Git QUIET)

# Release builds: optimize hard and enable ThinLTO.
add_compile_options(
    "$<$<CONFIG:Release>:-O3>"
    "$<$<CONFIG:Release>:-flto=thin>"
    "$<$<CONFIG:Release>:-ffunction-sections>"
    "$<$<CONFIG:Release>:-fdata-sections>")
add_link_options("$<$<CONFIG:Release>:-flto=thin>")

# string_utils.c defines gl4es_append and gl4es_inplace_replace_simple.
add_library(ltw SHARED
    basevertex.c
    blending.c
    egl.c
    framebuffer.c
    env.c
    glformats.c
    license_notice.c
    ltw_plugin.c
    main.c
    multidraw.c
    of_buffer_copier.c
    proc.c
    query.c
    shader_cache.c
    shader_wrapper.c
    string_utils.c
    stubs.c
    unpack.c
    vertexattrib.c
    unordered_map/unordered_map.c
    unordered_map/int_hash.c)

# Internal CMake target remains ltw, while the packaged native filename is liblynx.so.
set_target_properties(ltw PROPERTIES OUTPUT_NAME "lynx")

include_directories("${CMAKE_SOURCE_DIR}")
add_subdirectory(unordered_map)
add_subdirectory(vgpu_shaderconv)
add_subdirectory(glsl_optimizer)

target_link_options(ltw PUBLIC -Wl,--version-script=${CMAKE_SOURCE_DIR}/version.script -Wl,--gc-sections)

string(TIMESTAMP BUILD_DATE "%d.%m.%y")
target_compile_definitions(ltw PRIVATE BUILD_DATE="${BUILD_DATE}")

if(GIT_FOUND)
    execute_process(
        COMMAND ${GIT_EXECUTABLE} rev-parse --short HEAD
        WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
        OUTPUT_VARIABLE GIT_HASH
        OUTPUT_STRIP_TRAILING_WHITESPACE
        ERROR_QUIET
    )
    execute_process(
        COMMAND ${GIT_EXECUTABLE} rev-parse --abbrev-ref HEAD
        WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
        OUTPUT_VARIABLE GIT_BRANCH
        OUTPUT_STRIP_TRAILING_WHITESPACE
        ERROR_QUIET
    )
    if(GIT_HASH AND NOT GIT_BRANCH STREQUAL "")
        target_compile_definitions(ltw PRIVATE GIT_HASH="${GIT_HASH}" GIT_BRANCH="${GIT_BRANCH}")
    endif()
endif()

target_link_libraries(ltw unordered_map vgpu_shaderconv glsl_optimizer)
if(ANDROID)
    target_link_libraries(ltw log)
endif()
