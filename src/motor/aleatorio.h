// Generador de números aleatorios propio (xoshiro256**).
// No usa las distribuciones de <random>: cambian entre compiladores y la
// misma semilla tiene que dar siempre el mismo resultado.
#pragma once

#include <cmath>
#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace pmidi {

class Aleatorio {
public:
    explicit Aleatorio(uint64_t semilla) { sembrar(semilla); }

    void sembrar(uint64_t semilla) {
        uint64_t x = semilla;
        for (auto& v : s_) v = splitmix(x);
    }

    uint64_t siguiente() {
        const uint64_t r = rotl(s_[1] * 5, 7) * 9;
        const uint64_t t = s_[1] << 17;
        s_[2] ^= s_[0];
        s_[3] ^= s_[1];
        s_[1] ^= s_[2];
        s_[0] ^= s_[3];
        s_[2] ^= t;
        s_[3] = rotl(s_[3], 45);
        return r;
    }

    // Número real en [0, 1).
    double real() { return static_cast<double>(siguiente() >> 11) * 0x1.0p-53; }
    double real(double a, double b) { return a + (b - a) * real(); }
    bool prob(double p) { return real() < p; }

    // Entero en [0, n).
    int entero(int n) { return n <= 0 ? 0 : static_cast<int>(real() * n); }
    int entero(int a, int b) { return a + entero(b - a + 1); }  // [a, b]

    // Normal (media 0, desvío 1). Box-Muller.
    double normal() {
        double u1 = real();
        if (u1 < 1e-12) u1 = 1e-12;
        const double u2 = real();
        return std::sqrt(-2.0 * std::log(u1)) * std::cos(6.283185307179586 * u2);
    }

    // Índice elegido según pesos (los negativos cuentan como 0). -1 si todos son 0.
    int elegir(const std::vector<double>& pesos) {
        double total = 0;
        for (double p : pesos) total += p > 0 ? p : 0;
        if (total <= 0) return -1;
        double r = real() * total;
        for (size_t i = 0; i < pesos.size(); ++i) {
            const double p = pesos[i] > 0 ? pesos[i] : 0;
            if (r < p) return static_cast<int>(i);
            r -= p;
        }
        for (size_t i = pesos.size(); i-- > 0;)
            if (pesos[i] > 0) return static_cast<int>(i);
        return -1;
    }

    template <typename K>
    K elegir(const std::map<K, double>& pesos) {
        std::vector<K> claves;
        std::vector<double> w;
        for (const auto& [k, v] : pesos) {
            claves.push_back(k);
            w.push_back(v);
        }
        const int i = elegir(w);
        return i < 0 ? claves.front() : claves[static_cast<size_t>(i)];
    }

    // Semilla derivada, para dar a cada opción o intento su propia secuencia.
    static uint64_t derivar(uint64_t semilla, uint64_t a, uint64_t b = 0) {
        uint64_t x = semilla ^ (a * 0x9E3779B97F4A7C15ULL) ^ (b * 0xC2B2AE3D27D4EB4FULL);
        return splitmix(x);
    }

private:
    static uint64_t rotl(uint64_t x, int k) { return (x << k) | (x >> (64 - k)); }
    static uint64_t splitmix(uint64_t& x) {
        uint64_t z = (x += 0x9E3779B97F4A7C15ULL);
        z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
        z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
        return z ^ (z >> 31);
    }
    uint64_t s_[4]{};
};

}  // namespace pmidi
