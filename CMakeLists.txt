cmake_minimum_required(VERSION 3.16)

# Application Version
set(APP_VERSION_MAJOR 0)
set(APP_VERSION_MINOR 2)
set(APP_VERSION_PATCH 0)
set(APP_NAME "Zeal Commander")
set(target_name "zc")

set(CMAKE_VERBOSE_MAKEFILE ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/bin)
set(CMAKE_DEBUG_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/debug)

set(ZOS_TOOLCHAIN sdcc)
include($ENV{ZOS_PATH}/cmake/zos_init.cmake)

zos_use(zvb)
find_package(ZVB_SDK REQUIRED)

zos_use(coreutils)
find_package(COREUTILS REQUIRED)

project(${target_name} C ASM)


add_executable(${target_name}
    "src/main.c"
    "src/fs.c"
    "src/path.c"
    "src/shared.c"
    "src/view_help.c"
)

target_include_directories(${target_name} PRIVATE $ENV{ZVB_SDK_PATH}/include)
target_link_libraries(${target_name} PRIVATE core keyboard windows)

target_compile_options(${target_name} PRIVATE
    $<$<COMPILE_LANGUAGE:C>:--nostdlib>
)

zos_add_outputs(${target_name})
coreutils_add_post_build_artifacts(${target_name}
    DEBUG_DIR ${CMAKE_DEBUG_OUTPUT_DIRECTORY}
)

# Custom target for demo data generation
add_custom_target(demo
    COMMAND ${CMAKE_COMMAND}
        -DOUTPUT_DIR=${CMAKE_DEBUG_OUTPUT_DIRECTORY}
        -DBIN_FILE=${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/${target_name}
        -P ${CMAKE_SOURCE_DIR}/debug.cmake
    DEPENDS ${target_name}_bin
    WORKING_DIRECTORY ${CMAKE_DEBUG_OUTPUT_DIRECTORY}
    COMMENT "Generating demo data"
)
