#include "Escucha.h"

#include <algorithm>
#include <cmath>

namespace pmidi {

namespace {

constexpr double kTotal = static_cast<double>(kCompases * kCompas);  // ticks de los 8 compases
constexpr double kDosPi = 6.283185307179586;

double frecuencia(int midi) { return 440.0 * std::pow(2.0, (midi - 69) / 12.0); }

// Sierra con corrección polyBLEP (menos aliasing).
double polyBlep(double t, double dt) {
    if (t < dt) {
        t /= dt;
        return t + t - t * t - 1.0;
    }
    if (t > 1.0 - dt) {
        t = (t - 1.0) / dt;
        return t * t + t + t + 1.0;
    }
    return 0.0;
}

double sierra(double fase, double paso) { return 2.0 * fase - 1.0 - polyBlep(fase, paso); }

}  // namespace

void Escucha::preparar(double fm) {
    fm_ = fm > 0 ? fm : 44100;
    reverb_.setSampleRate(fm_);
    juce::Reverb::Parameters r;
    r.roomSize = 0.38f;
    r.damping = 0.55f;
    r.wetLevel = 0.16f;
    r.dryLevel = 0.9f;
    r.width = 0.9f;
    reverb_.setParameters(r);
    reverb_.reset();
}

void Escucha::tocar(int opcion, std::vector<Nota> notas, Sonido sonido) {
    auto p = std::make_shared<Pista>();
    std::sort(notas.begin(), notas.end(), [](const Nota& a, const Nota& b) { return a.inicio < b.inicio; });
    p->notas = std::move(notas);
    p->sonido = sonido;
    std::shared_ptr<Pista> vieja;
    {
        const juce::SpinLock::ScopedLockType l(cerrojo_);
        vieja = std::move(retirada_);  // la pista vieja se libera aquí, no en el hilo de audio
        pendiente_ = std::move(p);
        hayPendiente_ = true;
    }
    sonando_.store(opcion);
    posicion_.store(0);
}

void Escucha::parar() {
    std::shared_ptr<Pista> vieja;
    {
        const juce::SpinLock::ScopedLockType l(cerrojo_);
        vieja = std::move(retirada_);
        pendiente_.reset();
        hayPendiente_ = true;
    }
    sonando_.store(-1);
    posicion_.store(0);
}

void Escucha::soltarTodas(bool rapido) {
    for (auto& v : voces_)
        if (v.activa) {
            v.soltando = true;
            v.rapido = v.rapido || rapido;  // soltar en 30 ms
        }
}

void Escucha::empezarVoz(const Nota& n, Sonido s) {
    Voz* libre = nullptr;
    for (auto& v : voces_)
        if (!v.activa) {
            libre = &v;
            break;
        }
    if (!libre) {  // todas ocupadas: la que más tiempo lleva soltándose
        libre = &voces_[0];
        for (auto& v : voces_)
            if (v.soltando && v.env < libre->env) libre = &v;
    }
    Voz& v = *libre;
    v = Voz{};
    v.activa = true;
    v.altura = n.altura;
    v.fin = n.inicio + n.duracion;
    v.sonido = s;
    v.amp = 0.10 * (0.35 + 0.65 * n.velocity / 127.0);
    const double f = frecuencia(n.altura);
    if (s == Sonido::Sierra) {
        v.paso[0] = f * std::pow(2.0, 7.0 / 1200.0) / fm_;   // +7 cents
        v.paso[1] = f * std::pow(2.0, -7.0 / 1200.0) / fm_;  // -7 cents
        v.fase[1] = 0.37;
    } else {
        const double inarmonia = 0.0004;
        for (int k = 0; k < 4; ++k) v.paso[k] = f * (k + 1) * std::sqrt(1.0 + inarmonia * (k + 1) * (k + 1)) / fm_;
        v.amp *= 1.6;
    }
}

float Escucha::muestra(Voz& v) {
    const double dt = 1.0 / fm_;
    v.tiempo += dt;
    double x = 0;
    if (v.sonido == Sonido::Sierra) {
        // Envolvente: ataque 6 ms, sostenido con una caída suave; suelta en 140 ms (30 ms si se para).
        if (!v.soltando) {
            v.env += (0.85 - v.env) * (v.env < 0.8 ? 1.0 - std::exp(-dt / 0.006) : 1.0 - std::exp(-dt / 1.5));
        } else {
            v.env *= std::exp(-dt / (v.rapido ? 0.03 : 0.14));
        }
        for (int k = 0; k < 2; ++k) {
            x += 0.5 * sierra(v.fase[k], v.paso[k]);
            v.fase[k] += v.paso[k];
            if (v.fase[k] >= 1.0) v.fase[k] -= 1.0;
        }
        // Paso bajo de dos polos (2,4 kHz).
        const double a = 1.0 - std::exp(-kDosPi * 2400.0 / fm_);
        v.filtro1 += a * (x - v.filtro1);
        v.filtro2 += a * (v.filtro1 - v.filtro2);
        x = v.filtro2;
    } else {
        // Piano sencillo: 4 armónicos que caen, los agudos antes; ataque de 2 ms.
        static const double amp[4] = {1.0, 0.45, 0.22, 0.1};
        const double t = v.tiempo;
        const double caida = std::clamp(3.2 - (v.altura - 48) * 0.04, 1.0, 4.0);
        for (int k = 0; k < 4; ++k) {
            x += amp[k] * std::sin(kDosPi * v.fase[k]) * std::exp(-t * (k + 1) * 1.3 / caida);
            v.fase[k] += v.paso[k];
            if (v.fase[k] >= 1.0) v.fase[k] -= 1.0;
        }
        if (!v.soltando) v.env += (1.0 - v.env) * (1.0 - std::exp(-dt / 0.002));
        else v.env *= std::exp(-dt / (v.rapido ? 0.03 : 0.22));
        x *= 0.45;
    }
    if (v.soltando && v.env < 1e-4) v.activa = false;
    return static_cast<float>(x * v.env * v.amp);
}

void Escucha::procesar(juce::AudioBuffer<float>& audio, double bpm) {
    {
        const juce::SpinLock::ScopedTryLockType l(cerrojo_);
        if (l.isLocked() && hayPendiente_) {
            hayPendiente_ = false;
            retirada_ = std::move(actual_);
            actual_ = std::move(pendiente_);
            tick_ = 0;
            siguiente_ = 0;
            soltarTodas(true);
            parando_ = !actual_;
        }
    }
    const int n = audio.getNumSamples();
    const int canales = audio.getNumChannels();
    bool algo = actual_ != nullptr;
    for (const auto& v : voces_) algo |= v.activa;
    if (algo) cola_ = static_cast<int>(fm_ * 2.5);
    else if (cola_ <= 0) return;
    else cola_ -= n;  // deja sonar la cola de la reverb

    const double ticksPorMuestra = std::max(20.0, bpm) / 60.0 * kPPQ / fm_;
    auto* izq = audio.getWritePointer(0);
    auto* der = canales > 1 ? audio.getWritePointer(1) : nullptr;
    for (int i = 0; i < n; ++i) {
        if (actual_) {
            const auto& notas = actual_->notas;
            while (siguiente_ < notas.size() && notas[siguiente_].inicio <= tick_) empezarVoz(notas[siguiente_++], actual_->sonido);
            for (auto& v : voces_)
                if (v.activa && !v.soltando && tick_ >= v.fin) v.soltando = true;
            tick_ += ticksPorMuestra;
            if (tick_ >= kTotal) {  // vuelve a empezar (en bucle)
                tick_ -= kTotal;
                siguiente_ = 0;
                soltarTodas(false);
            }
        }
        float s = 0;
        for (auto& v : voces_)
            if (v.activa) s += muestra(v);
        izq[i] += s;
        if (der) der[i] += s;
    }
    if (actual_) posicion_.store(tick_ / kTotal);

    if (canales > 1) reverb_.processStereo(izq, der, n);
    else reverb_.processMono(izq, n);
    for (int c = 0; c < canales; ++c) {  // saturación suave: nunca pasa de ±1
        auto* d = audio.getWritePointer(c);
        for (int i = 0; i < n; ++i) d[i] = std::tanh(d[i]);
    }
}

}  // namespace pmidi
