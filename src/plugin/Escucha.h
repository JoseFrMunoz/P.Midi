// Preescucha (parte 4): toca una opción con un sintetizador interno al tempo de FL.
// Dos sonidos: sierra (como la página de escucha) o piano sencillo (P.P., 22 dic. 2026).
#pragma once

#include <juce_audio_basics/juce_audio_basics.h>

#include <array>
#include <atomic>
#include <memory>
#include <vector>

#include "melodia.h"

namespace pmidi {

enum class Sonido { Sierra = 0, Piano = 1 };

class Escucha {
public:
    // Hilo de audio.
    void preparar(double frecuenciaMuestreo);
    void procesar(juce::AudioBuffer<float>& audio, double bpm);

    // Hilo de mensajes.
    void tocar(int opcion, std::vector<Nota> notas, Sonido sonido);
    void parar();
    int sonando() const { return sonando_.load(); }   // -1 si no suena nada
    double posicion() const { return posicion_.load(); }  // 0..1 dentro de los 8 compases

private:
    struct Pista {
        std::vector<Nota> notas;  // ordenadas por inicio
        Sonido sonido = Sonido::Sierra;
    };
    struct Voz {
        bool activa = false, soltando = false, rapido = false;
        int altura = 60;
        double fin = 0;              // tick en que se suelta
        double fase[4] = {0, 0, 0, 0};
        double paso[4] = {0, 0, 0, 0};
        double amp = 0, env = 0, tiempo = 0;
        double filtro1 = 0, filtro2 = 0;
        Sonido sonido = Sonido::Sierra;
    };

    void soltarTodas(bool rapido);
    void empezarVoz(const Nota& n, Sonido s);
    float muestra(Voz& v);

    juce::SpinLock cerrojo_;
    std::shared_ptr<Pista> pendiente_, retirada_;
    bool hayPendiente_ = false;

    // Solo hilo de audio.
    std::shared_ptr<Pista> actual_;
    std::array<Voz, 40> voces_{};
    double fm_ = 44100, tick_ = 0;
    size_t siguiente_ = 0;
    bool parando_ = false;
    int cola_ = 0;  // muestras de cola de la reverb tras la última nota
    juce::Reverb reverb_;

    std::atomic<int> sonando_{-1};
    std::atomic<double> posicion_{0};
};

}  // namespace pmidi
