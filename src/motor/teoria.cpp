#include "teoria.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <map>

namespace pmidi {

namespace {

const std::array<std::string, 12> kGrados = {"I", "bII", "II", "bIII", "III", "IV", "#IV", "V", "bVI", "VI", "bVII", "VII"};

const std::map<std::string, std::vector<int>>& tipos() {
    static const std::map<std::string, std::vector<int>> t = {
        {"quinta", {0, 7}}, {"mayor", {0, 4, 7}}, {"menor", {0, 3, 7}}, {"sus2", {0, 2, 7}}, {"sus4", {0, 5, 7}},
        {"6", {0, 4, 7, 9}}, {"m6", {0, 3, 7, 9}}, {"add9", {0, 4, 7, 14}}, {"madd9", {0, 3, 7, 14}},
        {"maj7", {0, 4, 7, 11}}, {"m7", {0, 3, 7, 10}}, {"7", {0, 4, 7, 10}}, {"m7b5", {0, 3, 6, 10}},
        {"7sus4", {0, 5, 7, 10}}, {"maj9", {0, 4, 7, 11, 14}}, {"m9", {0, 3, 7, 10, 14}}, {"9", {0, 4, 7, 10, 14}},
        {"9sus4", {0, 5, 7, 10, 14}}, {"m11", {0, 3, 7, 10, 14, 17}}, {"13", {0, 4, 7, 10, 14, 21}},
        {"maj7#11", {0, 4, 7, 11, 18}}, {"7b9", {0, 4, 7, 10, 13}},
    };
    return t;
}

}  // namespace

int semitonosGrado(const std::string& grado) {
    for (size_t i = 0; i < kGrados.size(); ++i)
        if (kGrados[i] == grado) return static_cast<int>(i);
    return -1;
}

const std::string& gradoDeSemitonos(int s) { return kGrados[static_cast<size_t>(((s % 12) + 12) % 12)]; }

const std::vector<int>* intervalosTipo(const std::string& tipo) {
    const auto it = tipos().find(tipo);
    return it == tipos().end() ? nullptr : &it->second;
}

bool tipoSimple(const std::string& tipo) {
    return tipo == "quinta" || tipo == "mayor" || tipo == "menor" || tipo == "sus2" || tipo == "sus4";
}

const std::vector<int>& escalaMenor() {
    static const std::vector<int> e = {0, 2, 3, 5, 7, 8, 10};
    return e;
}

bool enEscala(const std::string& grado, const std::string& tipo) {
    const int g = semitonosGrado(grado);
    const auto* iv = intervalosTipo(tipo);
    if (g < 0 || !iv) return false;
    const auto& esc = escalaMenor();
    return std::all_of(iv->begin(), iv->end(), [&](int x) {
        const int rel = (g + x) % 12;
        return std::find(esc.begin(), esc.end(), rel) != esc.end();
    });
}

std::string simbolo(const std::string& grado, const std::string& tipo) {
    if (tipo == "mayor") return grado;
    if (tipo == "menor") return grado + "m";
    if (tipo == "quinta") return grado + "5";
    return grado + tipo;
}

std::string nombreNota(int clase) {
    static const std::array<std::string, 12> n = {"Do", "Do#", "Re", "Re#", "Mi", "Fa", "Fa#", "Sol", "Sol#", "La", "La#", "Si"};
    return n[static_cast<size_t>(((clase % 12) + 12) % 12)];
}

int notaDesdeTexto(const std::string& s) {
    if (s.empty()) return -1;
    if (std::isdigit(static_cast<unsigned char>(s[0]))) {
        const int v = std::stoi(s);
        return v >= 0 && v < 12 ? v : -1;
    }
    static const std::map<char, int> base = {{'C', 0}, {'D', 2}, {'E', 4}, {'F', 5}, {'G', 7}, {'A', 9}, {'B', 11}};
    const auto it = base.find(static_cast<char>(std::toupper(static_cast<unsigned char>(s[0]))));
    if (it == base.end()) return -1;
    int v = it->second;
    for (size_t i = 1; i < s.size(); ++i) {
        if (s[i] == '#') ++v;
        else if (s[i] == 'b') --v;
        else return -1;
    }
    return ((v % 12) + 12) % 12;
}

}  // namespace pmidi
