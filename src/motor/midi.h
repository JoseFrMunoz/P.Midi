// Escritura de archivos MIDI estándar (formato 1: pista de tempo + pista de notas).
#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "melodia.h"

namespace pmidi {

std::vector<uint8_t> midiBytes(const Melodia& m, double bpm, const std::string& nombrePista);
bool escribirMidi(const std::string& ruta, const Melodia& m, double bpm, const std::string& nombrePista);

}  // namespace pmidi
