# =============================================================================
#  VOIX L - modificateur de voix en direct (JUCE 8 / CMake)
#
#  Compilation automatique : GitHub Actions (.github/workflows/build-windows.yml)
#  À la main (Windows) :      cmake -B build -A x64
#                             cmake --build build --config Release
#  Résultats :                build/VoixL_artefacts/Release/Voix L.exe
#                             build/VoixLPlugin_artefacts/Release/VST3/Voix L.vst3
#
#  JUCE est téléchargé automatiquement, sauf si -DVL_JUCE_PATH=<chemin> est donné.
# =============================================================================
cmake_minimum_required(VERSION 3.22)
project(VOIX_L VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Runtime MSVC statique : l'exe marche sur n'importe quel PC sans "VC++ redistributable"
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

set(VL_JUCE_PATH "" CACHE PATH "Chemin vers un JUCE déjà téléchargé (optionnel)")
set(VL_JUCE_TAG "8.0.15" CACHE STRING "Version de JUCE téléchargée")
option(VL_BUILD_PLUGIN "Compiler aussi la version VST3" ON)
option(VL_BUILD_TESTS "Compiler les tests du moteur audio" ON)

if(VL_JUCE_PATH)
    add_subdirectory(${VL_JUCE_PATH} JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG        ${VL_JUCE_TAG}
        GIT_SHALLOW    ON)
    FetchContent_MakeAvailable(JUCE)
endif()

set(VL_DEFINITIONS
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_REPORT_APP_USAGE=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

set(VL_UTF8 $<$<CXX_COMPILER_ID:MSVC>:/utf-8>)

# ---- Application "Voix L.exe" ------------------------------------------------
juce_add_gui_app(VoixL
    PRODUCT_NAME "Voix L"
    COMPANY_NAME "shiruzenin"
    VERSION      1.0.0
    ICON_BIG     ${CMAKE_CURRENT_SOURCE_DIR}/Ressources/icone.png
    MICROPHONE_PERMISSION_ENABLED TRUE
    MICROPHONE_PERMISSION_TEXT "Voix L transforme ta voix en direct.")

target_sources(VoixL PRIVATE
    Source/Main.cpp
    Source/ComposantVoixL.cpp
    Source/RaccourciGlobal.cpp)
target_include_directories(VoixL PRIVATE Source)
target_compile_definitions(VoixL PRIVATE
    ${VL_DEFINITIONS}
    JUCE_APPLICATION_NAME_STRING="$<TARGET_PROPERTY:VoixL,JUCE_PRODUCT_NAME>"
    JUCE_APPLICATION_VERSION_STRING="$<TARGET_PROPERTY:VoixL,JUCE_VERSION>")
target_compile_options(VoixL PRIVATE ${VL_UTF8})
target_link_libraries(VoixL
    PRIVATE
        juce::juce_audio_utils
        juce::juce_audio_devices
        juce::juce_audio_formats
        juce::juce_gui_extra
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# ---- Plugin "Voix L.vst3" (REAPER) -------------------------------------------
if(VL_BUILD_PLUGIN)
    juce_add_plugin(VoixLPlugin
        PRODUCT_NAME             "Voix L"
        COMPANY_NAME             "shiruzenin"
        VERSION                  1.0.0
        PLUGIN_MANUFACTURER_CODE Shzn
        PLUGIN_CODE              Vxl1
        IS_SYNTH                 FALSE
        NEEDS_MIDI_INPUT         FALSE
        NEEDS_MIDI_OUTPUT        FALSE
        IS_MIDI_EFFECT           FALSE
        COPY_PLUGIN_AFTER_BUILD  FALSE
        VST3_CATEGORIES          Fx "Pitch Shift"
        FORMATS                  VST3)

    target_sources(VoixLPlugin PRIVATE Plugin/PluginVoixL.cpp)
    target_include_directories(VoixLPlugin PRIVATE Source)
    target_compile_definitions(VoixLPlugin PUBLIC ${VL_DEFINITIONS})
    target_compile_options(VoixLPlugin PRIVATE ${VL_UTF8})
    target_link_libraries(VoixLPlugin
        PRIVATE
            juce::juce_audio_processors
            juce::juce_audio_utils
        PUBLIC
            juce::juce_recommended_config_flags
            juce::juce_recommended_lto_flags
            juce::juce_recommended_warning_flags)
endif()

# ---- Tests du moteur (C++ pur) -----------------------------------------------
if(VL_BUILD_TESTS)
    add_executable(voixl_tests tests/test_moteur.cpp)
    target_compile_options(voixl_tests PRIVATE ${VL_UTF8})
endif()
