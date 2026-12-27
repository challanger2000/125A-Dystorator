cmake_minimum_required(VERSION 3.22)
project(DystoratorDSP VERSION 0.1.11 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
include(CTest)
# MSVC's precise mode keeps IEEE/NaN semantics and the ordered DSP math
# without the additional floating-point environment constraints of strict.
# The Windows CI compares BOTH models bit-for-bit with the strict v0.1.7
# baseline. Strict mode is still available for independent investigations.
option(DYSTORATOR_MSVC_STRICT_FP "Use the previous MSVC strict FP compiler mode" OFF)
set(DYSTORATOR_MSVC_FP /fp:precise)
if(DYSTORATOR_MSVC_STRICT_FP)
    set(DYSTORATOR_MSVC_FP /fp:strict)
endif()
foreach(test core_smoke nam_compare pedal_compare power_compare tone_regress parity_probe oversampling_probe math_precision solver_equivalence fault_recovery oversampling_policy idle_policy)
    add_executable(${test} tests/${test}.cpp)
    target_include_directories(${test} PRIVATE Source tests)
    # Ordered multiply/add and valid NaN/fault handling are part of the DSP contract.
    if(MSVC)
        target_compile_options(${test} PRIVATE ${DYSTORATOR_MSVC_FP})
    elseif(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(${test} PRIVATE -ffp-contract=off)
    endif()
endforeach()
target_compile_definitions(parity_probe PRIVATE DYSTORATOR_PRODUCTION_POWER=1)
foreach(test core_smoke math_precision solver_equivalence fault_recovery oversampling_policy idle_policy)
    add_test(NAME ${test} COMMAND ${test})
endforeach()
add_executable(eco_fault_recovery tests/fault_recovery.cpp)
target_include_directories(eco_fault_recovery PRIVATE Source tests)
target_compile_definitions(eco_fault_recovery PRIVATE DYSTORATOR_TEST_ECO=1)
if(MSVC)
    target_compile_options(eco_fault_recovery PRIVATE ${DYSTORATOR_MSVC_FP})
elseif(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(eco_fault_recovery PRIVATE -ffp-contract=off)
endif()
add_test(NAME eco_fault_recovery COMMAND eco_fault_recovery)
add_executable(parity_probe_reference_power tests/parity_probe.cpp)
target_include_directories(parity_probe_reference_power PRIVATE Source tests)
target_compile_definitions(parity_probe_reference_power PRIVATE DYSTORATOR_REFERENCE_POWER=1)
if(MSVC)
    target_compile_options(parity_probe_reference_power PRIVATE ${DYSTORATOR_MSVC_FP})
elseif(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(parity_probe_reference_power PRIVATE -ffp-contract=off)
endif()
# Experimental scheduling probe, never linked into the plugin.
add_executable(stereo_worker_probe tests/stereo_worker_probe.cpp)
target_include_directories(stereo_worker_probe PRIVATE Source)
target_compile_features(stereo_worker_probe PRIVATE cxx_std_20)
find_package(Threads REQUIRED)
target_link_libraries(stereo_worker_probe PRIVATE Threads::Threads)
if(MSVC)
    target_compile_options(stereo_worker_probe PRIVATE ${DYSTORATOR_MSVC_FP})
elseif(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(stereo_worker_probe PRIVATE -ffp-contract=off)
endif()
# Original JUCE oversampled AMP wrapper reference; not a VST3 target.
option(DYSTORATOR_JUCE_REFERENCE "Build the JUCE amp-path reference test" OFF)
if(DYSTORATOR_JUCE_REFERENCE)
    include(FetchContent)
    FetchContent_Declare(JUCE URL https://github.com/juce-framework/JUCE/archive/refs/tags/8.0.4.zip DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
    FetchContent_MakeAvailable(JUCE)
    juce_add_console_app(amp_path_test PRODUCT_NAME "Dystorator Amp Path Reference")
    target_sources(amp_path_test PRIVATE tests/amp_path_test.cpp)
    target_include_directories(amp_path_test PRIVATE Source tests)
    if(MSVC)
        target_compile_options(amp_path_test PRIVATE ${DYSTORATOR_MSVC_FP})
    elseif(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(amp_path_test PRIVATE -ffp-contract=off)
    endif()
    target_compile_definitions(amp_path_test PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
    target_link_libraries(amp_path_test PRIVATE juce::juce_dsp juce::juce_recommended_config_flags)
endif()

# Windows x64 VST3 only. Keep the native DSP build independent of JUCE.
option(DYSTORATOR_VST3 "Build the 125A Dystorator VST3 and integration tests" OFF)
if(DYSTORATOR_VST3)
    if(NOT TARGET juce::juce_dsp)
        include(FetchContent)
        FetchContent_Declare(JUCE URL https://github.com/juce-framework/JUCE/archive/refs/tags/8.0.4.zip DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
        FetchContent_MakeAvailable(JUCE)
    endif()
    juce_add_binary_data(DystoratorArtwork
        HEADER_NAME DystoratorArtwork.h
        NAMESPACE dystart
        SOURCES Source/plugin/Artwork/DystopiaChassis.jpg
                Source/plugin/Artwork/knobs/Chickenhead0.png
                Source/plugin/Artwork/knobs/Chickenhead1.png
                Source/plugin/Artwork/knobs/Chickenhead2.png
                Source/plugin/Artwork/knobs/Chickenhead3.png
                Source/plugin/Artwork/studio/Studio0.png
                Source/plugin/Artwork/studio/Studio1.png
                Source/plugin/Artwork/studio/Studio2.png
                Source/plugin/Artwork/studio/Studio3.png)
    juce_add_plugin(Dystorator
        VERSION 0.1.11
        COMPANY_NAME "125A"
        BUNDLE_ID com.challanger2000.dystorator
        PLUGIN_MANUFACTURER_CODE A125
        PLUGIN_CODE Dy51
        FORMATS VST3
        PRODUCT_NAME "125A Dystorator"
        IS_SYNTH FALSE
        NEEDS_MIDI_INPUT FALSE
        NEEDS_MIDI_OUTPUT FALSE
        IS_MIDI_EFFECT FALSE
        EDITOR_WANTS_KEYBOARD_FOCUS FALSE
        VST3_CATEGORIES Fx Distortion
        COPY_PLUGIN_AFTER_BUILD FALSE)
    set(DYSTORATOR_PLUGIN_SOURCES Source/plugin/PluginProcessor.cpp Source/plugin/PluginEditor.cpp)
    target_sources(Dystorator PRIVATE ${DYSTORATOR_PLUGIN_SOURCES})
    target_include_directories(Dystorator PRIVATE Source)
    target_compile_definitions(Dystorator PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
    target_link_libraries(Dystorator PRIVATE DystoratorArtwork juce::juce_audio_processors juce::juce_audio_formats juce::juce_dsp
        PUBLIC juce::juce_recommended_config_flags)
    # Same tested floating-point policy as the native core.
    if(MSVC)
        target_compile_options(Dystorator PRIVATE ${DYSTORATOR_MSVC_FP})
    elseif(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(Dystorator PRIVATE -ffp-contract=off)
    endif()
    juce_add_console_app(dystorator_host_test PRODUCT_NAME "Dystorator host test")
    target_sources(dystorator_host_test PRIVATE tests/plugin_host_test.cpp ${DYSTORATOR_PLUGIN_SOURCES})
    target_include_directories(dystorator_host_test PRIVATE Source)
    target_compile_definitions(dystorator_host_test PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
    target_link_libraries(dystorator_host_test PRIVATE DystoratorArtwork juce::juce_audio_processors juce::juce_audio_formats juce::juce_dsp juce::juce_recommended_config_flags)
    if(MSVC)
        target_compile_options(dystorator_host_test PRIVATE ${DYSTORATOR_MSVC_FP})
    elseif(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(dystorator_host_test PRIVATE -ffp-contract=off)
    endif()
    add_test(NAME dystorator_host_test COMMAND $<TARGET_FILE:dystorator_host_test>)
endif()
