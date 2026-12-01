// Cifras de una melodía frente a su perfil, para comprobar que el motor cumple las reglas.
#pragma once

#include <map>
#include <string>

#include "melodia.h"
#include "reglas.h"

namespace pmidi {

struct Metricas {
    int notas = 0;             // esqueleto
    int adornos = 0;           // ráfagas, melismas, apoyaturas y tresillos añadidos
    double notasPorCompas = 0;  // esqueleto por compás con notas
    double pctAcorde = 0;      // % del esqueleto en el acorde
    double pctAcordePulso = 0;  // % en el acorde de las notas en pulso
    double pctRafaga = 0;      // % de notas del esqueleto con ráfaga
    int rango = 0;             // semitonos entre la nota más grave y la más aguda
    int registroMediana = 0;   // MIDI
    std::map<std::string, double> grados;      // % por paso (o grado cromático si es color)
    std::map<std::string, double> intervalos;  // % por categoría
};

Metricas medir(const Melodia& m, const Reglas& r);

// Categorías de intervalo usadas en el informe.
std::string categoriaIntervalo(int semitonos);
std::map<std::string, double> categoriasPerfil(const Perfil& p);

}  // namespace pmidi
