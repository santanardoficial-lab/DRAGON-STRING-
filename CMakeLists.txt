cmake_minimum_required(VERSION 3.22)
project(DragonStringFastFire VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
# Runtime de C++ estatico: el plugin no depende del redistribuible de Visual C++
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

option(DSFF_BUILD_TESTS "Compilar las pruebas de audio e interfaz" OFF)

# JUCE: usa -DJUCE_DIR=ruta para una copia local; si no, se descarga de GitHub.
set(JUCE_DIR "" CACHE PATH "Carpeta de JUCE ya descargada (opcional)")
if(JUCE_DIR)
    add_subdirectory("${JUCE_DIR}" JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.18-security
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

juce_add_plugin(DragonStringFastFire
    PRODUCT_NAME "DragonStringFastFire"
    PLUGIN_NAME "Dragon String - Fast Fire Pro"
    COMPANY_NAME "Dragon Audio"
    BUNDLE_ID com.dragonaudio.dragonstringfastfire
    PLUGIN_MANUFACTURER_CODE Drgn
    PLUGIN_CODE Dsff
    FORMATS VST3 Standalone
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    VST3_CATEGORIES Instrument Synth
    COPY_PLUGIN_AFTER_BUILD FALSE)

juce_add_binary_data(DragonAssets SOURCES Resources/Assets/background.png)
set_target_properties(DragonAssets PROPERTIES POSITION_INDEPENDENT_CODE TRUE)

set(DSFF_SOURCES
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/SynthEngine.cpp
    Source/Voice.cpp
    Source/Oscillator.cpp
    Source/StringSynth.cpp
    Source/Effects.cpp
    Source/PresetManager.cpp
    Source/CustomLookAndFeel.cpp)

target_sources(DragonStringFastFire PRIVATE ${DSFF_SOURCES})

target_compile_definitions(DragonStringFastFire PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(DragonStringFastFire
    PRIVATE
        DragonAssets
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

if(DSFF_BUILD_TESTS)
    juce_add_console_app(DsffTests PRODUCT_NAME "DsffTests")
    target_sources(DsffTests PRIVATE Tests/TestMain.cpp ${DSFF_SOURCES})
    target_include_directories(DsffTests PRIVATE Source)
    target_compile_definitions(DsffTests PRIVATE
        JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0
        JucePlugin_Name="Dragon String - Fast Fire Pro"
        JUCE_MODAL_LOOPS_PERMITTED=1)
    target_link_libraries(DsffTests PRIVATE
        DragonAssets juce::juce_audio_utils juce::juce_dsp
        juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
endif()
