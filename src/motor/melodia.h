// Opción generada (un MIDI) y su huella.
#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace pmidi {

constexpr int kPPQ = 960;               // pulsos por negra
constexpr int kSemicorchea = kPPQ / 4;  // 240
constexpr int kCompas = kPPQ * 4;       // 4/4
constexpr int kCompases = 8;
constexpr int kOpciones = 3;   // opciones que se ven al generar
constexpr int kLista = 10;     // opciones que guarda la búsqueda (las 7 siguientes, en el desplegable)

// Capas de una opción. De momento solo acordes; las demás (arpegio, línea, adorno) llegarán más adelante
// y cada una irá en su canal para poder sacarla en su propio MIDI.
enum class Capa : uint8_t { Acordes = 0 };

struct Nota {
    int inicio = 0;    // ticks desde el principio (kPPQ por negra)
    int duracion = 0;  // ticks
    int altura = 60;   // MIDI (60 = Do central = C5 en FL)
    int velocity = 90;
    Capa capa = Capa::Acordes;  // canal MIDI = capa + 1
};

// Acorde de la progresión. Inicio y duración en tiempos (negras).
struct Acorde {
    std::string grado;  // I, bIII, V...
    std::string tipo;   // menor, m9, sus2...
    int inicio = 0;
    int duracion = 4;
    std::vector<int> voz;  // notas MIDI del voicing, de grave a agudo
};

// Huella para no repetir: estilo + tonalidad + progresión + ritmo.
struct Huella {
    std::string estilo, progresion;
    int tonica = 0;
    std::vector<int> ritmo;  // semicorcheas (0..127) con ataque

    std::string clave() const;
};

// Parecido 0..1 entre dos opciones (progresión por medios compases y ritmo). No depende de la tonalidad.
double parecido(const Huella& a, const Huella& b);

struct Opcion {
    std::vector<Nota> notas;       // ordenadas por inicio
    std::vector<Acorde> acordes;   // progresión de 8 compases
    std::string estilo;
    int tonica = 0;                // 0..11 (escala menor natural)
    std::string forma;             // forma del patrón de 4: AAAA, AABB, ABAB...
    std::string variacion;         // cómo cambian los compases 5–8
    std::string ritmo;             // "amplio" o "estilo"
    Huella huella;
    double puntuacion = 0;         // 0–100, según las reglas de P.P. (puntuacion.h)
    int bloqueados = 0;            // compases con candado (bit 0 = compás 1)
};

// Huella de una opción: progresión por medios compases y ritmo por semicorcheas.
Huella calcularHuella(const Opcion& o);

}  // namespace pmidi
