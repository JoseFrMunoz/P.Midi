cmake_minimum_required(VERSION 3.22)
project(PMidi VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(PMIDI_PRUEBAS "Compilar las pruebas del motor" ON)

# ---------------------------------------------------------------- motor (C++ puro, sin JUCE)
add_library(pmidi_motor STATIC
    src/motor/generador.cpp
    src/motor/historial.cpp
    src/motor/huella.cpp
    src/motor/informe.cpp
    src/motor/midi.cpp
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
