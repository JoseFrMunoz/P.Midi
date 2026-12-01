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

Acorde adaptarAcorde(const Acorde& a, const Escala& e, bool comoEscrito, int extra) {
    Acorde r = a;
    if (!comoEscrito && e.notas.size() == 7) {
        const int n = std::max<int>(3, static_cast<int>(a.notas.size()));
        r = acordeDiatonico(e, a.grado, n);
        r.simbolo = a.simbolo;
    }
    // Extensiones del perfil (7.ª, 9.ª, 11.ª) sobre tríadas.
    if (extra > 0 && r.notas.size() <= 3) {
        const bool menor = r.notas.size() > 1 && r.notas[1] == 3;
        const bool dism = r.notas.size() > 2 && r.notas[2] == 6;
        if (extra >= 1) ponerNota(r.notas, dism ? 10 : (menor ? 10 : (r.grado == 5 ? 10 : 11)));
        if (extra >= 2) ponerNota(r.notas, 14);
        if (extra >= 3) ponerNota(r.notas, 17);
        std::sort(r.notas.begin(), r.notas.end());
    }
    return r;
}

}  // namespace pmidi
