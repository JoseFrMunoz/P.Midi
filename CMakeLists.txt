cmake_minimum_required(VERSION 3.25)
project(PMidi VERSION 0.2.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# En Windows, símbolos de depuración (.pdb) también en Release: si algo falla, la traza dice dónde.
if(MSVC)
    set(CMAKE_MSVC_DEBUG_INFORMATION_FORMAT ProgramDatabase)
    add_link_options(/DEBUG /OPT:REF /OPT:ICF)
endif()

option(PMIDI_PRUEBAS "Compilar las pruebas del motor" ON)

# ---------------------------------------------------------------- motor (C++ puro, sin JUCE)
add_library(pmidi_motor STATIC
    src/motor/generador.cpp
    src/motor/historial.cpp
    src/motor/huella.cpp
    src/motor/informe.cpp
    src/motor/midi.cpp
    src/motor/puntuacion.cpp
    src/motor/serializacion.cpp
    src/motor/reglas.cpp
    src/motor/teoria.cpp
)
target_include_directories(pmidi_motor PUBLIC src/motor third_party)
if(MSVC)
    target_compile_options(pmidi_motor PRIVATE /W4 /utf-8)
else()
    target_compile_options(pmidi_motor PRIVATE -Wall -Wextra)
endif()

# ---------------------------------------------------------------- línea de órdenes
add_executable(pmidi-cli src/cli/main.cpp)
target_link_libraries(pmidi-cli PRIVATE pmidi_motor)
if(MSVC)
    target_compile_options(pmidi-cli PRIVATE /utf-8)
endif()

# ---------------------------------------------------------------- plugin (JUCE 8)
option(PMIDI_PLUGIN "Compilar el plugin VST3 con JUCE" ON)
if(PMIDI_PLUGIN)
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.8
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)

    set_target_properties(pmidi_motor PROPERTIES POSITION_INDEPENDENT_CODE ON)

    juce_add_plugin(PMidi
        COMPANY_NAME "P.P."
        PLUGIN_MANUFACTURER_CODE Ppmd
        PLUGIN_CODE Pmid
        PRODUCT_NAME "PMidi"
        PLUGIN_NAME "P.Midi"
        DESCRIPTION "Generador de acordes MIDI"
        VERSION ${PROJECT_VERSION}
        FORMATS VST3 Standalone
        IS_SYNTH TRUE
        NEEDS_MIDI_INPUT FALSE
        NEEDS_MIDI_OUTPUT FALSE
        IS_MIDI_EFFECT FALSE
        EDITOR_WANTS_KEYBOARD_FOCUS FALSE
        COPY_PLUGIN_AFTER_BUILD FALSE
        VST3_CATEGORIES Instrument Generator)

    juce_add_binary_data(PMidiDatos SOURCES
        reglas/pmidi_reglas.json
        recursos/fuentes/Inter-Regular.ttf
        recursos/fuentes/Inter-Medium.ttf
        recursos/fuentes/Inter-SemiBold.ttf
        recursos/fuentes/SpaceGrotesk-Bold.ttf
        recursos/fuentes/JetBrainsMono-Medium.ttf)
    set_target_properties(PMidiDatos PROPERTIES POSITION_INDEPENDENT_CODE ON)

    target_sources(PMidi PRIVATE
        src/plugin/Procesador.cpp
        src/plugin/Editor.cpp
        src/plugin/Aspecto.cpp
        src/plugin/Escucha.cpp
        src/plugin/Traza.cpp)
    target_compile_definitions(PMidi PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_STRICT_REFCOUNTEDPOINTER=1)
    if(MSVC)
        target_compile_options(PMidi PRIVATE /utf-8)
    endif()
    target_link_libraries(PMidi
        PRIVATE
            PMidiDatos
            pmidi_motor
            juce::juce_audio_utils
            juce::juce_gui_extra
        PUBLIC
            juce::juce_recommended_config_flags
            juce::juce_recommended_lto_flags
            juce::juce_recommended_warning_flags)

    # Herramienta para revisar la interfaz en PNG sin FL (solo Linux, para desarrollo).
    option(PMIDI_CAPTURA "Compilar pmidi-captura" OFF)
    if(PMIDI_CAPTURA)
        juce_add_console_app(PMidiCaptura PRODUCT_NAME "pmidi-captura")
        target_sources(PMidiCaptura PRIVATE
            herramientas/captura/captura.cpp
            src/plugin/Procesador.cpp
            src/plugin/Editor.cpp
            src/plugin/Aspecto.cpp
            src/plugin/Escucha.cpp
        src/plugin/Traza.cpp)
        target_compile_definitions(PMidiCaptura PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_MODAL_LOOPS_PERMITTED=1)
        target_link_libraries(PMidiCaptura PRIVATE PMidiDatos pmidi_motor juce::juce_audio_utils juce::juce_gui_extra
                              juce::juce_recommended_config_flags)
    endif()
endif()

# ---------------------------------------------------------------- pruebas
if(PMIDI_PRUEBAS)
    include(FetchContent)
    FetchContent_Declare(Catch2
        GIT_REPOSITORY https://github.com/catchorg/Catch2.git
        GIT_TAG v3.7.1
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(Catch2)

    enable_testing()
    add_executable(pmidi_pruebas pruebas/pruebas_motor.cpp)
    target_link_libraries(pmidi_pruebas PRIVATE pmidi_motor Catch2::Catch2WithMain)
    target_compile_definitions(pmidi_pruebas PRIVATE PMIDI_REGLAS="${CMAKE_CURRENT_SOURCE_DIR}/reglas/pmidi_reglas.json")
    if(MSVC)
        target_compile_options(pmidi_pruebas PRIVATE /utf-8)
    endif()
    add_test(NAME pmidi_pruebas COMMAND pmidi_pruebas)
endif()
