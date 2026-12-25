cmake_minimum_required(VERSION 3.22)
project(CombatShortcutsRemake LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded")
add_compile_options(/W4 /permissive- /utf-8 /EHsc)
add_compile_definitions(NOMINMAX WIN32_LEAN_AND_MEAN UNICODE _UNICODE)
add_library(CombatShortcuts SHARED native/src/dllmain.cpp)
add_executable(cs_test tests/test.cpp)

# For tests beside another mod's hook (tests/standin), never shipped
add_library(standin SHARED tests/standin/standin.cpp)
target_compile_features(standin PRIVATE cxx_std_20)
