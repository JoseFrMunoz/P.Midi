// Opciones y generaciones en JSON: estado del proyecto de FL e historial en disco.
#pragma once

#include <string>
#include <vector>

#include "melodia.h"
#include "nlohmann/json.hpp"

namespace pmidi {

nlohmann::json opcionAJson(const Opcion& o);
Opcion opcionDeJson(const nlohmann::json& j);  // lanza nlohmann::json::exception si falta algo

// Una pulsación de «Generar»: lo que guarda el historial en disco.
struct Generacion {
    std::string fecha;  // ISO 8601, hora local
    std::string estilo;
    int tonica = 0;
    double bpm = 140;
    std::vector<Opcion> opciones;
};

nlohmann::json generacionAJson(const Generacion& g);
Generacion generacionDeJson(const nlohmann::json& j);

// Archivo del historial: una generación por línea (JSON). Se guardan las `maximo` más recientes.
std::vector<Generacion> leerHistorial(const std::string& ruta);
bool escribirHistorial(const std::string& ruta, const std::vector<Generacion>& generaciones, size_t maximo);

}  // namespace pmidi
