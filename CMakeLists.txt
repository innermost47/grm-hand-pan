# SPDX-License-Identifier: AGPL-3.0-or-later
# Copyright (C) 2026 Anthony Charretier
cmake_minimum_required(VERSION 3.22)
project(GRMHandPan VERSION 0.2.3 LANGUAGES C CXX)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Choose the build type" FORCE)
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(GRMH_BUILD_PLUGIN "Build the JUCE plugin, VST3 and standalone (downloads JUCE)" ON)
option(GRMH_BUILD_TESTS "Build the unit and integration tests" OFF)
option(GRMH_BUILD_TOOLS "Build the offline rendering and diagnostic tools" OFF)
# Link-time optimisation makes every link generate the code of the whole plugin and JUCE again: worth it for a
# release, too slow for a development build that links several tests and tools against the plugin.
if(GRMH_BUILD_TESTS OR GRMH_BUILD_TOOLS)
    set(GRMH_LTO_DEFAULT OFF)
else()
    set(GRMH_LTO_DEFAULT ON)
endif()
option(GRMH_LTO "Link-time optimisation of the plugin (release builds)" ${GRMH_LTO_DEFAULT})

include(FetchContent)
FetchContent_Declare(cppgrm
    GIT_REPOSITORY https://github.com/innermost47/cppgrm.git
    GIT_TAG        main
    GIT_SHALLOW    ON
)
FetchContent_MakeAvailable(cppgrm)

# The calibrations (participation, coupling, mistuning) depend on compiled-in data only: solved when the plugin is
# built, by a tool that writes them as a header, never when it starts. The tool is rebuilt, and run again, whenever a
# header it includes changes.
add_executable(solve_calibration tools/solve_calibration.cpp)
target_link_libraries(solve_calibration PRIVATE cppgrm)
set(GRMH_GENERATED_DIR ${CMAKE_BINARY_DIR}/generated)
set(GRMH_SOLVED_CALIBRATION ${GRMH_GENERATED_DIR}/solved_calibration.hpp)
add_custom_command(OUTPUT ${GRMH_SOLVED_CALIBRATION}
    COMMAND ${CMAKE_COMMAND} -E make_directory ${GRMH_GENERATED_DIR}
    COMMAND solve_calibration ${GRMH_SOLVED_CALIBRATION}
    DEPENDS solve_calibration
    COMMENT "Solving the calibrations (participation, coupling, mistuning)"
    VERBATIM)
add_custom_target(grmh_solved_calibration DEPENDS ${GRMH_SOLVED_CALIBRATION})

# The core (without JUCE) as every target uses it: cppgrm and the calibrations solved by the build
add_library(grmh_core INTERFACE)
target_include_directories(grmh_core INTERFACE ${GRMH_GENERATED_DIR})
target_link_libraries(grmh_core INTERFACE cppgrm)
add_dependencies(grmh_core grmh_solved_calibration)

if(GRMH_BUILD_TESTS)
    enable_testing()

    # Core tests without JUCE: tests/<source>.cpp, registered in ctest as <ctest_name>
    function(grmh_add_core_test source ctest_name)
        add_executable(${source} tests/${source}.cpp)
        target_link_libraries(${source} PRIVATE grmh_core)
        add_test(NAME ${ctest_name} COMMAND ${source})
    endfunction()

    grmh_add_core_test(test_scaffold grm_engine_solves)
    grmh_add_core_test(test_constants sourced_constants)
    grmh_add_core_test(test_tone_field tone_field_network)
    grmh_add_core_test(test_cavity cavity_network)
    grmh_add_core_test(test_strike strike_network)
    grmh_add_core_test(test_engine sound_engine)
    grmh_add_core_test(test_radiation mode_radiation)
    grmh_add_core_test(test_participation mode_participation)
    grmh_add_core_test(test_sympathy sympathetic_fields)
    grmh_add_core_test(test_finger_click finger_click)
    grmh_add_core_test(test_layout field_layout)
    grmh_add_core_test(test_pattern pattern_sequencer)
    grmh_add_core_test(test_transport transport_clock)
    grmh_add_core_test(test_roll_layout roll_layout)
    grmh_add_core_test(test_pattern_editing pattern_editing)
    grmh_add_core_test(test_pattern_library pattern_library)
    grmh_add_core_test(test_pattern_player pattern_player)
    grmh_add_core_test(test_arrangement arrangement)
    grmh_add_core_test(test_wheel_gestures wheel_gestures)
    grmh_add_core_test(test_strike_placement strike_placement)
    grmh_add_core_test(test_pulp_impact pulp_impact)
    grmh_add_core_test(test_resting_finger resting_finger)
    grmh_add_core_test(test_scales scales)
endif()

if(GRMH_BUILD_TOOLS)
    # Offline tools: WAV rendering from the core engine and network probes
    foreach(tool render_scale render_melody probe_click probe_sympathy measure_recordings)
        add_executable(${tool} tools/${tool}.cpp)
        target_link_libraries(${tool} PRIVATE grmh_core)
    endforeach()
endif()

if(GRMH_BUILD_PLUGIN)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.15
        GIT_SHALLOW ON)
    FetchContent_MakeAvailable(JUCE)

    FetchContent_Declare(
        clap-juce-extensions
        GIT_REPOSITORY https://github.com/free-audio/clap-juce-extensions.git
        GIT_TAG main
    )
    FetchContent_MakeAvailable(clap-juce-extensions)

    set(GRMH_FORMATS VST3 Standalone)
    if(APPLE)
        list(APPEND GRMH_FORMATS AU)
    elseif(UNIX AND NOT APPLE)
        list(APPEND GRMH_FORMATS LV2)
    endif()
    juce_add_plugin(GRMHandPan
        COMPANY_NAME "InnerMost47"
        BUNDLE_ID "com.innermost47.grm-hand-pan"
        PLUGIN_MANUFACTURER_CODE Grmc
        PLUGIN_CODE Grmh
        FORMATS ${GRMH_FORMATS}
        LV2URI "https://github.com/innermost47/grm-hand-pan"
        LV2_SHARED_LIBRARY_NAME "grm_hand_pan"
        PRODUCT_NAME "GRM Hand Pan"
        IS_SYNTH TRUE
        NEEDS_MIDI_INPUT TRUE
        NEEDS_MIDI_OUTPUT FALSE
        IS_MIDI_EFFECT FALSE
        COPY_PLUGIN_AFTER_BUILD FALSE)

    clap_juce_extensions_plugin(TARGET GRMHandPan
        CLAP_ID "com.innermost47.grm-hand-pan"
        CLAP_FEATURES "instrument" "synthesizer"
    )

    # Interface typefaces (SIL Open Font License, subsetted to Latin glyphs)
    juce_add_binary_data(GRMHandPanBinaryData
        SOURCES
            assets/fonts/zen-kaku-gothic-light.ttf
            assets/fonts/zen-kaku-gothic-regular.ttf
            assets/fonts/zen-kaku-gothic-medium.ttf
            assets/fonts/shippori-mincho-regular.ttf
            assets/images/grm-equations.svg)

    target_sources(GRMHandPan PRIVATE
        plugin/HandPanProcessor.cpp
        plugin/SolverThread.cpp
        plugin/style/HandPanLookAndFeel.cpp
        plugin/HandPanEditor.cpp
        plugin/style/Typefaces.cpp
        plugin/services/AudioExporter.cpp
        plugin/services/UpdateChecker.cpp
        plugin/widgets/EquationsPanel.cpp
        plugin/widgets/Modal.cpp
        plugin/state/SessionState.cpp
        plugin/views/ArrangerView.cpp
        plugin/views/PatternsView.cpp
        plugin/views/SequencerView.cpp
        plugin/views/TopBar.cpp
        plugin/widgets/ArrangementRow.cpp
        plugin/widgets/Knob.cpp
        plugin/widgets/LoadingIndicator.cpp
        plugin/widgets/Panel.cpp
        plugin/widgets/PatternSlotButton.cpp
        plugin/widgets/RollToolbar.cpp
        plugin/widgets/TransportButton.cpp)

    target_compile_definitions(GRMHandPan PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_DISPLAY_SPLASH_SCREEN=0)

    target_link_libraries(GRMHandPan
        PRIVATE
            grmh_core
            GRMHandPanBinaryData
            juce::juce_audio_utils
        PUBLIC
            juce::juce_recommended_config_flags
            juce::juce_recommended_warning_flags)
    if(GRMH_LTO)
        target_link_libraries(GRMHandPan PUBLIC juce::juce_recommended_lto_flags)
    endif()

    # Build an executable linked against the plugin's processor, look-and-feel, and typefaces
    function(grmh_add_plugin_executable path name)
        add_executable(${name} ${path}/${name}.cpp)
        target_link_libraries(${name} PRIVATE GRMHandPan GRMHandPanBinaryData grmh_core juce::juce_audio_utils
            juce::juce_recommended_config_flags)
        target_compile_definitions(${name} PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
    endfunction()

    if(GRMH_BUILD_TESTS)
        # Plugin tests registered in ctest
        function(grmh_add_plugin_test source ctest_name)
            grmh_add_plugin_executable(tests ${source})
            add_test(NAME ${ctest_name} COMMAND ${source})
        endfunction()

        grmh_add_plugin_test(plugin_host_test plugin_as_hosted)
        grmh_add_plugin_test(test_design_system design_system)
        grmh_add_plugin_test(test_editor plugin_editor)
        grmh_add_plugin_test(test_update update_dialog)
    endif()

    if(GRMH_BUILD_TOOLS)
        # Render interface views to PNG for visual inspection
        grmh_add_plugin_executable(tools render_design_system)
        grmh_add_plugin_executable(tools render_editor)
    endif()
endif()