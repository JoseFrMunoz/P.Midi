#include <algorithm>
#include <set>
#include <sstream>

#include "historial.h"
#include "melodia.h"

namespace pmidi {

Huella calcularHuella(const Opcion& o) {
    Huella h;
    h.estilo = o.estilo;
    h.tonica = o.tonica;
    std::ostringstream p;
    for (int m = 0; m < 2 * kCompases; ++m) {  // acorde por medio compás
        for (const auto& a : o.acordes)
            if (a.inicio <= 2 * m && 2 * m < a.inicio + a.duracion) p << (m ? " " : "") << a.grado << ':' << a.tipo;
    }
    h.progresion = p.str();
    std::set<int> r;
    for (const auto& n : o.notas) r.insert(n.inicio / kSemicorchea);
    h.ritmo.assign(r.begin(), r.end());
    return h;
}

std::string Huella::clave() const {
    std::ostringstream s;
    s << estilo << '|' << tonica << '|' << progresion << '|';
    for (int r : ritmo) s << r << ',';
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

std::vector<std::string> trozos(const std::string& s) {
    std::vector<std::string> out;
    std::istringstream in(s);
    for (std::string x; in >> x;) out.push_back(x);
    return out;
}

// Proporción de medios compases con el mismo acorde (grado y tipo).
double parecidoProgresion(const std::string& a, const std::string& b) {
    const auto x = trozos(a), y = trozos(b);
    const size_t n = std::max(x.size(), y.size());
    if (n == 0) return 1;
    size_t iguales = 0;
    for (size_t i = 0; i < std::min(x.size(), y.size()); ++i) iguales += x[i] == y[i];
    return static_cast<double>(iguales) / static_cast<double>(n);
}

}  // namespace

double parecido(const Huella& a, const Huella& b) {
    if (a.estilo != b.estilo) return 0;
    return 0.6 * parecidoProgresion(a.progresion, b.progresion) + 0.4 * parecidoRitmo(a.ritmo, b.ritmo);
}

// ------------------------------------------------------------ Historial

bool Historial::existe(const Huella& h) const { return claves_.count(h.clave()) > 0; }

bool Historial::contiene(const Huella& h, double umbral) const {
    if (existe(h)) return true;
    return std::any_of(huellas_.begin(), huellas_.end(), [&](const Huella& o) { return parecido(o, h) > umbral; });
}

void Historial::anadir(const Huella& h) {
    if (claves_.insert(h.clave()).second) huellas_.push_back(h);
}

void Historial::borrar() {
    huellas_.clear();
    claves_.clear();
}

}  // namespace pmidi
