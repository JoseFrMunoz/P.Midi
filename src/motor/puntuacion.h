// Puntuación de una opción (0–100) según las reglas de P.P. La búsqueda de «Generar» (parte 4) genera
// cientos de candidatas en 2 segundos y se queda con las que mejor puntúan.
//
// Busca riqueza dentro de las reglas, no complejidad a cualquier precio (la v3 tuvo «demasiado movimiento»).
// Todos los pesos están en reglas/pmidi_reglas.json (ajustes.puntuacion). [REVISAR]
#pragma once

#include <string>

#include "melodia.h"
#include "reglas.h"

namespace pmidi {

struct Puntuacion {
    // Cada parte va de 0 a 1.
    double armonia = 0;     // transiciones y tipos de acorde que P.P. usa (frente al más usado)
    double riqueza = 0;     // acordes distintos en 1–4 y color cerca de lo de P.P. + un poco más
    double ritmo = 0;       // golpes por compás en la banda buena y compases con ritmos distintos
    double voces = 0;       // conducción de voces: notas comunes y voz de arriba que se mueve poco
    double estructura = 0;  // variación de los compases 5–8 que más gustó en la maqueta v6
    double equilibrio = 0;  // compases partidos en dos acordes: ni ninguno ni todos
    double total = 0;       // 0–100
};

Puntuacion puntuar(const Opcion& o, const Reglas& r);

// Clave de la variación de 5–8 (====, xxxx, ===x, ===c, ==xx, cccc) desde su descripción; "" si no se sabe.
std::string claveVariacion(const std::string& descripcion);

// % de acordes con color (7.ª o más) en los proyectos de P.P. para ese estilo.
double colorDePP(const Estilo& e);

}  // namespace pmidi
