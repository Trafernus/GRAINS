cmake_minimum_required(VERSION 3.22)
project(GranularFX VERSION 0.1.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Usa -DJUCE_DIR=/ruta/JUCE para una copia local; si no, se descarga.
if(DEFINED JUCE_DIR)
  add_subdirectory(${JUCE_DIR} JUCE)
else()
  include(FetchContent)
  FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
                       GIT_TAG 9.0.7 GIT_SHALLOW TRUE)
  FetchContent_MakeAvailable(JUCE)
endif()

set(FORMATS VST3 Standalone)
if(APPLE)
  list(APPEND FORMATS AU)
endif()

juce_add_plugin(GranularFX
  PRODUCT_NAME "Haunted Grains"
  COMPANY_NAME "Haunted House Music"
  PLUGIN_MANUFACTURER_CODE Hhmu
  PLUGIN_CODE Hgrn
  FORMATS ${FORMATS}
  IS_SYNTH FALSE
  NEEDS_MIDI_INPUT FALSE
  AU_MAIN_TYPE kAudioUnitType_Effect
  VST3_CATEGORIES Fx
  COPY_PLUGIN_AFTER_BUILD FALSE)

set(SOURCES
  Source/Parameters.cpp Source/GranularEngine.cpp Source/Modulation.cpp
  Source/PluginProcessor.cpp Source/PluginEditor.cpp)
set(DEFS JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)

target_sources(GranularFX PRIVATE ${SOURCES})
target_compile_definitions(GranularFX PUBLIC ${DEFS})
target_link_libraries(GranularFX
  PRIVATE juce::juce_audio_utils juce::juce_dsp
  PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags
         juce::juce_recommended_warning_flags)

option(BUILD_TESTS "Compilar pruebas de consola" OFF)
if(BUILD_TESTS)
  juce_add_console_app(EngineTests)
  target_sources(EngineTests PRIVATE Tests/EngineTests.cpp ${SOURCES})
  target_compile_definitions(EngineTests PRIVATE ${DEFS} JucePlugin_Name="Haunted Grains")
  target_link_libraries(EngineTests PRIVATE juce::juce_audio_utils juce::juce_dsp
                        juce::juce_recommended_config_flags)
endif()
