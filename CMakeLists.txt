cmake_minimum_required(VERSION 3.25)
project(NeoVoxPro VERSION 0.9.0 LANGUAGES C CXX)

option(NEOVOX_VST3 "Build host adapter, plugin and official validator" ON)
option(NEOVOX_SANITIZE "Compile native tests with ASan and UBSan" OFF)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Configuration" FORCE)
endif()
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
if(MSVC)
    add_compile_options(/utf-8 /permissive- /Zc:__cplusplus)
elseif(MINGW)
    add_link_options(-static -Wl,--no-insert-timestamp)
endif()
if(NEOVOX_SANITIZE)
    add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer)
    add_link_options(-fsanitize=address,undefined)
endif()
include(CTest)
if(NEOVOX_VST3)
    include(Scripts/Steinberg.cmake)
endif()

add_library(neovox STATIC
    Source/Plugin/Parameters.cpp
    Source/Presets/State.cpp
    Source/Presets/Edits.cpp
    Source/Presets/Factory.cpp
    Source/Presets/Files.cpp
    Source/DSP/Transform.cpp
    Source/DSP/Modules/Hum.cpp
    Source/DSP/Modules/Repair.cpp
    Source/DSP/Modules/Air.cpp
    Source/DSP/Modules/Bleed.cpp
    Source/DSP/Bands.cpp
    Source/Analysis/Advisor.cpp
    Source/Analysis/Scope.cpp
    Source/Neural/FastMask.cpp
    Source/Neural/Speech.cpp
    Source/DSP/Modules/Denoise.cpp
    Source/DSP/Modules/Room.cpp
    Source/DSP/Modules/Isolation.cpp
    Source/DSP/Chain.cpp
    Source/DSP/Engine.cpp
)
target_include_directories(neovox PUBLIC Source)
include(Scripts/Model.cmake)
target_compile_features(neovox PUBLIC cxx_std_20)
if(MSVC)
    target_compile_options(neovox PRIVATE /W4 /fp:precise)
else()
    target_compile_options(neovox PRIVATE -Wall -Wextra -Wpedantic -ffp-contract=off -fno-math-errno)
endif()
if(BUILD_TESTING)
    add_executable(core_tests Tests/Core.cpp)
    target_link_libraries(core_tests PRIVATE neovox)
    add_test(NAME core COMMAND core_tests)
endif()

if(NEOVOX_VST3)
    if(WIN32)
        set(nv_entry dllmain)
        set(nv_ext ".vst3")
        set(nv_arch x86_64-win)
    else()
        set(nv_entry linuxmain)
        set(nv_ext ".so")
        set(nv_arch x86_64-linux)
    endif()
    set(nv_bundle "${CMAKE_BINARY_DIR}/NeoVox Pro.vst3")
    add_library(NeoVoxPro MODULE
        Source/Plugin/Plugin.cpp Source/Plugin/Process.cpp
        ${sdk_root}/public.sdk/source/vst/vstsinglecomponenteffect.cpp
        ${sdk_root}/public.sdk/source/main/${nv_entry}.cpp)
    target_compile_definitions(NeoVoxPro PRIVATE NEOVOX_VERSION="${PROJECT_VERSION}" NOMINMAX)
    target_include_directories(NeoVoxPro PRIVATE "${sdk_root}")
    target_link_libraries(NeoVoxPro PRIVATE neovox sdk)
    if(WIN32)
        target_sources(NeoVoxPro PRIVATE Source/GUI/WinView.cpp Source/GUI/Panel.cpp
            Source/GUI/Design.cpp Source/GUI/Canvas.cpp Source/GUI/Text.cpp
            Source/GUI/Interaction.cpp Source/GUI/Controls.cpp
            Source/GUI/Layout.cpp Source/GUI/Plots.cpp Source/GUI/Review.cpp
            Source/GUI/Modules.cpp Source/GUI/Library.cpp Source/GUI/Menus.cpp)
        target_link_libraries(NeoVoxPro PRIVATE gdi32 user32 shell32 psapi comdlg32 comctl32 ole32 uuid)
    endif()
    set_target_properties(NeoVoxPro PROPERTIES
        PREFIX "" SUFFIX "${nv_ext}" OUTPUT_NAME "NeoVox Pro"
        CXX_VISIBILITY_PRESET hidden VISIBILITY_INLINES_HIDDEN YES
        LIBRARY_OUTPUT_DIRECTORY "${nv_bundle}/Contents/${nv_arch}/$<0:>"
        RUNTIME_OUTPUT_DIRECTORY "${nv_bundle}/Contents/${nv_arch}/$<0:>")
    if(MINGW)
        target_link_options(NeoVoxPro PRIVATE -Wl,--exclude-all-symbols -s)
    endif()
    if(BUILD_TESTING)
        add_test(NAME sdk_selftest COMMAND validator -selftest)
        add_test(NAME vst3_validator COMMAND validator "${nv_bundle}")
    endif()
endif()
if(BUILD_TESTING)
    add_executable(neural_tests Tests/Neural.cpp)
    target_link_libraries(neural_tests PRIVATE neovox)
    add_test(NAME neural COMMAND neural_tests "${CMAKE_CURRENT_SOURCE_DIR}/Tests/dfn-oracle.f32")
endif()
if(BUILD_TESTING)
    add_executable(neovox_render Tests/Render.cpp)
    target_link_libraries(neovox_render PRIVATE neovox)
endif()
if(BUILD_TESTING)
    add_executable(signal_tests Tests/Signal.cpp)
    target_link_libraries(signal_tests PRIVATE neovox)
    add_test(NAME signal COMMAND signal_tests)
endif()
if(BUILD_TESTING)
    add_executable(analysis_tests Tests/Analysis.cpp)
    target_link_libraries(analysis_tests PRIVATE neovox)
    add_test(NAME analysis COMMAND analysis_tests)
endif()
if(BUILD_TESTING)
    add_executable(preset_tests Tests/Presets.cpp)
    target_link_libraries(preset_tests PRIVATE neovox)
    add_test(NAME presets COMMAND preset_tests "${CMAKE_BINARY_DIR}")
endif()
if(BUILD_TESTING AND NEOVOX_VST3 AND WIN32)
    add_executable(editor_tests Tests/Editor.cpp ${sdk_root}/public.sdk/source/common/memorystream.cpp)
    target_compile_definitions(editor_tests PRIVATE NOMINMAX)
    target_include_directories(editor_tests PRIVATE "${sdk_root}")
    target_link_libraries(editor_tests PRIVATE neovox sdk gdiplus gdi32 user32 ole32)
    add_dependencies(editor_tests NeoVoxPro)
    add_test(NAME editor COMMAND editor_tests "$<TARGET_FILE:NeoVoxPro>" "${CMAKE_BINARY_DIR}/captures")
endif()
option(NEOVOX_BENCHMARK "Build the standalone offline timing tool" ON)
if(NEOVOX_BENCHMARK)
    add_executable(neovox_benchmark Benchmarks/Timing.cpp)
    target_link_libraries(neovox_benchmark PRIVATE neovox)
    if(WIN32)
        target_link_libraries(neovox_benchmark PRIVATE psapi)
    endif()
    if(BUILD_TESTING)
        add_test(NAME bench_smoke COMMAND neovox_benchmark --seconds 1 --profile Live --case vocal)
    endif()
endif()
if(BUILD_TESTING)
    add_executable(realtime_tests Tests/Realtime.cpp)
    target_link_libraries(realtime_tests PRIVATE neovox)
    add_test(NAME realtime COMMAND realtime_tests)
endif()
