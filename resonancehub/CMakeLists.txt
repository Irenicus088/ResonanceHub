# CI wrapper: the author builds ResonanceHub inside his suite project; this gives his CMakeLists what that project gives it.
cmake_minimum_required(VERSION 3.24)
project(HubSuite LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(COMMONLIB_DIR "" CACHE PATH "CommonLibSSE-NG")

find_package(nlohmann_json CONFIG REQUIRED)
find_package(spdlog CONFIG REQUIRED)

set(BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(ENABLE_SKYRIM_SE ON CACHE BOOL "" FORCE)
set(ENABLE_SKYRIM_AE ON CACHE BOOL "" FORCE)
set(ENABLE_SKYRIM_VR ON CACHE BOOL "" FORCE)
add_subdirectory("${COMMONLIB_DIR}" "${CMAKE_BINARY_DIR}/extern/CommonLibSSE-NG" EXCLUDE_FROM_ALL)
include("${COMMONLIB_DIR}/cmake/CommonLibSSE.cmake")

function(configure_suite_plugin target dir)
    target_compile_features(${target} PRIVATE cxx_std_23)
    target_link_libraries(${target} PRIVATE nlohmann_json::nlohmann_json spdlog::spdlog)
    target_compile_options(${target} PRIVATE /W4 /permissive- /utf-8 /Zc:__cplusplus /Zc:preprocessor /MP /wd4100 /wd4201 /wd4324)
    target_compile_definitions(${target} PRIVATE UNICODE _UNICODE NOMINMAX WIN32_LEAN_AND_MEAN)
    target_precompile_headers(${target} PRIVATE "${dir}/src/PCH.h")
endfunction()

add_subdirectory(plugin)
