#include "midi.h"

#include <algorithm>
#include <cmath>
#include <fstream>

namespace pmidi {

namespace {

void be32(std::vector<uint8_t>& v, uint32_t x) {
    for (int i = 3; i >= 0; --i) v.push_back(static_cast<uint8_t>((x >> (8 * i)) & 0xFF));
}
void be16(std::vector<uint8_t>& v, uint16_t x) {
    v.push_back(static_cast<uint8_t>(x >> 8));
    v.push_back(static_cast<uint8_t>(x & 0xFF));
}
void vlq(std::vector<uint8_t>& v, uint32_t x) {
    uint8_t buf[5];
    int n = 0;
    buf[n++] = static_cast<uint8_t>(x & 0x7F);
    while (x >>= 7) buf[n++] = static_cast<uint8_t>((x & 0x7F) | 0x80);
    while (n--) v.push_back(buf[n]);
}
void meta(std::vector<uint8_t>& v, uint8_t tipo, const std::vector<uint8_t>& datos) {
    v.push_back(0xFF);
    v.push_back(tipo);
    vlq(v, static_cast<uint32_t>(datos.size()));
    v.insert(v.end(), datos.begin(), datos.end());
}
void pista(std::vector<uint8_t>& out, const std::vector<uint8_t>& cuerpo) {
    out.insert(out.end(), {'M', 'T', 'r', 'k'});
    be32(out, static_cast<uint32_t>(cuerpo.size()));
    out.insert(out.end(), cuerpo.begin(), cuerpo.end());
}

}  // namespace

std::vector<uint8_t> midiBytes(const Opcion& m, double bpm, const std::string& nombrePista) {
    std::vector<uint8_t> out;
    out.insert(out.end(), {'M', 'T', 'h', 'd'});
    be32(out, 6);
    be16(out, 1);  // formato 1
    be16(out, 2);  // dos pistas
    be16(out, static_cast<uint16_t>(kPPQ));

    // Pista 1: tempo y compás.
    std::vector<uint8_t> t;
    const uint32_t mpq = static_cast<uint32_t>(std::lround(60000000.0 / std::max(1.0, bpm)));
    vlq(t, 0);
    meta(t, 0x51, {static_cast<uint8_t>(mpq >> 16), static_cast<uint8_t>(mpq >> 8), static_cast<uint8_t>(mpq)});
    vlq(t, 0);
    meta(t, 0x58, {4, 2, 24, 8});
    vlq(t, 0);
    meta(t, 0x2F, {});
    pista(out, t);

    // Pista 2: notas. Una sola pista para que FL la importe entera al arrastrarla.
    struct Ev {
        int tick;
        int orden;  // note off antes que note on en el mismo tick
        uint8_t st, d1, d2;
    };
    std::vector<Ev> ev;
    for (const auto& n : m.notas) {
        const int a = std::clamp(n.altura, 0, 127);
        const int v = std::clamp(n.velocity, 1, 127);
        const uint8_t canal = static_cast<uint8_t>(n.capa);  // capa = canal (acordes en el canal 1)
        ev.push_back({n.inicio, 1, static_cast<uint8_t>(0x90 | canal), static_cast<uint8_t>(a), static_cast<uint8_t>(v)});
        ev.push_back({n.inicio + std::max(1, n.duracion), 0, static_cast<uint8_t>(0x80 | canal), static_cast<uint8_t>(a), 0});
    }
    std::stable_sort(ev.begin(), ev.end(), [](const Ev& x, const Ev& y) {
        return x.tick != y.tick ? x.tick < y.tick : x.orden < y.orden;
    });
    std::vector<uint8_t> c;
    vlq(c, 0);
    meta(c, 0x03, std::vector<uint8_t>(nombrePista.begin(), nombrePista.end()));
    int ultimo = 0;
    for (const auto& e : ev) {
        vlq(c, static_cast<uint32_t>(e.tick - ultimo));
        ultimo = e.tick;
        c.push_back(e.st);
        c.push_back(e.d1);
        c.push_back(e.d2);
    }
    const int fin = std::max(ultimo, kCompas * kCompases);
    vlq(c, static_cast<uint32_t>(fin - ultimo));
    meta(c, 0x2F, {});
    pista(out, c);
    return out;
}

bool escribirMidi(const std::string& ruta, const Opcion& m, double bpm, const std::string& nombrePista) {
    const auto b = midiBytes(m, bpm, nombrePista);
    std::ofstream f(ruta, std::ios::binary);
    if (!f) return false;
    f.write(reinterpret_cast<const char*>(b.data()), static_cast<std::streamsize>(b.size()));
    return static_cast<bool>(f);
}

}  // namespace pmidi
