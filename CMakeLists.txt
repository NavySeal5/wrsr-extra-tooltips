cmake_minimum_required(VERSION 3.24)
project(ExtraTooltips LANGUAGES CXX ASM_MASM)

if(NOT WIN32 OR NOT MSVC)
    message(FATAL_ERROR "Build this plugin with Windows x64 and MSVC.")
endif()

add_library(ExtraTooltips SHARED
    src/plugin.cpp
    src/font_trace.asm
)

target_compile_features(ExtraTooltips PRIVATE cxx_std_17)
target_compile_definitions(ExtraTooltips PRIVATE
    WIN32_LEAN_AND_MEAN
    NOMINMAX
    TSM_RELEASE_VERSION_TEXT="0.4.6"
)
target_compile_options(ExtraTooltips PRIVATE
    $<$<COMPILE_LANGUAGE:CXX>:/W4>
    $<$<COMPILE_LANGUAGE:CXX>:/permissive->
    $<$<COMPILE_LANGUAGE:CXX>:/EHsc>
)
target_link_options(ExtraTooltips PRIVATE /INCREMENTAL:NO)
set_target_properties(ExtraTooltips PROPERTIES
    PREFIX ""
    MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>"
)

