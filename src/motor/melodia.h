// Melodía generada y su huella.
#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace pmidi {

constexpr int kPPQ = 960;               // pulsos por negra
constexpr int kSemicorchea = kPPQ / 4;  // 240
constexpr int kCompas = kPPQ * 4;       // 4/4
constexpr int kCompases = 8;
constexpr int kOpciones = 5;

struct Nota {
    int inicio = 0;    // ticks desde el principio (kPPQ por negra)
    int duracion = 0;  // ticks
    int altura = 60;   // MIDI (60 = Do central = C5 en FL)
    int velocity = 100;
    bool adorno = false;  // ráfaga, melisma, apoyatura o nota de tresillo añadida
    bool acorde = false;  // nota de la capa de acordes (canal 2 en el MIDI)
};

// Huella para no repetir: estilo + tonalidad + progresión + ritmo + intervalos.
struct Huella {
    std::string estilo, productor, escala, progresion;
    int tonica = 0;
    std::vector<int> ritmo;       // semicorcheas (0..127) donde ataca el esqueleto
    std::vector<int> intervalos;  // entre notas del esqueleto, en semitonos

    std::string clave() const;  // texto único; dos huellas iguales tienen la misma clave
};

// Parecido 0..1 entre dos melodías: media del parecido de ritmo y de intervalos.
// No depende de la tonalidad.
double parecido(const Huella& a, const Huella& b);

struct Melodia {
    std::vector<Nota> notas;  // ordenadas por inicio; la melodía es monofónica y los acordes van aparte (acorde = true)
    std::string caracter;      // Cantable, Rítmica...
    std::string escala;        // id de la escala
    int tonica = 0;            // 0..11
    std::vector<std::string> acordes;  // progresión oculta, un elemento por compás
    std::vector<std::vector<int>> clasesAcorde;  // notas del acorde (0..11 desde la tónica) por medio compás (16)
    int bucle = 2;                     // largo del bucle melódico (compases)
    std::vector<std::string> forma;    // bloques: A, A', B...
    std::string tipoAcorde;            // triada, quinta, add9, sus2, septima, novena, oncena
    std::string voicing;               // cerrado, sin_fundamental, quinta
    std::string ritmoAcordes;          // sostenido, pulso, charleston...
    Huella huella;
};

}  // namespace pmidi
