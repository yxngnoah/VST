cmake_minimum_required(VERSION 3.25)
project(Kerbline VERSION 0.3.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
include(CTest)
option(KERBLINE_VST3 "Build the VST3 plugin" ON)
if(BUILD_TESTING)
  add_executable(KerblineEngineTest tests/EngineTest.cpp)
  target_include_directories(KerblineEngineTest PRIVATE src)
  add_test(NAME Engine COMMAND KerblineEngineTest)
endif()
if(NOT KERBLINE_VST3)
  return()
endif()
include(FetchContent)
FetchContent_Declare(JUCE
  URL https://codeload.github.com/juce-framework/JUCE/tar.gz/2cdfca8feb300fb424002ba2c2751569e5bacb64
  DOWNLOAD_EXTRACT_TIMESTAMP FALSE TLS_VERIFY TRUE)
FetchContent_MakeAvailable(JUCE)
juce_add_plugin(Kerbline
  COMPANY_NAME "Kerbline"
  BUNDLE_ID "com.yxngnoah.kerbline"
  PLUGIN_MANUFACTURER_CODE KbLn PLUGIN_CODE Kb01 PRODUCT_NAME "Kerbline"
  FORMATS VST3 VST3_CATEGORIES Instrument Synth
  IS_SYNTH TRUE NEEDS_MIDI_INPUT TRUE NEEDS_MIDI_OUTPUT FALSE
  COPY_PLUGIN_AFTER_BUILD FALSE)
target_sources(Kerbline PRIVATE src/Plugin.cpp)
target_compile_definitions(Kerbline PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(Kerbline PRIVATE juce::juce_audio_processors PUBLIC juce::juce_recommended_config_flags)
if(BUILD_TESTING)
  add_executable(KerblinePluginTest tests/PluginTest.cpp)
  target_include_directories(KerblinePluginTest SYSTEM PRIVATE "${JUCE_MODULES_DIR}")
  target_compile_definitions(KerblinePluginTest PRIVATE JUCE_GLOBAL_MODULE_SETTINGS_INCLUDED=1)
  target_link_libraries(KerblinePluginTest PRIVATE Kerbline)
  add_test(NAME Plugin COMMAND KerblinePluginTest)
endif()
