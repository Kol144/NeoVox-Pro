cmake_minimum_required(VERSION 3.25)
project(NeoVoxPro VERSION 0.9.1 LANGUAGES C CXX)

if(WIN32)
    enable_language(RC)
    if(NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
        message(FATAL_ERROR "NeoVox Pro requires a 64-bit Windows toolchain")
    endif()
endif()

option(NEOVOX_VST3 "Build host adapter, plugin and official validator" ON)
option(NEOVOX_BENCHMARK "Build the standalone offline timing tool" ON)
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
    add_compile_options("$<$<COMPILE_LANGUAGE:CXX>:/utf-8;/permissive-;/Zc:__cplusplus>")
elseif(MINGW)
    # Debian's MinGW POSIX compiler need not have an unsuffixed gcc alias.
    if(CMAKE_CROSSCOMPILING AND CMAKE_C_COMPILER_ID STREQUAL "GNU")
        string(APPEND CMAKE_RC_FLAGS " --preprocessor=\"${CMAKE_C_COMPILER}\" --preprocessor-arg=-E --preprocessor-arg=-xc --preprocessor-arg=-DRC_INVOKED")
    endif()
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
        configure_file(Packaging/Version.rc.in "${CMAKE_CURRENT_BINARY_DIR}/Version.rc" @ONLY)
        target_sources(NeoVoxPro PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/Version.rc" Source/GUI/WinView.cpp Source/GUI/Panel.cpp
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
    if(WIN32)
        add_subdirectory(Packaging EXCLUDE_FROM_ALL)
    endif()
    if(MINGW)
        target_link_options(NeoVoxPro PRIVATE -Wl,--exclude-all-symbols -s)
    endif()
endif()

if(NEOVOX_BENCHMARK)
    add_executable(neovox_benchmark Benchmarks/Timing.cpp)
    target_link_libraries(neovox_benchmark PRIVATE neovox)
    if(WIN32)
        target_link_libraries(neovox_benchmark PRIVATE psapi)
    endif()
endif()
if(BUILD_TESTING)
    include(Scripts/Tests.cmake)
endif()
