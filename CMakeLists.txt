# JUCE GUI app project (CMake). Do not remove cmake_minimum_required / project() order.
cmake_minimum_required(VERSION 3.22)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(APPLE)
    execute_process(COMMAND uname -m OUTPUT_VARIABLE HOST_ARCH OUTPUT_STRIP_TRAILING_WHITESPACE)
    if(NOT CMAKE_OSX_ARCHITECTURES)
        set(CMAKE_OSX_ARCHITECTURES "arm64" CACHE STRING "Build architectures for macOS (arm64 or x86_64)")
    endif()
    if(HOST_ARCH STREQUAL "arm64")
        if(CMAKE_BINARY_DIR MATCHES "Builds/macOS/Intel/")
            message(FATAL_ERROR
                "On Apple Silicon, do not use the macOS Intel presets (macos-debug-x86_64 / macos-release-x86_64; meant for native Mac Intel). Use macos-debug-arm64 / macos-release-arm64, or a Universal preset. To list all presets: cmake --list-presets.")
        endif()
    elseif(HOST_ARCH STREQUAL "x86_64" OR HOST_ARCH STREQUAL "i386")
        if(CMAKE_BINARY_DIR MATCHES "Builds/macOS/ARM/")
            message(FATAL_ERROR
                "On Mac Intel, do not use the macOS Apple Silicon presets (macos-debug-arm64 / macos-release-arm64). Use macos-debug-x86_64 instead. To list all presets: cmake --list-presets.")
        endif()
    endif()
    if(NOT CMAKE_GENERATOR)
        find_program(NINJA_EXE ninja)
        if(NINJA_EXE)
            set(CMAKE_GENERATOR "Ninja" CACHE INTERNAL "")
        endif()
    endif()
elseif(WIN32)
    if(NOT CMAKE_GENERATOR)
        set(CMAKE_GENERATOR "Visual Studio 18 2026" CACHE INTERNAL "")
    endif()
endif()

project(Matrix-Simulator VERSION 1.4.0)

option(USER_COPY_TO_ARTEFACTS_DIR "Copy build outputs to ARTEFACTS_DIR after build" OFF)
set(ARTEFACTS_DIR "" CACHE PATH "Central artefacts destination used only when USER_COPY_TO_ARTEFACTS_DIR=ON")

if(USER_COPY_TO_ARTEFACTS_DIR AND ARTEFACTS_DIR STREQUAL "")
    message(FATAL_ERROR "USER_COPY_TO_ARTEFACTS_DIR is ON but ARTEFACTS_DIR is empty.")
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(JUCE_DIR "" CACHE PATH "Path to JUCE installation")
if(JUCE_DIR STREQUAL "" AND DEFINED ENV{JUCE_DIR} AND NOT "$ENV{JUCE_DIR}" STREQUAL "")
    set(JUCE_DIR "$ENV{JUCE_DIR}" CACHE PATH "Path to JUCE installation" FORCE)
endif()
if(JUCE_DIR STREQUAL "" OR NOT EXISTS "${JUCE_DIR}")
    if(APPLE AND EXISTS "/Applications/JUCE")
        set(JUCE_DIR "/Applications/JUCE" CACHE PATH "Path to JUCE installation" FORCE)
    elseif(WIN32 AND EXISTS "C:/Program Files/JUCE")
        set(JUCE_DIR "C:/Program Files/JUCE" CACHE PATH "Path to JUCE installation" FORCE)
    elseif(UNIX AND NOT APPLE AND EXISTS "/usr/local/JUCE")
        set(JUCE_DIR "/usr/local/JUCE" CACHE PATH "Path to JUCE installation" FORCE)
    endif()
endif()
if(JUCE_DIR STREQUAL "" OR NOT EXISTS "${JUCE_DIR}")
    message(FATAL_ERROR "JUCE not found. Set JUCE_DIR (environment or -DJUCE_DIR) or install JUCE in a standard location.")
endif()

add_subdirectory("${JUCE_DIR}" "${CMAKE_BINARY_DIR}/JUCE")

juce_add_gui_app(Matrix-Simulator
                 PRODUCT_NAME "Matrix-Simulator"
                 COMPANY_NAME "Ten Square Software"
                 BUNDLE_ID "com.tensquaresoftware.MatrixSimulator"
                 VERSION "${PROJECT_VERSION}"
                 ICON_BIG "${CMAKE_CURRENT_SOURCE_DIR}/Assets/Icons/Matrix-Simulator-Icon.png")

target_sources(Matrix-Simulator PRIVATE
    Source/Main.cpp
    Source/MidiPortSupportComponent.cpp
    Source/MidiSession.cpp
    Source/SimulatorMainComponent.cpp
    Source/SimulatorSettings.cpp
)

target_include_directories(Matrix-Simulator PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/Source
)

target_compile_definitions(Matrix-Simulator PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_STANDALONE_APPLICATION=1
    JUCE_APPLICATION_NAME_STRING="$<TARGET_PROPERTY:Matrix-Simulator,JUCE_PRODUCT_NAME>"
    JUCE_APPLICATION_VERSION_STRING="$<TARGET_PROPERTY:Matrix-Simulator,JUCE_VERSION>"
)

target_link_libraries(Matrix-Simulator PRIVATE
    juce::juce_audio_devices
    juce::juce_core
    juce::juce_data_structures
    juce::juce_events
    juce::juce_graphics
    juce::juce_gui_basics
    juce::juce_recommended_config_flags
    juce::juce_recommended_warning_flags
)

# Console tests stay out of the GUI binary. Build presets request this target too.
juce_add_console_app(Matrix-Simulator_Tests PRODUCT_NAME "Matrix-Simulator Tests")

target_sources(Matrix-Simulator_Tests PRIVATE
    Tests/TestMain.cpp
    Tests/Unit/Matrix6LaunchBehaviorTests.cpp
    Tests/Unit/MidiPortIdentityTests.cpp
)

target_include_directories(Matrix-Simulator_Tests PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/Source
)

target_compile_definitions(Matrix-Simulator_Tests PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
)

target_link_libraries(Matrix-Simulator_Tests PRIVATE
    juce::juce_core
    juce::juce_recommended_config_flags
    juce::juce_recommended_warning_flags
)

enable_testing()
add_test(NAME Matrix-Simulator_Tests
         COMMAND $<TARGET_FILE:Matrix-Simulator_Tests>)

if(USER_COPY_TO_ARTEFACTS_DIR)
    if(APPLE)
        set(ARCH_LIST ${CMAKE_OSX_ARCHITECTURES})
        list(FIND ARCH_LIST "arm64" IDX_ARM64)
        list(FIND ARCH_LIST "x86_64" IDX_X86_64)
        if(NOT IDX_ARM64 EQUAL -1 AND NOT IDX_X86_64 EQUAL -1)
            set(APP_ARCH_SUBFOLDER "Universal")
        elseif(NOT IDX_ARM64 EQUAL -1)
            set(APP_ARCH_SUBFOLDER "ARM")
        elseif(NOT IDX_X86_64 EQUAL -1)
            set(APP_ARCH_SUBFOLDER "Intel")
        else()
            set(APP_ARCH_SUBFOLDER "ARM")
        endif()
        set(ARTEFACTS_DEST "${ARTEFACTS_DIR}/macOS/${APP_ARCH_SUBFOLDER}")
    elseif(WIN32)
        set(ARTEFACTS_DEST "${ARTEFACTS_DIR}/Windows")
    else()
        set(ARTEFACTS_DEST "${ARTEFACTS_DIR}/Linux")
    endif()

    message(STATUS "Build artefacts will be copied to: ${ARTEFACTS_DEST}")

    if(APPLE)
        set(APP_SOURCE "${CMAKE_BINARY_DIR}/Matrix-Simulator_artefacts/$<CONFIG>/Matrix-Simulator.app")
        set(APP_DEST_DIR "${ARTEFACTS_DEST}/Standalone/Matrix-Simulator.app")
        add_custom_command(TARGET Matrix-Simulator POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E echo "Copying app to ${ARTEFACTS_DEST}/Standalone/"
            COMMAND ${CMAKE_COMMAND} -E make_directory "${ARTEFACTS_DEST}/Standalone"
            COMMAND ${CMAKE_COMMAND} -E remove_directory "${APP_DEST_DIR}"
            COMMAND ${CMAKE_COMMAND} -E copy_directory "${APP_SOURCE}" "${APP_DEST_DIR}"
            COMMENT "Copying app artefact to ${ARTEFACTS_DEST}"
            VERBATIM
        )
    elseif(WIN32)
        set(APP_SOURCE "${CMAKE_BINARY_DIR}/Matrix-Simulator_artefacts/$<CONFIG>/Matrix-Simulator.exe")
        set(APP_DEST "${ARTEFACTS_DEST}/Standalone/Matrix-Simulator.exe")
        add_custom_command(TARGET Matrix-Simulator POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E echo "Copying app to ${ARTEFACTS_DEST}/Standalone/"
            COMMAND ${CMAKE_COMMAND} -E make_directory "${ARTEFACTS_DEST}/Standalone"
            COMMAND ${CMAKE_COMMAND} -E rm -f "${APP_DEST}"
            COMMAND ${CMAKE_COMMAND} -E copy "${APP_SOURCE}" "${APP_DEST}"
            COMMENT "Copying app artefact to ${ARTEFACTS_DEST}"
            VERBATIM
        )
    else()
        set(APP_SOURCE "${CMAKE_BINARY_DIR}/Matrix-Simulator_artefacts/$<CONFIG>/Matrix-Simulator")
        set(APP_DEST "${ARTEFACTS_DEST}/Standalone/Matrix-Simulator")
        add_custom_command(TARGET Matrix-Simulator POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E echo "Copying app to ${ARTEFACTS_DEST}/Standalone/"
            COMMAND ${CMAKE_COMMAND} -E make_directory "${ARTEFACTS_DEST}/Standalone"
            COMMAND ${CMAKE_COMMAND} -E rm -f "${APP_DEST}"
            COMMAND ${CMAKE_COMMAND} -E copy "${APP_SOURCE}" "${APP_DEST}"
            COMMENT "Copying app artefact to ${ARTEFACTS_DEST}"
            VERBATIM
        )
    endif()
endif()
