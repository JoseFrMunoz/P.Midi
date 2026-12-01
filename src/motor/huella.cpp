#include <algorithm>
#include <sstream>

#include "historial.h"
#include "melodia.h"

namespace pmidi {

std::string Huella::clave() const {
    std::ostringstream s;
    s << estilo << '|' << productor << '|' << tonica << '|' << escala << '|' << progresion << '|';
    for (int r : ritmo) s << r << ',';
    s << '|';
    for (int i : intervalos) s << i << ',';
    return s.str();
}

namespace {

double parecidoRitmo(const std::vector<int>& a, const std::vector<int>& b) {
    if (a.empty() && b.empty()) return 1;
    size_t i = 0, j = 0, comunes = 0;
    while (i < a.size() && j < b.size()) {
        if (a[i] == b[j]) {
            ++comunes;
            ++i;
            ++j;
        } else if (a[i] < b[j]) {
            ++i;
        } else {
            ++j;
        }
    }
    const size_t uni = a.size() + b.size() - comunes;
    return uni == 0 ? 1.0 : static_cast<double>(comunes) / static_cast<double>(uni);
}

double parecidoIntervalos(const std::vector<int>& a, const std::vector<int>& b) {
    const size_t n = a.size(), m = b.size();
    if (n == 0 && m == 0) return 1;
    std::vector<size_t> prev(m + 1), cur(m + 1);
    for (size_t j = 0; j <= m; ++j) prev[j] = j;
    for (size_t i = 1; i <= n; ++i) {
        cur[0] = i;
        for (size_t j = 1; j <= m; ++j) {
            const size_t c = a[i - 1] == b[j - 1] ? 0 : 1;
            cur[j] = std::min({prev[j] + 1, cur[j - 1] + 1, prev[j - 1] + c});
        }
        std::swap(prev, cur);
    }
    return 1.0 - static_cast<double>(prev[m]) / static_cast<double>(std::max(n, m));
}

}  // namespace

double parecido(const Huella& a, const Huella& b) {
    const double r = parecidoRitmo(a.ritmo, b.ritmo);
    return 0.5 * r + 0.5 * parecidoIntervalos(a.intervalos, b.intervalos);
}

// ------------------------------------------------------------ Historial

bool Historial::contiene(const Huella& h, double umbral) const {
    if (claves_.count(h.clave())) return true;
    for (const auto& o : huellas_) {
        // Para pasar del umbral, el ritmo tiene que parecerse al menos 2·umbral − 1.
        if (parecidoRitmo(o.ritmo, h.ritmo) < 2 * umbral - 1) continue;
        if (parecido(o, h) > umbral) return true;
    }
    return false;
}

void Historial::anadir(const Huella& h) {
    if (claves_.insert(h.clave()).second) huellas_.push_back(h);
}

void Historial::borrar() {
    huellas_.clear();
    claves_.clear();
}

}  // namespace pmidi
