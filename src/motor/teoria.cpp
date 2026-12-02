#include "teoria.h"

#include <algorithm>
#include <cctype>
#include <set>

namespace pmidi {

int tonicaDesdeTexto(const std::string& t) {
    if (t.empty()) return -1;
    static const int base[] = {9, 11, 0, 2, 4, 5, 7};  // A B C D E F G
    const char c = static_cast<char>(std::toupper(static_cast<unsigned char>(t[0])));
    if (c < 'A' || c > 'G') return -1;
    int pc = base[c - 'A'];
    for (size_t i = 1; i < t.size(); ++i) {
        if (t[i] == '#') ++pc;
        else if (t[i] == 'b') --pc;
        else return -1;
    }
    return ((pc % 12) + 12) % 12;
}

std::string nombreNota(int pc) {
    static const char* n[] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
    return n[((pc % 12) + 12) % 12];
}

std::string nombreNotaFL(int midi) {
    return nombreNota(midi) + std::to_string(midi / 12);
}

int semitonosDeGrado(const std::string& g) {
    static const std::vector<std::pair<std::string, int>> t = {
        {"1", 0}, {"b2", 1}, {"2", 2}, {"b3", 3}, {"3", 4}, {"4", 5}, {"#4", 6},
        {"b5", 6}, {"5", 7}, {"#5", 8}, {"b6", 8}, {"6", 9}, {"b7", 10}, {"7", 11}};
    for (const auto& [k, v] : t)
        if (k == g) return v;
    return -1;
}

std::vector<int> Acorde::clases() const {
    std::vector<int> c;
    for (int n : notas) c.push_back((raiz + n) % 12);
    std::sort(c.begin(), c.end());
    c.erase(std::unique(c.begin(), c.end()), c.end());
    return c;
}

namespace {

// Raíz en semitonos de cada grado romano sin alterar, tomando como referencia la escala mayor.
const int kRaizMayor[] = {0, 2, 4, 5, 7, 9, 11};

void ponerNota(std::vector<int>& v, int n) {
    if (std::find(v.begin(), v.end(), n) == v.end()) v.push_back(n);
}
void quitarNota(std::vector<int>& v, int n) { v.erase(std::remove(v.begin(), v.end(), n), v.end()); }

}  // namespace

Acorde leerAcorde(const std::string& s) {
    Acorde a;
    a.simbolo = s;
    size_t i = 0;
    int alter = 0;
    while (i < s.size() && (s[i] == 'b' || s[i] == '#')) {
        alter += s[i] == 'b' ? -1 : 1;
        ++i;
    }
    // Número romano.
    size_t j = i;
    while (j < s.size() && std::string("IViv").find(s[j]) != std::string::npos) ++j;
    std::string rom = s.substr(i, j - i);
    std::string suf = s.substr(j);
    std::string up = rom;
    for (auto& c : up) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    static const char* romanos[] = {"I", "II", "III", "IV", "V", "VI", "VII"};
    a.grado = 1;
    for (int k = 0; k < 7; ++k)
        if (up == romanos[k]) a.grado = k + 1;
    a.menor = !rom.empty() && std::islower(static_cast<unsigned char>(rom[0]));
    a.raiz = ((kRaizMayor[a.grado - 1] + alter) % 12 + 12) % 12;

    a.notas = {0, a.menor ? 3 : 4, 7};
    const bool maj = suf.find("maj") != std::string::npos;
    auto tiene = [&](const std::string& x) { return suf.find(x) != std::string::npos; };

    if (tiene("ø")) a.notas = {0, 3, 6, 10};
    if (tiene("dim") || tiene("°")) a.notas = {0, 3, 6};
    if (tiene("13")) {
        ponerNota(a.notas, maj ? 11 : 10);
        ponerNota(a.notas, 14);
        ponerNota(a.notas, 21);
    } else if (tiene("11")) {
        ponerNota(a.notas, maj ? 11 : 10);
        ponerNota(a.notas, 14);
        ponerNota(a.notas, 17);
    } else if (tiene("9") && !tiene("add9") && !tiene("b9")) {
        ponerNota(a.notas, maj ? 11 : 10);
        ponerNota(a.notas, 14);
    } else if (tiene("7")) {
        ponerNota(a.notas, maj ? 11 : 10);
    }
    if (tiene("add9")) ponerNota(a.notas, 14);
    if (tiene("b9")) ponerNota(a.notas, 13);
    if (tiene("sus2")) {
        quitarNota(a.notas, 3);
        quitarNota(a.notas, 4);
        ponerNota(a.notas, 2);
    } else if (tiene("sus")) {
        quitarNota(a.notas, 3);
        quitarNota(a.notas, 4);
        ponerNota(a.notas, 5);
    }
    if (tiene("#5")) {
        quitarNota(a.notas, 7);
        ponerNota(a.notas, 8);
    }
    std::sort(a.notas.begin(), a.notas.end());
    return a;
}

Acorde acordeDiatonico(const Escala& e, int grado, int n) {
    Acorde a;
    const int m = static_cast<int>(e.notas.size());
    const int g = ((grado - 1) % m + m) % m;
    a.grado = grado;
    a.raiz = e.notas[static_cast<size_t>(g)];
    for (int k = 0; k < n; ++k) {
        const int idx = g + 2 * k;
        const int oct = idx / m;
        const int st = e.notas[static_cast<size_t>(idx % m)] + 12 * oct - a.raiz;
        a.notas.push_back(st);
    }
    a.menor = a.notas.size() > 1 && a.notas[1] == 3;
    return a;
}

Acorde adaptarAcorde(const Acorde& a, const Escala& e, bool comoEscrito, const std::string& tipo) {
    Acorde r = a;
    if (!comoEscrito && e.notas.size() == 7) {
        const int n = std::max<int>(3, static_cast<int>(a.notas.size()));
        r = acordeDiatonico(e, a.grado, n);
        r.simbolo = a.simbolo;
    }
    auto tiene = [&](int x) { return std::find(r.notas.begin(), r.notas.end(), x) != r.notas.end(); };
    const bool menor = tiene(3);
    const bool dism = tiene(6) && !tiene(7);
    const bool dominante = !menor && (tiene(10) || r.grado == 5);
    auto septima = [&]() {
        if (tiene(10) || tiene(11) || (tiene(9) && dism)) return;
        ponerNota(r.notas, dism ? 10 : (menor || dominante) ? 10 : 11);
    };
    if (tipo == "add9") {
        if (!tiene(13)) ponerNota(r.notas, 14);
    } else if (tipo == "sus2") {
        if (!dism && r.notas.size() <= 3) {
            quitarNota(r.notas, 3);
            quitarNota(r.notas, 4);
            ponerNota(r.notas, 2);
        }
    } else if (tipo == "sus4") {
        if (!dism && r.notas.size() <= 3) {
            quitarNota(r.notas, 3);
            quitarNota(r.notas, 4);
            ponerNota(r.notas, 5);
        }
    } else if (tipo == "septima") {
        septima();
    } else if (tipo == "novena") {
        septima();
        if (!tiene(13)) ponerNota(r.notas, 14);
    } else if (tipo == "oncena") {
        septima();
        if (!tiene(13)) ponerNota(r.notas, 14);
        if (menor || dism) ponerNota(r.notas, 17);  // 11.ª en menores
        else ponerNota(r.notas, 21);                // 13.ª en mayores y dominantes (la 11.ª choca con la 3.ª)
    }
    std::sort(r.notas.begin(), r.notas.end());
    return r;
}

std::vector<int> voicing(const Acorde& a, int tonica, const OpcionesVoicing& o) {
    // Notas por prioridad.
    auto tiene = [&](int x) { return std::find(a.notas.begin(), a.notas.end(), x) != a.notas.end(); };
    std::vector<int> prioridad;
    auto anade = [&](int x) {
        if (tiene(x) && std::find(prioridad.begin(), prioridad.end(), x % 12) == prioridad.end()) prioridad.push_back(x % 12);
    };
    const int tercera = tiene(3) ? 3 : tiene(4) ? 4 : tiene(2) ? 2 : tiene(5) ? 5 : -1;
    const int septima = tiene(10) ? 10 : tiene(11) ? 11 : tiene(9) && tiene(6) ? 9 : -1;
    const int quinta = tiene(7) ? 7 : tiene(6) ? 6 : tiene(8) ? 8 : -1;
    if (o.estilo == "quinta") {
        prioridad = {0, quinta >= 0 ? quinta : 7};
    } else if (o.estilo == "sin_fundamental") {
        // Voicing de jazz: 3.ª, 7.ª y tensiones; la fundamental la pone el bajo (que P.Midi no genera).
        if (tercera >= 0) anade(tercera);
        if (septima >= 0) anade(septima);
        for (int x : {14, 13, 17, 21}) anade(x);
        if (quinta >= 0) anade(quinta);
        if (prioridad.size() < 3) anade(0);
    } else {
        anade(0);
        if (tercera >= 0) anade(tercera);
        if (septima >= 0) anade(septima);
        for (int x : {14, 13, 17, 21}) anade(x);
        if (quinta >= 0) anade(quinta);
    }
    // Siempre caben las notas que definen el acorde (todas menos la 5.ª, que se puede quitar).
    size_t necesarias = 0;
    for (int x : prioridad)
        if (x != quinta % 12 || quinta < 0) ++necesarias;
    const size_t pedidas = static_cast<size_t>(std::max(2, o.notas));
    const size_t n = std::min(prioridad.size(), std::min<size_t>(5, std::max(pedidas, necesarias)));
    std::vector<int> pcs(prioridad.begin(), prioridad.begin() + static_cast<long>(n));
    for (auto& x : pcs) x = (x + a.raiz + tonica) % 12;
    std::sort(pcs.begin(), pcs.end());

    // Todas las inversiones cerradas, en todas las octavas; gana la que menos se mueve y deja sitio a la melodía.
    std::vector<int> mejor;
    double mejorPena = 1e18;
    for (size_t rot = 0; rot < pcs.size(); ++rot) {
        for (int oct = 2; oct <= 7; ++oct) {
            std::vector<int> v;
            int ant = -1;
            for (size_t k = 0; k < pcs.size(); ++k) {
                int nota = pcs[(rot + k) % pcs.size()] + 12 * oct;
                while (ant >= 0 && nota <= ant) nota += 12;
                v.push_back(nota);
                ant = nota;
            }
            if (o.estilo == "quinta" && v.size() == 2) v.push_back(v[0] + 12);  // quinta + octava
            const int bajo = v.front(), alto = v.back();
            if (bajo < o.lo - 2 || alto > o.hi + 2) continue;
            double pena = 0;
            if (bajo < o.lo) pena += 3.0 * (o.lo - bajo);
            if (alto > o.hi) pena += 3.0 * (alto - o.hi);
            if (alto >= o.techo) pena += 4.0 * (alto - o.techo + 1);
            // Graves sin barro: por debajo de MIDI 52, nada de terceras ni segundas juntas.
            for (size_t k = 0; k + 1 < v.size(); ++k)
                if (v[k] < 52 && v[k + 1] - v[k] < 5) pena += 6.0;
            double centro = 0;
            for (int x : v) centro += x;
            centro /= static_cast<double>(v.size());
            pena += o.centroPrevio >= 0 ? std::abs(centro - o.centroPrevio) : std::abs(centro - 0.5 * (o.lo + o.hi)) * 0.5;
            if (pena < mejorPena) {
                mejorPena = pena;
                mejor = v;
            }
        }
    }
    if (mejor.empty()) {  // registro imposible: tríada cerrada en el centro
        int ant = -1;
        for (int pc : pcs) {
            int nota = pc + 12 * ((o.lo + o.hi) / 24);
            while (ant >= 0 && nota <= ant) nota += 12;
            mejor.push_back(nota);
            ant = nota;
        }
    }
    return mejor;
}

}  // namespace pmidi
