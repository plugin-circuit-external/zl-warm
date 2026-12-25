# ZL Warm as a WCLAP, see circuit-forge/cmake/circuit-forge.cmake for the two configurations. It needs the submodule modules/friz.
cmake_minimum_required(VERSION 3.25)
project(zl-warm-wclap VERSION 0.2.1 LANGUAGES C CXX ASM)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CIRCUIT_FORGE "${CMAKE_CURRENT_LIST_DIR}/../../circuit-forge" CACHE PATH "circuit-forge checkout")

# Name and manufacturer are also the folders of the editor's settings
set(CIRCUIT_FORGE_JUCE_DEFINITIONS
    JucePlugin_Name="ZL Warm" JucePlugin_Desc="ZL Warm" JucePlugin_Manufacturer="ZL"
    JucePlugin_VersionString="${PROJECT_VERSION}" JucePlugin_IsSynth=0 JucePlugin_WantsMidiInput=0
    JucePlugin_ProducesMidiOutput=0 JucePlugin_IsMidiEffect=0 JucePlugin_EditorRequiresKeyboardFocus=0)
include("${CIRCUIT_FORGE}/cmake/circuit-forge-juce.cmake")

set(ROOT "${CMAKE_CURRENT_LIST_DIR}/..")
set(SRC "${ROOT}/source")
set(FRIZ "${ROOT}/modules/friz/Source") # animations, only the editor includes them
set(BUNDLE "${CMAKE_BINARY_DIR}/zl-warm.wclap")

set(BINARY_DATA)
if(CIRCUIT_FORGE_VARIANT STREQUAL "editor") # only the editor has a font and pictures
    circuit_forge_binary_data(BINARY_DATA BinaryData "${ROOT}/assets/logo.svg" "${ROOT}/assets/zlaudio.svg"
        "${ROOT}/assets/icon/shut-down-line.svg" "${ROOT}/assets/icon/split-cells-horizontal.svg"
        "${CMAKE_CURRENT_LIST_DIR}/fonts/OpenSans-SemiBold.ttf")
endif()

file(GLOB_RECURSE DSP_SOURCES "${SRC}/dsp/*.cpp")
add_library(zl_warm_processor OBJECT "${SRC}/PluginProcessor.cpp" ${DSP_SOURCES} ${BINARY_DATA})
target_include_directories(zl_warm_processor PUBLIC "${SRC}" "${FRIZ}" "${CMAKE_CURRENT_BINARY_DIR}/generated")
target_compile_definitions(zl_warm_processor PUBLIC
    $<$<NOT:$<STREQUAL:${CIRCUIT_FORGE_VARIANT},editor>>:ZLWARM_HEADLESS=1>)
target_compile_options(zl_warm_processor PRIVATE -w)
target_link_libraries(zl_warm_processor PUBLIC circuit_forge_juce)

if(CIRCUIT_FORGE_VARIANT STREQUAL "editor")
    file(GLOB_RECURSE UI_SOURCES "${SRC}/panel/*.cpp" "${SRC}/gui/*.cpp" "${SRC}/state/*.cpp")
    add_executable(zl_warm_editor editor.cpp "${SRC}/PluginEditor.cpp" ${UI_SOURCES} "${FRIZ}/friz/friz.cpp")
    target_compile_definitions(zl_warm_editor PRIVATE ZLWARM_OPEN_SANS=1) # MiSans isn't under a free licence
    target_compile_options(zl_warm_editor PRIVATE -w)
    target_link_libraries(zl_warm_editor PRIVATE zl_warm_processor)
    circuit_forge_editor(zl_warm_editor BUNDLE "${BUNDLE}" PAGE "${CMAKE_CURRENT_LIST_DIR}/index.html")
else()
    add_executable(zl_warm_module module.cpp "${CIRCUIT_FORGE}/modules/wclap_juce/plugin.cpp")
    target_link_libraries(zl_warm_module PRIVATE zl_warm_processor)
    circuit_forge_module(zl_warm_module BUNDLE "${BUNDLE}")
    add_custom_command(TARGET zl_warm_module POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy "${ROOT}/LICENSE.md" "${BUNDLE}/LICENSE" VERBATIM)
endif()
