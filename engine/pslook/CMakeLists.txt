cmake_minimum_required(VERSION 3.16)
project(pslook_core VERSION 0.1.0 LANGUAGES CXX)

option(PSLOOK_BUILD_TESTS "Build host-side tests" ON)

add_library(pslook_core
    src/wallpaper_source.cpp
    src/wallpaper_library.cpp
    src/playback_controller.cpp
)
target_include_directories(pslook_core PUBLIC include)
target_compile_features(pslook_core PUBLIC cxx_std_17)

if(MSVC)
    target_compile_options(pslook_core PRIVATE /W4 /permissive-)
else()
    target_compile_options(pslook_core PRIVATE -Wall -Wextra -Wpedantic -Wconversion)
endif()

if(PSLOOK_BUILD_TESTS)
    enable_testing()
    add_executable(pslook_core_tests tests/wallpaper_source_tests.cpp)
    target_link_libraries(pslook_core_tests PRIVATE pslook_core)
    add_test(NAME pslook_core_tests COMMAND pslook_core_tests)
    add_executable(pslook_engine_tests tests/engine_tests.cpp)
    target_link_libraries(pslook_engine_tests PRIVATE pslook_core)
    add_test(NAME pslook_engine_tests COMMAND pslook_engine_tests)
endif()
