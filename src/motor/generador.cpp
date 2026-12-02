#include "generador.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <optional>
#include <stdexcept>

#include "aleatorio.h"
#include "teoria.h"

namespace pmidi {

namespace {

// ============================================================ tipos internos

// Nota del esqueleto, en semicorcheas y en índice de escala (así se transpone por grados).
struct NotaE {
    int pos = 0;   // semicorchea absoluta (0..127)
    int dur = 1;   // semicorcheas
    int idx = 0;   // índice de escala (idx / n = octava)
    int alt = 0;   // alteración cromática (notas de color)
    bool fin = false;  // final de frase
};

// Cómo empuja cada carácter los parámetros.
struct Mods {
    double densidad = 1, rafaga = 1, acorde = 1, legato = 1, adornos = 1;
    double paso = 1, rep = 1, tercera = 1, salto = 1, octava = 1, ioiCorto = 1;
    bool pregunta = false;
};

Mods modsCaracter(const std::string& c, double fuerza) {
    Mods m;
    auto f = [&](double v) { return std::pow(v, fuerza); };
    if (c == "Cantable") {
        m.paso = f(2.0); m.salto = f(0.6); m.octava = f(0.5); m.densidad = f(0.82);
        m.rafaga = f(0.4); m.adornos = f(1.5); m.legato = f(1.1); m.rep = f(0.8);
    } else if (c == "Rítmica") {
        m.densidad = f(1.3); m.rafaga = f(2.2); m.rep = f(1.5); m.ioiCorto = f(1.6); m.legato = f(0.8);
    } else if (c == "Con saltos") {
        m.salto = f(2.5); m.octava = f(2.5); m.tercera = f(1.3); m.paso = f(0.6); m.rep = f(0.7);
    } else if (c == "Arpegio") {
        m.acorde = f(3.0); m.tercera = f(2.0); m.salto = f(1.6); m.rep = f(0.35); m.paso = f(0.5);
    } else if (c == "Pregunta-resp.") {
        m.pregunta = true;
    }
    return m;
}

constexpr double kCompensaRepeticion = 0.5;  // perfiles medidos (la transición ya cuenta la repetición)
constexpr double kCompensaPlantilla = 0.45;  // perfiles sin medir (el ancla del acorde favorece repetir)

int fdiv(int a, int b) { return a >= 0 ? a / b : -((-a + b - 1) / b); }
int fmod(int a, int b) { return ((a % b) + b) % b; }

double valor(const std::map<std::string, double>& m, const std::string& k, double def) {
    const auto it = m.find(k);
    return it == m.end() ? def : it->second;
}

enum class Rol { normal, inicio, fin, finPregunta, finRespuesta };

// Lo que comparten las opciones según la variedad.
struct Motivo {
    std::vector<int> ritmo;   // semicorcheas dentro del compás
    std::vector<int> deltas;  // índices de escala relativos a la primera nota de la célula
    int idx0 = 0;             // primera nota (índice de escala)
    int k = 3;                // notas de la célula (2–4)
};

// Figura de arpegio: el motivo del modo acordes (ritmo + contorno sobre las notas del acorde).
struct Figura {
    int figura = 0;              // índice en Perfil::complemento.figuras
    std::vector<int> contorno;   // índices sobre la escalera de notas del acorde
    int inicio = 0;              // semicorchea del compás donde empieza
    int base = 0;                // primer escalón
};

struct Decisiones {
    std::string escala;
    int progresion = 0;
    int bucle = 2;
    std::vector<std::string> forma;
    std::optional<Motivo> motivo;
    std::string tipoAcorde = "triada";
    std::string voicing = "cerrado";
    std::string ritmoAcordes = "sostenido";
    int notasAcorde = 3;
    std::optional<Figura> figura;
};

// ============================================================ contexto de una opción

class Constructor {
public:
    Constructor(const Reglas& R, const Perfil& P, const Peticion& pet, const Decisiones& d, const Mods& m,
                Aleatorio& rng)
        : R_(R), P_(P), E_(R.escala(d.escala)), pet_(pet), d_(d), m_(m), rng_(rng) {
        n_ = static_cast<int>(E_.notas.size());
        prepararAcordes();
        prepararRegistro();
    }

    Melodia construir();
    Melodia construirAcordes(const std::string& caracter);
    const Motivo& motivo() const { return motivoUsado_; }
    const Figura& figura() const { return figuraUsada_; }

private:
    // ---------------------------------------------------------------- utilidades
    int midiDe(int idx, int alt = 0) const {
        return pet_.tonica + 12 * fdiv(idx, n_) + E_.notas[static_cast<size_t>(fmod(idx, n_))] + alt;
    }
    const std::string& pasoDe(int idx) const { return E_.pasos[static_cast<size_t>(fmod(idx, n_))]; }

    const Acorde& acordeEn(int pos) const {
        const auto& c = acordes_[static_cast<size_t>(std::clamp(pos / 16, 0, kCompases - 1))];
        return (c.size() > 1 && pos % 16 >= 8) ? c[1] : c[0];
    }
    bool delAcorde(int midi, int pos) const {
        const int pc = fmod(midi - pet_.tonica, 12);
        for (int c : acordeEn(pos).clases())
            if (c == pc) return true;
        return false;
    }

    void prepararAcordes();
    void prepararRegistro();

    // ---------------------------------------------------------------- elección de nota
    struct Cand {
        int idx, alt, midi;
        std::string color;  // vacío si es nota de la escala
    };
    std::vector<Cand> candidatos() const;
    double pesoIntervalo(int d) const;
    int elegirNota(const NotaE* prev, int pos, Rol rol, bool permitirColor, int* altOut);

    // ---------------------------------------------------------------- ritmo
    std::vector<int> ritmoCompas(int objetivo);
    std::vector<int> variarRitmo(const std::vector<int>& r, double prob);
    int objetivoDensidad();

    // ---------------------------------------------------------------- forma
    Motivo crearMotivo();
    std::vector<NotaE> construirFrase(int compasInicio, int L, const Motivo& mot, bool esB);
    void adaptarAcordes(std::vector<NotaE>& v);
    void variar(std::vector<NotaE>& v, int intensidad, int compasInicio, int L);
    void cadencia(std::vector<NotaE>& v, Rol rol, bool respira);
    void ajustarRegistro(std::vector<NotaE>& v) const;

    // ---------------------------------------------------------------- interpretación
    void duraciones(std::vector<NotaE>& v) const;
    std::vector<Nota> aTicks(const std::vector<NotaE>& v);
    std::vector<Nota> capaAcordes(const std::vector<Nota>& melodia);

    const Reglas& R_;
    const Perfil& P_;
    const Escala& E_;
    const Peticion& pet_;
    const Decisiones& d_;
    const Mods& m_;
    Aleatorio& rng_;
    int n_ = 7;

    std::vector<std::vector<Acorde>> acordes_;  // por compás (1 o 2 acordes)
    std::vector<std::string> simbolos_;
    int lo_ = 60, hi_ = 79, idxLo_ = 0, idxHi_ = 0;
    double centro_ = 69, sigma_ = 7;
    Motivo motivoUsado_;
    Figura figuraUsada_;
};

void Constructor::prepararAcordes() {
    const auto& prog = P_.progresiones.at(static_cast<size_t>(d_.progresion));
    bool comoEscrito;
    if (!prog.escalas.empty()) {
        comoEscrito = std::find(prog.escalas.begin(), prog.escalas.end(), d_.escala) != prog.escalas.end();
    } else {
        const bool progMenor = leerAcorde(prog.acordes.front()).menor;
        comoEscrito = progMenor == R_.esFamiliaMenor(d_.escala);
    }
    const size_t L = prog.acordes.size();
    for (int c = 0; c < kCompases; ++c) {
        const std::string& sim = prog.acordes[static_cast<size_t>(c) % L];
        simbolos_.push_back(sim);
        std::vector<Acorde> v;
        size_t ini = 0;
        while (ini < sim.size()) {
            size_t fin = sim.find(' ', ini);
            if (fin == std::string::npos) fin = sim.size();
            if (fin > ini) v.push_back(adaptarAcorde(leerAcorde(sim.substr(ini, fin - ini)), E_, comoEscrito, d_.tipoAcorde));
            ini = fin + 1;
        }
        if (v.empty()) v.push_back(leerAcorde("i"));
        acordes_.push_back(v);
    }
}

void Constructor::prepararRegistro() {
    if (pet_.nota_min >= 0 && pet_.nota_max > pet_.nota_min) {
        lo_ = pet_.nota_min;
        hi_ = pet_.nota_max;
        centro_ = std::clamp<double>(P_.registro_centro, lo_ + 3, hi_ - 3);
        if (hi_ - lo_ < 7) centro_ = 0.5 * (lo_ + hi_);
    } else {
        lo_ = P_.registro_centro - P_.registro_rango / 2;
        hi_ = lo_ + P_.registro_rango;
        centro_ = P_.registro_centro;
    }
    sigma_ = std::max(3.0, (hi_ - lo_) / 2.0);
    idxLo_ = fdiv(lo_ - pet_.tonica, 12) * n_ - n_;
    while (midiDe(idxLo_) < lo_) ++idxLo_;
    idxHi_ = idxLo_;
    while (midiDe(idxHi_ + 1) <= hi_) ++idxHi_;
    if (idxHi_ <= idxLo_) idxHi_ = idxLo_ + n_;  // rango demasiado estrecho: al menos una octava
}

// ============================================================ elección de nota

std::vector<Constructor::Cand> Constructor::candidatos() const {
    std::vector<Cand> c;
    for (int i = idxLo_; i <= idxHi_; ++i) c.push_back({i, 0, midiDe(i), ""});
    for (const auto& [grado, peso] : P_.colores) {
        if (peso <= 0) continue;
        const int st = semitonosDeGrado(grado);
        if (st < 0) continue;
        if (std::find(E_.notas.begin(), E_.notas.end(), st) != E_.notas.end()) continue;  // ya está en la escala
        for (int i = idxLo_; i <= idxHi_; ++i) {
            const int m = midiDe(i);
            if (fmod(m + 1 - pet_.tonica, 12) == st) c.push_back({i, 1, m + 1, grado});
            else if (fmod(m - 1 - pet_.tonica, 12) == st && m - 1 >= lo_) c.push_back({i, -1, m - 1, grado});
        }
    }
    return c;
}

double Constructor::pesoIntervalo(int d) const {
    const int k = std::clamp(d, -13, 13);
    const auto it = P_.intervalos.find(k);
    double w = it == P_.intervalos.end() ? 0.002 : std::max(0.002, it->second);
    const int a = std::abs(d);
    // La repetición ya pesa en la transición entre grados: se compensa para no contarla dos veces.
    if (a == 0) w *= m_.rep * (P_.transiciones.empty() ? kCompensaPlantilla : kCompensaRepeticion);
    else if (a <= 2) w *= m_.paso;
    else if (a <= 4) w *= m_.tercera;
    else if (a == 5 || a == 7) w *= m_.salto;
    else if (a >= 12) w *= m_.octava;
    return w;
}

int Constructor::elegirNota(const NotaE* prev, int pos, Rol rol, bool permitirColor, int* altOut) {
    const auto cands = candidatos();
    const bool fuerte = pos % 4 == 0;
    const double objetivo = std::clamp(P_.notas_acorde_pct / 100.0, 0.3, 0.95);
    // Más empuje hacia el acorde cuanto más alto es el objetivo del perfil.
    // Calibrado con --lote frente a las cifras del perfil.
    const double kF = (1.0 + 4.0 * objetivo * objetivo) * m_.acorde;
    const double kD = (1.0 + 0.4 * objetivo) * std::sqrt(m_.acorde);
    const int prevMidi = prev ? midiDe(prev->idx, prev->alt) : 0;

    std::vector<double> w;
    w.reserve(cands.size());
    for (const auto& c : cands) {
        if (!c.color.empty() && !permitirColor) {
            w.push_back(0);
            continue;
        }
        const std::string& paso = pasoDe(c.idx);
        double b;
        if (!c.color.empty()) {
            b = valor(P_.colores, c.color, 0) * 0.6;
        } else if (rol == Rol::inicio || !prev) {
            b = valor(P_.inicio_frase, paso, valor(P_.grados, paso, 0.03));
        } else if (!P_.transiciones.empty() && prev->alt == 0) {
            const auto it = P_.transiciones.find(pasoDe(prev->idx));
            const double t = it == P_.transiciones.end() ? valor(P_.grados, paso, 0.03) : valor(it->second, paso, 0.01);
            b = std::pow(std::max(t, 0.005), 0.6);
        } else {
            b = valor(P_.grados, paso, 0.03);
        }
        if (rol == Rol::fin || rol == Rol::finPregunta || rol == Rol::finRespuesta) {
            const double g = std::max(0.01, valor(P_.grados, paso, 0.03));
            b *= std::clamp(valor(P_.fin_frase, paso, g) / g, 0.3, 3.0);
            if (c.color.size()) b *= 0.2;
            if (rol == Rol::finPregunta) b *= paso == "1" ? 0.15 : (paso == "2" || paso == "4" || paso == "5") ? 1.8 : 1.0;
            if (rol == Rol::finRespuesta) b *= paso == "1" ? 5.0 : 0.6;
        }
        if (prev) b *= pesoIntervalo(c.midi - prevMidi);
        if (delAcorde(c.midi, pos)) b *= fuerte ? kF : kD;
        const double z = (c.midi - centro_) / sigma_;
        b *= std::exp(-0.5 * z * z);
        w.push_back(b);
    }
    int i = rng_.elegir(w);
    if (i < 0) i = 0;
    if (altOut) *altOut = cands[static_cast<size_t>(i)].alt;
    return cands[static_cast<size_t>(i)].idx;
}

// ============================================================ ritmo

int Constructor::objetivoDensidad() {
    double base = P_.npc_def * m_.densidad + 0.4;
    if (rng_.prob(0.35)) base += rng_.prob(0.5) ? 1 : -1;
    return std::clamp(static_cast<int>(std::lround(base)), std::max(1, P_.npc_min), P_.npc_max + 1);
}

std::vector<int> Constructor::ritmoCompas(int objetivo) {
    if (P_.modo_ritmo == "chops") {
        // Boom bap: «chops» de 1–3 notas seguidos de silencio.
        std::vector<int> r;
        const int nChops = objetivo <= 3 ? 2 : 3;
        std::vector<int> inicios;
        for (int intento = 0; intento < 20 && static_cast<int>(inicios.size()) < nChops; ++intento) {
            std::vector<double> w;
            for (int p = 0; p < 16; p += 2) {
                bool libre = true;
                for (int i : inicios) libre &= std::abs(i - p) >= 4;
                w.push_back(libre ? P_.pos16[static_cast<size_t>(p)] : 0);
            }
            const int k = rng_.elegir(w);
            if (k < 0) break;
            inicios.push_back(2 * k);
        }
        std::sort(inicios.begin(), inicios.end());
        for (size_t c = 0; c < inicios.size(); ++c) {
            const int limite = c + 1 < inicios.size() ? inicios[c + 1] - 1 : 16;
            const int largo = 1 + rng_.elegir({0.35, 0.4, 0.25});
            const int sep = rng_.prob(0.5) ? 1 : 2;
            for (int k = 0; k < largo; ++k) {
                const int p = inicios[c] + k * sep;
                if (p < limite) r.push_back(p);
            }
        }
        if (r.empty()) r.push_back(0);
        return r;
    }

    std::vector<int> mejor;
    int mejorDif = 1000;
    for (int intento = 0; intento < 40; ++intento) {
        std::vector<int> r;
        std::vector<double> w;
        for (int k = 0; k < 8; ++k) w.push_back(P_.pos16[static_cast<size_t>(k)] * (k == 0 ? 2.5 : 1.0) * std::pow(0.7, k));
        int p = rng_.elegir(w);
        if (p < 0) p = 0;
        r.push_back(p);
        while (true) {
            std::vector<int> salto;
            std::vector<double> ws;
            for (const auto& [ioi, peso] : P_.ioi) {
                salto.push_back(ioi);
                const int q = p + ioi;
                double x = peso * (q < 16 ? P_.pos16[static_cast<size_t>(q)] * 2.0 : 1.0);
                if (ioi <= 2) x *= m_.ioiCorto;
                ws.push_back(x);
            }
            const int k = rng_.elegir(ws);
            if (k < 0) break;
            p += salto[static_cast<size_t>(k)];
            if (p >= 16) break;
            r.push_back(p);
        }
        const int dif = std::abs(static_cast<int>(r.size()) - objetivo);
        if (dif < mejorDif) {
            mejorDif = dif;
            mejor = r;
        }
        if (dif == 0) break;
    }
    return mejor;
}

std::vector<int> Constructor::variarRitmo(const std::vector<int>& r, double prob) {
    std::vector<int> v = r;
    for (size_t i = 1; i < v.size(); ++i) {
        if (!rng_.prob(prob)) continue;
        const int d = rng_.prob(0.5) ? 1 : -1;
        const int q = v[i] + d;
        if (q > v[i - 1] && q < 16 && (i + 1 >= v.size() || q < v[i + 1])) v[i] = q;
    }
    if (rng_.prob(prob * 0.5) && v.size() > 2) v.erase(v.begin() + 1 + rng_.entero(static_cast<int>(v.size()) - 1));
    if (rng_.prob(prob * 0.5)) {
        const int q = 2 * rng_.entero(8);
        if (std::find(v.begin(), v.end(), q) == v.end()) v.push_back(q);
    }
    std::sort(v.begin(), v.end());
    v.erase(std::unique(v.begin(), v.end()), v.end());
    return v;
}

// ============================================================ motivo y frases

Motivo Constructor::crearMotivo() {
    Motivo m;
    m.ritmo = ritmoCompas(objetivoDensidad());
    const int k = 2 + rng_.elegir({0.3, 0.4, 0.3});
    m.k = std::max(1, std::min<int>(k, static_cast<int>(m.ritmo.size())));
    NotaE prev;
    for (int j = 0; j < m.k; ++j) {
        const int pos = m.ritmo[static_cast<size_t>(j)];
        const int idx = elegirNota(j == 0 ? nullptr : &prev, pos, j == 0 ? Rol::inicio : Rol::normal, false, nullptr);
        if (j == 0) m.idx0 = idx;
        m.deltas.push_back(idx - m.idx0);
        prev = NotaE{pos, 1, idx, 0, false};
    }
    return m;
}

std::vector<NotaE> Constructor::construirFrase(int compasInicio, int L, const Motivo& mot, bool esB) {
    std::vector<NotaE> out;
    std::vector<int> deltas = mot.deltas;
    std::vector<int> ritmoBase = mot.ritmo;
    int idx0 = mot.idx0;
    if (esB) {
        // Respuesta: el mismo motivo transformado (inversión, secuencia o ritmo movido).
        const int op = rng_.elegir({0.4, 0.4, 0.2});
        if (op == 0) for (auto& d : deltas) d = -d;
        else if (op == 1) idx0 += rng_.prob(0.5) ? 2 : -2;
        else ritmoBase = variarRitmo(ritmoBase, 0.6);
        if (op != 2) ritmoBase = variarRitmo(ritmoBase, 0.25);
    }

    std::optional<NotaE> prev;
    for (int b = 0; b < L; ++b) {
        const int compas = compasInicio + b;
        std::vector<int> r = (b == 0 || L == 1) ? ritmoBase : variarRitmo(ritmoBase, 0.3);
        if (P_.compas_par < 1 && compas % 2 == 1) {
            std::vector<int> f;
            for (size_t i = 0; i < r.size(); ++i)
                if (i == 0 || rng_.prob(P_.compas_par)) f.push_back(r[i]);
            r = f;
        }
        const int kk = std::min<int>(mot.k, static_cast<int>(r.size()));

        // Ancla: la primera nota de la célula cae en una nota del acorde de este compás.
        const int pos0 = compas * 16 + r[0];
        int ancla = idx0;
        if (b > 0 || esB || !delAcorde(midiDe(idx0), pos0)) {
            std::vector<double> w;
            for (int s = -4; s <= 4; ++s) {
                const int i = idx0 + s;
                double x = std::exp(-0.6 * std::abs(s));
                x *= delAcorde(midiDe(i), pos0) ? 3.0 : 0.3;
                if (b > 0 && s == 0) x *= 1.5;  // repetir tal cual también vale
                w.push_back(x);
            }
            ancla = idx0 - 4 + std::max(0, rng_.elegir(w));
        }
        for (int j = 0; j < static_cast<int>(r.size()); ++j) {
            NotaE nt;
            nt.pos = compas * 16 + r[static_cast<size_t>(j)];
            const bool ultima = b == L - 1 && j == static_cast<int>(r.size()) - 1;
            if (j < kk) {
                nt.idx = ancla + deltas[static_cast<size_t>(j)];
            } else {
                int alt = 0;
                nt.idx = elegirNota(prev ? &*prev : nullptr, nt.pos, ultima ? Rol::fin : Rol::normal, true, &alt);
                nt.alt = alt;
            }
            nt.fin = ultima;
            out.push_back(nt);
            prev = nt;
        }
    }
    ajustarRegistro(out);
    return out;
}

void Constructor::ajustarRegistro(std::vector<NotaE>& v) const {
    // Pliega a la octava lo que se sale del rango (nunca se corta una nota).
    for (auto& nt : v) {
        while (nt.idx > idxHi_) nt.idx -= n_;
        while (nt.idx < idxLo_) nt.idx += n_;
        if (midiDe(nt.idx, nt.alt) > hi_ || midiDe(nt.idx, nt.alt) < lo_) nt.alt = 0;
    }
}

void Constructor::adaptarAcordes(std::vector<NotaE>& v) {
    for (auto& nt : v) {
        if (nt.pos % 4 != 0 || delAcorde(midiDe(nt.idx, nt.alt), nt.pos) || !rng_.prob(0.75)) continue;
        for (int d : {1, -1, 2, -2}) {
            const int dd = rng_.prob(0.5) ? d : -d;
            const int i = nt.idx + dd;
            if (i >= idxLo_ && i <= idxHi_ && delAcorde(midiDe(i), nt.pos)) {
                nt.idx = i;
                nt.alt = 0;
                break;
            }
        }
    }
}

void Constructor::variar(std::vector<NotaE>& v, int intensidad, int compasInicio, int L) {
    if (v.size() < 2) return;
    const int fin = (compasInicio + L) * 16;
    int ops = intensidad + (rng_.prob(0.3) ? 1 : 0);
    bool primera = true;
    while (ops-- > 0 && v.size() >= 2) {
        // La primera variación siempre cambia el final (lo que más se oye).
        const int op = primera ? 0 : rng_.elegir({2.0, 1.0, 1.0, 0.7, 0.7, 0.4 * m_.octava});
        primera = false;
        switch (op) {
            case 0: {  // cambiar el final
                const int j = std::min<int>(1 + rng_.entero(3), static_cast<int>(v.size()) - 1);
                for (size_t i = v.size() - static_cast<size_t>(j); i < v.size(); ++i) {
                    int alt = 0;
                    const bool ult = i + 1 == v.size();
                    v[i].idx = elegirNota(&v[i - 1], v[i].pos, ult ? Rol::fin : Rol::normal, true, &alt);
                    v[i].alt = alt;
                }
                break;
            }
            case 1: {  // invertir un fragmento
                if (v.size() < 3) break;
                const size_t s = static_cast<size_t>(rng_.entero(static_cast<int>(v.size()) - 2));
                for (size_t t = s + 1; t < std::min(v.size(), s + 3); ++t) {
                    v[t].idx = v[s].idx - (v[t].idx - v[s].idx);
                    v[t].alt = 0;
                }
                break;
            }
            case 2: {  // desplazar una nota
                const size_t i = 1 + static_cast<size_t>(rng_.entero(static_cast<int>(v.size()) - 1));
                const int q = v[i].pos + (rng_.prob(0.5) ? 1 : -1);
                const bool ok = q > v[i - 1].pos && (i + 1 >= v.size() || q < v[i + 1].pos) && q < fin && q / 16 == v[i].pos / 16;
                if (ok) v[i].pos = q;
                break;
            }
            case 3: {  // quitar una nota
                if (v.size() <= 4) break;
                v.erase(v.begin() + 1 + rng_.entero(static_cast<int>(v.size()) - 2));
                break;
            }
            case 4: {  // añadir una nota de paso
                for (int t = 0; t < 6; ++t) {
                    const size_t i = static_cast<size_t>(rng_.entero(static_cast<int>(v.size()) - 1));
                    const int hueco = v[i + 1].pos - v[i].pos;
                    if (hueco < 3) continue;
                    NotaE nt;
                    nt.pos = v[i].pos + hueco / 2;
                    int alt = 0;
                    nt.idx = elegirNota(&v[i], nt.pos, Rol::normal, true, &alt);
                    nt.alt = alt;
                    v.insert(v.begin() + static_cast<long>(i) + 1, nt);
                    break;
                }
                break;
            }
            default: {  // salto de octava
                const size_t i = static_cast<size_t>(rng_.entero(static_cast<int>(v.size())));
                const int i2 = v[i].idx + (rng_.prob(0.5) ? n_ : -n_);
                if (i2 >= idxLo_ && i2 <= idxHi_) v[i].idx = i2;
                break;
            }
        }
    }
    ajustarRegistro(v);
}

void Constructor::cadencia(std::vector<NotaE>& v, Rol rol, bool respira) {
    if (v.empty()) return;
    if (respira && v.size() > 3) {
        // Respiración: hueco de más de un tiempo al final del bloque.
        const int compasFinal = v.back().pos / 16;
        std::vector<NotaE> f;
        int enCompas = 0;
        for (const auto& nt : v) enCompas += nt.pos / 16 == compasFinal;
        for (const auto& nt : v) {
            if (nt.pos / 16 == compasFinal && nt.pos % 16 >= 11 && enCompas > 1) {
                --enCompas;
                continue;
            }
            f.push_back(nt);
        }
        v = f;
    }
    auto& u = v.back();
    int alt = 0;
    u.idx = elegirNota(v.size() > 1 ? &v[v.size() - 2] : nullptr, u.pos, rol, false, &alt);
    u.alt = alt;
    u.fin = true;
    ajustarRegistro(v);
}

// ============================================================ construcción completa

Melodia Constructor::construir() {
    const int L = d_.bucle;
    const int bloques = kCompases / L;
    std::vector<std::string> forma = d_.forma;
    if (static_cast<int>(forma.size()) != bloques) {
        forma.assign(static_cast<size_t>(bloques), "A");
        if (bloques >= 2) forma.back() = "A'";
    }
    motivoUsado_ = d_.motivo ? *d_.motivo : crearMotivo();

    std::map<char, std::vector<NotaE>> frases;  // posiciones relativas al bloque
    std::vector<NotaE> todo;
    for (int b = 0; b < bloques; ++b) {
        const std::string& letra = forma[static_cast<size_t>(b)];
        const char base = letra.empty() ? 'A' : letra[0];
        const int primas = static_cast<int>(std::count(letra.begin(), letra.end(), '\''));
        const int c0 = b * L;
        std::vector<NotaE> v;
        if (!frases.count(base)) {
            v = construirFrase(c0, L, motivoUsado_, base != 'A');
            std::vector<NotaE> rel = v;
            for (auto& nt : rel) nt.pos -= c0 * 16;
            frases[base] = rel;
        } else {
            v = frases[base];
            for (auto& nt : v) nt.pos += c0 * 16;
            adaptarAcordes(v);
        }
        if (primas > 0) variar(v, primas, c0, L);

        const int compasFinal = c0 + L - 1;
        const bool ultimo = b == bloques - 1;
        const bool finFrase = ultimo || compasFinal == 3;
        Rol rol = Rol::fin;
        if (m_.pregunta) rol = base == 'A' ? Rol::finPregunta : Rol::finRespuesta;
        if (ultimo && !m_.pregunta) rol = Rol::finRespuesta;
        if (finFrase || m_.pregunta) cadencia(v, rol, finFrase && !ultimo && rng_.prob(0.55));
        todo.insert(todo.end(), v.begin(), v.end());
    }

    std::stable_sort(todo.begin(), todo.end(), [](const NotaE& a, const NotaE& b) { return a.pos < b.pos; });
    std::vector<NotaE> limpio;
    for (const auto& nt : todo)
        if (limpio.empty() || nt.pos > limpio.back().pos) limpio.push_back(nt);
    duraciones(limpio);

    Melodia m;
    m.escala = d_.escala;
    m.tonica = pet_.tonica;
    m.acordes = simbolos_;
    for (int h = 0; h < 2 * kCompases; ++h) m.clasesAcorde.push_back(acordeEn(h * 8).clases());
    m.bucle = L;
    m.forma = forma;
    m.notas = aTicks(limpio);
    m.tipoAcorde = d_.tipoAcorde;
    m.voicing = d_.voicing;
    m.ritmoAcordes = d_.ritmoAcordes;
    {
        const auto capa = capaAcordes(m.notas);
        m.notas.insert(m.notas.end(), capa.begin(), capa.end());
        std::stable_sort(m.notas.begin(), m.notas.end(), [](const Nota& a, const Nota& b) {
            return a.inicio != b.inicio ? a.inicio < b.inicio : a.acorde > b.acorde;
        });
    }

    std::string prog;
    for (const auto& s : simbolos_) prog += (prog.empty() ? "" : " – ") + s;
    m.huella.estilo = pet_.estilo;
    m.huella.productor = pet_.productor;
    m.huella.escala = d_.escala;
    m.huella.tonica = pet_.tonica;
    m.huella.progresion = prog;
    for (size_t i = 0; i < limpio.size(); ++i) {
        m.huella.ritmo.push_back(limpio[i].pos);
        if (i > 0) m.huella.intervalos.push_back(midiDe(limpio[i].idx, limpio[i].alt) - midiDe(limpio[i - 1].idx, limpio[i - 1].alt));
    }
    return m;
}

// ============================================================ interpretación

void Constructor::duraciones(std::vector<NotaE>& v) const {
    const double legato = std::clamp(P_.legato * m_.legato, 0.3, 1.0);
    const int tope = P_.npc_def <= 3 ? 12 : 8;
    for (size_t i = 0; i < v.size(); ++i) {
        const int sig = i + 1 < v.size() ? v[i + 1].pos : kCompases * 16;
        const int hueco = std::max(1, sig - v[i].pos);
        int d = std::max(1, static_cast<int>(std::lround(hueco * legato)));
        const int maximo = v[i].fin ? 16 - v[i].pos % 16 + 4 : tope;
        v[i].dur = std::min({d, hueco, std::max(1, maximo)});
    }
}

std::vector<Nota> Constructor::aTicks(const std::vector<NotaE>& v) {
    struct NT {
        Nota n;
        int idx;
        bool fin;
        int tipoAdorno;  // 0 esqueleto, 1 ráfaga, 2 melisma, 3 apoyatura, 4 tresillo
    };
    std::vector<NT> t;
    for (const auto& e : v)
        t.push_back({Nota{e.pos * kSemicorchea, e.dur * kSemicorchea, midiDe(e.idx, e.alt), 0, false}, e.idx, e.fin, 0});

    // Tresillos: un tiempo con dos corcheas pasa a tres corcheas de tresillo.
    const double pTres = std::clamp(P_.tresillos_pct / 100.0 * 2.5, 0.0, 0.5);
    std::vector<NT> conTres;
    for (size_t i = 0; i < t.size(); ++i) {
        const int ini = t[i].n.inicio;
        const bool corcheas = ini % kPPQ == 0 && i + 1 < t.size() && t[i + 1].n.inicio == ini + 2 * kSemicorchea &&
                              (i + 2 >= t.size() || t[i + 2].n.inicio >= ini + kPPQ) && t[i + 1].n.duracion >= 2 * kSemicorchea;
        if (corcheas && rng_.prob(pTres)) {
            const int tr = kPPQ / 3;
            NT a = t[i], c = t[i + 1];
            a.n.duracion = tr;
            const int dInt = c.idx - a.idx;
            int idxM = a.idx + (dInt > 1 ? 1 : dInt < -1 ? -1 : (rng_.prob(0.5) ? 2 : -2));
            if (std::abs(dInt) >= 2 && rng_.prob(0.4)) idxM = a.idx + dInt / 2;
            NT b{Nota{ini + tr, tr, midiDe(idxM), 0, true}, idxM, false, 4};
            const int finC = c.n.inicio + c.n.duracion;
            c.n.inicio = ini + 2 * tr;
            c.n.duracion = finC - c.n.inicio;
            conTres.push_back(a);
            conTres.push_back(b);
            conTres.push_back(c);
            ++i;
        } else {
            conTres.push_back(t[i]);
        }
    }
    t = conTres;

    // Ráfagas: repeticiones rápidas de la misma nota.
    std::vector<NT> conRaf;
    for (const auto& x : t) {
        // Solo pueden llevar ráfaga las notas de al menos una corchea: se compensa la probabilidad.
        const double p = P_.rafaga.prob * m_.rafaga * 1.6;
        if (x.tipoAdorno == 0 && x.n.duracion >= 2 * kSemicorchea && !P_.rafaga.largo.empty() && rng_.prob(p)) {
            int n = rng_.elegir(P_.rafaga.largo);
            const int sep = rng_.prob(P_.rafaga.ioi1) ? kSemicorchea : 2 * kSemicorchea;
            while (n > 1 && n * sep > x.n.duracion) --n;
            if (n >= 2) {
                for (int k = 0; k < n; ++k) {
                    NT y = x;
                    y.n.inicio = x.n.inicio + k * sep;
                    y.n.duracion = k + 1 < n ? sep : x.n.duracion - k * sep;
                    y.n.adorno = k > 0;
                    y.tipoAdorno = k > 0 ? 1 : 0;
                    y.fin = k + 1 == n && x.fin;
                    conRaf.push_back(y);
                }
                continue;
            }
        }
        conRaf.push_back(x);
    }
    t = conRaf;

    // Melisma: carrerilla rápida que llega a la nota final de frase.
    const double pMel = P_.melisma * m_.adornos;
    if (pMel > 0) {
        std::vector<NT> conMel;
        for (size_t i = 0; i < t.size(); ++i) {
            const int corto = kSemicorchea / 2;
            if (t[i].fin && i > 0 && conMel.size() && rng_.prob(pMel)) {
                NT& ant = conMel.back();
                const int hueco = t[i].n.inicio - ant.n.inicio;
                if (hueco >= 4 * corto + kSemicorchea) {
                    const int dir = rng_.prob(0.6) ? 1 : -1;
                    ant.n.duracion = std::min(ant.n.duracion, hueco - 3 * corto);
                    for (int k = 3; k >= 1; --k) {
                        const int idx = t[i].idx + dir * k;
                        conMel.push_back({Nota{t[i].n.inicio - k * corto, corto, midiDe(idx), 0, true}, idx, false, 2});
                    }
                }
            }
            conMel.push_back(t[i]);
        }
        t = conMel;
    }

    // Apoyatura: nota de adorno un semitono por debajo de la 3.ª o la 7.ª en tiempo fuerte.
    const double pApo = P_.apoyatura * m_.adornos;
    if (pApo > 0) {
        std::vector<NT> conApo;
        const int g = kSemicorchea / 2;
        for (size_t i = 0; i < t.size(); ++i) {
            const std::string& paso = pasoDe(t[i].idx);
            const bool objetivo = t[i].tipoAdorno == 0 && t[i].n.inicio % kPPQ == 0 && (paso == "3" || paso == "7");
            if (objetivo && conApo.size() && rng_.prob(pApo)) {
                NT& ant = conApo.back();
                if (t[i].n.inicio - ant.n.inicio >= 2 * g + g) {
                    ant.n.duracion = std::min(ant.n.duracion, t[i].n.inicio - g - ant.n.inicio);
                    conApo.push_back({Nota{t[i].n.inicio - g, g, t[i].n.altura - 1, 0, true}, t[i].idx, false, 3});
                }
            }
            conApo.push_back(t[i]);
        }
        t = conApo;
    }

    // Velocity, swing y humanización.
    const double hf = pet_.humanizar < 0 ? 1.0 : pet_.humanizar;
    const double swing = pet_.swing < 0 ? P_.swing_pct : pet_.swing;
    const double ticksMs = pet_.bpm * kPPQ / 60000.0;
    const double centroVel = 0.5 * (P_.vel_min + P_.vel_max);
    const double amplitud = 0.25 * (P_.vel_max - P_.vel_min);
    std::vector<Nota> out;
    int rafagaK = 0;
    for (auto& x : t) {
        Nota n = x.n;
        const int ini = n.inicio;
        double vel = centroVel + rng_.real(-amplitud, amplitud) * 0.5;
        if (ini % kCompas == 0) vel += P_.vel_acento;
        else if (ini % kPPQ == 0) vel += 0.5 * P_.vel_acento;
        else if (ini % (2 * kSemicorchea) != 0) vel -= 0.5 * P_.vel_acento;
        rafagaK = x.tipoAdorno == 1 ? rafagaK + 1 : 0;
        if (x.tipoAdorno == 1) vel -= 4 + 4 * rafagaK;
        if (x.tipoAdorno == 2) vel -= 8;
        if (x.tipoAdorno == 3) vel -= 12;
        vel += rng_.normal() * P_.hum_vel * hf;
        n.velocity = std::clamp(static_cast<int>(std::lround(vel)), 1, 127);

        int desplaz = 0;
        if (ini % kSemicorchea == 0) {
            if (P_.swing_rejilla == 8) {
                const int retraso = static_cast<int>(std::lround(swing / 100.0 * kPPQ - kPPQ / 2.0));
                const int r = ini % kPPQ;
                if (r >= kPPQ / 2) desplaz = retraso;
                else if (r == kSemicorchea) desplaz = retraso / 2;
            } else {
                const int retraso = static_cast<int>(std::lround(swing / 100.0 * 2 * kSemicorchea - kSemicorchea));
                if (ini % (2 * kSemicorchea) == kSemicorchea) desplaz = retraso;
            }
        }
        desplaz += static_cast<int>(std::lround(rng_.normal() * P_.hum_ms * hf * ticksMs * 0.6 + P_.retraso_ms * hf * ticksMs));
        n.inicio = std::max(0, ini + desplaz);
        n.duracion = std::max(30, n.duracion - std::max(0, desplaz));
        out.push_back(n);
    }

    // Monofónica y dentro de los 8 compases.
    std::stable_sort(out.begin(), out.end(), [](const Nota& a, const Nota& b) { return a.inicio < b.inicio; });
    for (size_t i = 0; i + 1 < out.size(); ++i) {
        if (out[i + 1].inicio <= out[i].inicio) out[i + 1].inicio = out[i].inicio + 30;
        out[i].duracion = std::max(30, std::min(out[i].duracion, out[i + 1].inicio - out[i].inicio));
    }
    const int finTotal = kCompases * kCompas;
    std::vector<Nota> dentro;
    for (auto& n : out) {
        if (n.inicio >= finTotal - 30) continue;
        n.duracion = std::min(n.duracion, finTotal - n.inicio);
        dentro.push_back(n);
    }
    return dentro;
}

// ============================================================ modo acordes

namespace {

// Golpes de cada ritmo de acordes, en semicorcheas desde el inicio del acorde: {posición, duración}.
const std::map<std::string, std::vector<std::pair<int, int>>>& patronesAcorde() {
    static const std::map<std::string, std::vector<std::pair<int, int>>> r = {
        {"sostenido", {{0, 16}}},
        {"pulso", {{0, 7}, {8, 7}}},
        {"charleston", {{0, 5}, {6, 9}}},
        {"empujado", {{-2, 18}}},
        {"gospel", {{0, 4}, {4, 3}, {12, 3}}},
        {"shuffle", {{0, 5}, {6, 2}, {8, 5}, {14, 2}}},
        {"golpes", {{0, 3}, {10, 4}}},
    };
    return r;
}

const std::vector<std::vector<int>>& contornos() {
    static const std::vector<std::vector<int>> c = {
        {0, 1, 2, 3, 4, 5}, {3, 2, 1, 0, 1, 2}, {0, 2, 1, 3, 2, 4}, {0, 1, 2, 1, 0, 1},
        {2, 1, 0, 1, 2, 3}, {0, 2, 4, 3, 2, 1}, {1, 0, 2, 1, 3, 2}};
    return c;
}

}  // namespace

Melodia Constructor::construirAcordes(const std::string& caracter) {
    const CapaAcordes& C = P_.acordes;
    const Complemento& K = P_.complemento;
    const double hf = pet_.humanizar < 0 ? 1.0 : pet_.humanizar;
    const double swing = pet_.swing < 0 ? P_.swing_pct : pet_.swing;
    const double ticksMs = pet_.bpm * kPPQ / 60000.0;
    const int total = kCompases * kCompas;

    // Swing + humanización de un ataque en la rejilla.
    auto aTiempo = [&](int tick, double factor) {
        int t = tick;
        if (tick % kSemicorchea == 0) {
            if (P_.swing_rejilla == 8) {
                if (tick % kPPQ >= kPPQ / 2) t += static_cast<int>(std::lround(swing / 100.0 * kPPQ - kPPQ / 2.0));
            } else if (tick % (2 * kSemicorchea) == kSemicorchea) {
                t += static_cast<int>(std::lround(swing / 100.0 * 2 * kSemicorchea - kSemicorchea));
            }
        }
        t += static_cast<int>(std::lround(rng_.normal() * P_.hum_ms * hf * ticksMs * factor + P_.retraso_ms * hf * ticksMs));
        return std::clamp(t, 0, total - 30);
    };

    // ---------------------------------------------------------------- 1. ritmo de los acordes según el carácter
    std::string ritmo = d_.ritmoAcordes;
    std::string arpegio;  // vacío = acordes en bloque
    if (caracter == "Sostenida") {
        ritmo = C.ritmos.count("empujado") && rng_.prob(0.4) ? "empujado" : "sostenido";
    } else if (caracter == "Rítmica") {
        std::map<std::string, double> w;
        for (const auto& [k, p] : C.ritmos)
            if (k != "sostenido" && k != "empujado") w[k] = p;
        ritmo = w.empty() ? "pulso" : rng_.elegir(w);
    } else if (caracter == "Arpegiada") {
        arpegio = rng_.elegir(P_.arpegios);
    }

    // ---------------------------------------------------------------- 2. tramos y voicings
    struct Tramo {
        int pos, largo;
        const Acorde* a;
        std::vector<int> voz;
    };
    std::vector<Tramo> tramos;
    const bool unir = arpegio.empty() && (ritmo == "sostenido" || ritmo == "empujado");
    for (int c = 0; c < kCompases; ++c) {
        const auto& v = acordes_[static_cast<size_t>(c)];
        const int largo = v.size() > 1 ? 8 : 16;
        for (size_t k = 0; k < v.size() && k < 2; ++k) {
            const Acorde* a = &v[k];
            const int pos = c * 16 + static_cast<int>(k) * 8;
            if (unir && !tramos.empty() && tramos.back().a->clases() == a->clases() && tramos.back().largo + largo <= 32 &&
                pos % 32 != 0) {
                tramos.back().largo += largo;
                continue;
            }
            tramos.push_back({pos, largo, a, {}});
        }
    }
    double centro = -1;
    for (auto& t : tramos) {
        OpcionesVoicing o;
        o.estilo = d_.voicing;
        o.notas = d_.notasAcorde;
        o.lo = C.reg_lo;
        o.hi = C.reg_hi;
        o.centroPrevio = centro;
        t.voz = voicing(*t.a, pet_.tonica, o);
        centro = 0;
        for (int x : t.voz) centro += x;
        centro /= std::max<size_t>(1, t.voz.size());
    }

    // Dinámica de frase: crece en cada mitad (compases 1–4 y 5–8).
    auto dinamica = [&](int tick) { return 3.0 * ((tick / kCompas) % 4) - 4.0; };

    std::vector<Nota> out;
    // ---------------------------------------------------------------- 3. acordes en bloque o arpegiados
    for (const auto& t : tramos) {
        if (t.voz.empty()) continue;
        if (arpegio.empty() || arpegio == "rodado") {
            const auto it = patronesAcorde().find(ritmo);
            const auto& patron = arpegio == "rodado" || it == patronesAcorde().end() ? patronesAcorde().at("sostenido") : it->second;
            for (const auto& [p0, d0] : patron) {
                for (int off = 0; off < t.largo; off += 16) {
                    int p = p0 + off;
                    if (p0 < 0 && off > 0) p = off;  // la anticipación solo al entrar el acorde
                    if (p >= t.largo) continue;
                    int pos = t.pos + p;
                    int dur = std::min(d0 - (p0 < 0 && p == off ? -p0 : 0), t.largo - p);
                    if (pos < 0) {  // el primer acorde no se puede adelantar: entra en el tiempo 1
                        dur += pos;
                        pos = 0;
                    }
                    if (dur <= 0) continue;
                    const int tick = aTiempo(pos * kSemicorchea, 0.4);
                    const double vel = rng_.real(C.vel_min, C.vel_max) + (pos % 16 == 0 ? 4 : 0) + dinamica(pos * kSemicorchea);
                    const double paso = arpegio == "rodado" ? rng_.real(35, 60) : rng_.real(2, 7);  // rodado: acorde abierto despacio
                    for (size_t k = 0; k < t.voz.size(); ++k) {
                        Nota n;
                        n.acorde = true;
                        n.altura = t.voz[k];
                        const int ras = static_cast<int>(std::lround(k * paso * ticksMs * hf));
                        n.inicio = std::clamp(tick + ras, 0, total - 30);
                        n.duracion = std::max(30, dur * kSemicorchea - ras);
                        n.velocity = std::clamp(static_cast<int>(std::lround(vel - 3.0 * k + rng_.normal() * 3 * hf)), 1, 127);
                        out.push_back(n);
                    }
                }
            }
        } else {
            // Acorde arpegiado: las notas del voicing una detrás de otra, dejándolas sonar (pedal).
            const int paso = arpegio == "arp16" ? kSemicorchea : arpegio == "tresillo" ? kPPQ / 3 : 2 * kSemicorchea;
            const int n = static_cast<int>(t.voz.size());
            std::vector<int> orden;  // arriba y abajo: 0 1 2 3 2 1
            for (int k = 0; k < n; ++k) orden.push_back(k);
            for (int k = n - 2; k >= 1; --k) orden.push_back(k);
            const int ini = t.pos * kSemicorchea, fin = (t.pos + t.largo) * kSemicorchea;
            int i = 0;
            for (int tick = ini; tick < fin; tick += paso, ++i) {
                Nota nt;
                nt.acorde = true;
                const size_t o = static_cast<size_t>(i) % orden.size();
                nt.altura = t.voz[static_cast<size_t>(orden[o])];
                // Deja sonar la nota hasta que vuelve a tocarse (como con pedal), sin solaparse consigo misma.
                int vuelve = 1;
                while (vuelve < static_cast<int>(orden.size()) && orden[(o + static_cast<size_t>(vuelve)) % orden.size()] != orden[o]) ++vuelve;
                nt.inicio = aTiempo(tick, 0.3);
                nt.duracion = std::max(30, std::min({fin - tick, 4 * paso, vuelve * paso - 20}));
                const double acento = (tick % kPPQ == 0) ? 6 : 0;
                nt.velocity = std::clamp(static_cast<int>(std::lround(rng_.real(C.vel_min, C.vel_max) + acento + dinamica(tick))), 1, 127);
                out.push_back(nt);
            }
        }
    }
    // Cada golpe en bloque corta el anterior (los arpegios dejan sonar).
    if (arpegio.empty() || arpegio == "rodado") {
        std::vector<int> ataques;
        for (const auto& n : out) ataques.push_back(n.inicio);
        std::sort(ataques.begin(), ataques.end());
        for (auto& n : out) {
            const auto sig = std::upper_bound(ataques.begin(), ataques.end(), n.inicio + (arpegio == "rodado" ? 400 : 40));
            int fin = n.inicio + n.duracion;
            if (sig != ataques.end()) fin = std::min(fin, *sig - 10);
            n.duracion = std::max(30, std::min(fin, total) - n.inicio);
        }
    }

    // Ninguna nota se solapa con su propia repetición (en FL se cortaría).
    {
        std::vector<Nota*> v;
        for (auto& n : out) v.push_back(&n);
        std::sort(v.begin(), v.end(), [](const Nota* a, const Nota* b) { return a->altura != b->altura ? a->altura < b->altura : a->inicio < b->inicio; });
        for (size_t i = 0; i + 1 < v.size(); ++i)
            if (v[i]->altura == v[i + 1]->altura && v[i]->inicio + v[i]->duracion > v[i + 1]->inicio - 5)
                v[i]->duracion = std::max(20, v[i + 1]->inicio - v[i]->inicio - 10);
        for (auto& n : out) n.duracion = std::max(1, std::min(n.duracion, total - n.inicio));  // dentro de los 8 compases
    }

    // ---------------------------------------------------------------- 4. notas complementarias por encima
    // La figura (ritmo + contorno) es el motivo: se repite en cada compás, adaptada al acorde, y varía en 4 y 8.
    Figura fig;
    if (d_.figura) {
        fig = *d_.figura;
    } else {
        std::vector<double> w;
        for (const auto& f : K.figuras) w.push_back(f.second);
        fig.figura = std::max(0, rng_.elegir(w));
        fig.contorno = contornos()[static_cast<size_t>(rng_.entero(static_cast<int>(contornos().size())))];
        fig.inicio = K.inicio.empty() ? 0 : rng_.elegir(K.inicio);
        fig.base = rng_.entero(2);
    }
    figuraUsada_ = fig;
    const std::vector<int>& ritmoFig = K.figuras.at(static_cast<size_t>(fig.figura)).first;

    std::vector<bool> activo(kCompases, false);
    if (caracter == "Sostenida") {
        activo[3] = activo[7] = true;
    } else if (caracter == "Rítmica") {
        activo[7] = true;
    } else if (caracter == "Arpegiada") {
        // Los acordes ya van arpegiados.
    } else if (caracter == "Pregunta-resp.") {
        for (int c = 0; c < kCompases; ++c) activo[static_cast<size_t>(c)] = true;
    } else {  // Con adornos
        for (int c = 0; c < kCompases; ++c) activo[static_cast<size_t>(c)] = rng_.prob(K.densidad);
        activo[3] = activo[7] = true;
    }

    auto tramoEn = [&](int pos) -> const Tramo& {
        for (const auto& t : tramos)
            if (pos >= t.pos && pos < t.pos + t.largo) return t;
        return tramos.back();
    };
    std::vector<Nota> comp;
    for (int c = 0; c < kCompases; ++c) {
        if (!activo[static_cast<size_t>(c)]) continue;
        const bool cierre = c == 3 || c == 7;
        const bool respuesta = caracter == "Pregunta-resp." && c % 2 == 1;
        std::vector<int> contorno = fig.contorno;
        if (respuesta) {  // la respuesta invierte el contorno
            const int mx = *std::max_element(contorno.begin(), contorno.end());
            for (auto& x : contorno) x = mx - x;
        }
        if (cierre && !respuesta && rng_.prob(0.6)) std::reverse(contorno.begin(), contorno.end());
        int inicio = fig.inicio;
        // En los cierres, la figura entra más tarde para rematar el compás.
        if (cierre && inicio < 8) inicio = 8;
        for (size_t k = 0; k < ritmoFig.size(); ++k) {
            const int tickRel = inicio * kSemicorchea + ritmoFig[k];
            if (tickRel >= kCompas) break;
            const int tick = c * kCompas + tickRel;
            const Tramo& t = tramoEn(tick / kSemicorchea);
            // Escalera: notas del acorde por encima del voicing.
            const int techo = t.voz.empty() ? 60 : t.voz.back();
            const auto clases = t.a->clases();
            std::vector<int> esc;
            for (int m = techo + 1; m <= std::min(techo + K.rango + 12, 100); ++m)
                if (std::find(clases.begin(), clases.end(), ((m - pet_.tonica) % 12 + 12) % 12) != clases.end()) esc.push_back(m);
            if (esc.empty()) continue;
            int i = fig.base + contorno[k % contorno.size()];
            i = std::clamp(i, 0, static_cast<int>(esc.size()) - 1);
            // Más allá del rango, la figura se pliega una octava abajo en vez de repetir la nota de arriba.
            while (i > 0 && esc[static_cast<size_t>(i)] - techo > K.rango + 5 && i >= 3) i -= 3;
            int altura = esc[static_cast<size_t>(i)];
            const bool ultima = k + 1 == ritmoFig.size() || inicio * kSemicorchea + ritmoFig[k + 1] >= kCompas;
            // Nota de paso de la escala (no en la primera ni en la última).
            if (k > 0 && !ultima && rng_.prob(K.paso_escala) && i + 1 < static_cast<int>(esc.size())) {
                for (int m = altura + 1; m < esc[static_cast<size_t>(i + 1)]; ++m) {
                    const int pc = ((m - pet_.tonica) % 12 + 12) % 12;
                    if (std::find(E_.notas.begin(), E_.notas.end(), pc) != E_.notas.end()) {
                        altura = m;
                        break;
                    }
                }
            }
            // La respuesta y los cierres terminan en la fundamental o la 3.ª del acorde.
            if (ultima && (respuesta || cierre)) {
                const int raiz = (pet_.tonica + t.a->raiz) % 12;
                for (int m : esc)
                    if (m % 12 == raiz) {
                        altura = m;
                        break;
                    }
            }
            Nota n;
            n.inicio = aTiempo(tick, 0.6);
            n.altura = altura;
            const double vel = rng_.real(K.vel_min, K.vel_max) + (k == 0 ? 6 : -1.5 * static_cast<double>(k)) + dinamica(tick);
            n.velocity = std::clamp(static_cast<int>(std::lround(vel + rng_.normal() * P_.hum_vel * hf * 0.5)), 1, 127);
            const int sig = ultima ? kCompas : inicio * kSemicorchea + ritmoFig[k + 1];
            const int hueco = sig - (inicio * kSemicorchea + ritmoFig[k]);
            n.duracion = std::max(60, static_cast<int>(std::lround((ultima ? std::max(hueco, 2 * kSemicorchea) : hueco) * K.legato)));
            comp.push_back(n);
        }
    }
    std::sort(comp.begin(), comp.end(), [](const Nota& a, const Nota& b) { return a.inicio < b.inicio; });
    for (size_t i = 0; i + 1 < comp.size(); ++i)
        comp[i].duracion = std::max(30, std::min(comp[i].duracion, comp[i + 1].inicio - comp[i].inicio));
    for (auto& n : comp) n.duracion = std::min(n.duracion, total - n.inicio);

    // ---------------------------------------------------------------- 5. resultado y huella
    Melodia m;
    m.escala = d_.escala;
    m.tonica = pet_.tonica;
    m.acordes = simbolos_;
    for (int h = 0; h < 2 * kCompases; ++h) m.clasesAcorde.push_back(acordeEn(h * 8).clases());
    m.bucle = 0;
    m.forma = {};
    m.tipoAcorde = d_.tipoAcorde;
    m.voicing = d_.voicing;
    m.ritmoAcordes = arpegio.empty() ? ritmo : "arpegio " + arpegio;
    m.notas = out;
    m.notas.insert(m.notas.end(), comp.begin(), comp.end());
    std::stable_sort(m.notas.begin(), m.notas.end(), [](const Nota& a, const Nota& b) { return a.inicio < b.inicio; });

    std::string prog;
    for (const auto& s : simbolos_) prog += (prog.empty() ? "" : " – ") + s;
    m.huella.estilo = pet_.estilo;
    m.huella.productor = pet_.productor;
    m.huella.escala = d_.escala + "|" + d_.tipoAcorde + "|" + m.ritmoAcordes;
    m.huella.tonica = pet_.tonica;
    m.huella.progresion = prog;
    std::vector<int> pos;
    for (const auto& n : comp) pos.push_back(static_cast<int>(std::lround(static_cast<double>(n.inicio) / kSemicorchea)));
    for (const auto& n : out) pos.push_back(static_cast<int>(std::lround(static_cast<double>(n.inicio) / kSemicorchea)));
    std::sort(pos.begin(), pos.end());
    pos.erase(std::unique(pos.begin(), pos.end()), pos.end());
    m.huella.ritmo = pos;
    int ant = -1;
    for (const auto& t : tramos) {  // movimiento de la voz de arriba de los acordes
        if (t.voz.empty()) continue;
        if (ant >= 0) m.huella.intervalos.push_back(t.voz.back() - ant);
        ant = t.voz.back();
    }
    for (size_t i = 1; i < comp.size(); ++i) m.huella.intervalos.push_back(100 + comp[i].altura - comp[i - 1].altura);
    return m;
}

// ============================================================ capa de acordes

std::vector<Nota> Constructor::capaAcordes(const std::vector<Nota>& melodia) {
    // Golpes de cada ritmo, en semicorcheas desde el inicio del acorde: {posición, duración}.
    static const std::map<std::string, std::vector<std::pair<int, int>>> ritmos = {
        {"sostenido", {{0, 16}}},
        {"pulso", {{0, 7}, {8, 7}}},
        {"charleston", {{0, 5}, {6, 9}}},        // 1 y el «y» del 2 (comping de jazz)
        {"empujado", {{-2, 18}}},                // entra una corchea antes (neo soul)
        {"gospel", {{0, 4}, {4, 3}, {12, 3}}},   // 1, y golpes en 2 y 4 (soul)
        {"shuffle", {{0, 5}, {6, 2}, {8, 5}, {14, 2}}},
        {"golpes", {{0, 3}, {10, 4}}},           // golpes cortos (boom bap)
    };
    const auto it = ritmos.find(d_.ritmoAcordes);
    const auto& patron = it == ritmos.end() ? ritmos.at("sostenido") : it->second;
    const CapaAcordes& C = P_.acordes;
    const double hf = pet_.humanizar < 0 ? 1.0 : pet_.humanizar;
    const double swing = pet_.swing < 0 ? P_.swing_pct : pet_.swing;
    const double ticksMs = pet_.bpm * kPPQ / 60000.0;
    const int total = kCompases * kCompas;

    // Tramos de acorde (uno o dos por compás). Los sostenidos iguales seguidos se unen (hasta 2 compases).
    struct Tramo { int pos, largo; const Acorde* a; };
    std::vector<Tramo> tramos;
    for (int c = 0; c < kCompases; ++c) {
        const auto& v = acordes_[static_cast<size_t>(c)];
        const int largo = v.size() > 1 ? 8 : 16;
        for (size_t k = 0; k < v.size() && k < 2; ++k) {
            const Acorde* a = &v[k];
            const int pos = c * 16 + static_cast<int>(k) * 8;
            if ((d_.ritmoAcordes == "sostenido" || d_.ritmoAcordes == "empujado") && !tramos.empty() &&
                tramos.back().a->simbolo == a->simbolo && tramos.back().a->clases() == a->clases() &&
                tramos.back().largo + largo <= 32 && pos % 32 != 0) {
                tramos.back().largo += largo;
                continue;
            }
            tramos.push_back({pos, largo, a});
        }
    }

    std::vector<Nota> out;
    double centro = -1;
    for (const auto& t : tramos) {
        // Techo: la nota de melodía más grave que suena durante el tramo.
        const int ini = t.pos * kSemicorchea, fin = (t.pos + t.largo) * kSemicorchea;
        int techo = 128;
        for (const auto& n : melodia)
            if (n.inicio < fin && n.inicio + n.duracion > ini) techo = std::min(techo, n.altura);
        OpcionesVoicing o;
        o.estilo = d_.voicing;
        o.notas = d_.notasAcorde;
        o.lo = C.reg_lo;
        o.hi = C.reg_hi;
        o.techo = techo;
        o.centroPrevio = centro;
        const std::vector<int> voz = voicing(*t.a, pet_.tonica, o);
        if (voz.empty()) continue;
        centro = 0;
        for (int x : voz) centro += x;
        centro /= static_cast<double>(voz.size());

        for (const auto& [p0, d0] : patron) {
            // El patrón se repite cada compás dentro del tramo.
            for (int off = 0; off < t.largo; off += 16) {
                int p = p0 + off;
                if (p0 < 0 && (t.pos + off == 0 || off > 0)) p = off;  // anticipación solo al entrar el acorde
                if (p >= t.largo || p < -2) continue;
                const int dur = std::min(d0 - (p0 < 0 && p == off ? -p0 : 0), t.largo - p);
                if (dur <= 0) continue;
                const int pos = t.pos + p;
                if (pos < 0) continue;
                int tick = pos * kSemicorchea;
                // Swing como la melodía.
                if (P_.swing_rejilla == 8) {
                    const int retraso = static_cast<int>(std::lround(swing / 100.0 * kPPQ - kPPQ / 2.0));
                    if (tick % kPPQ >= kPPQ / 2) tick += retraso;
                } else if (tick % (2 * kSemicorchea) == kSemicorchea) {
                    tick += static_cast<int>(std::lround(swing / 100.0 * 2 * kSemicorchea - kSemicorchea));
                }
                const int humano = static_cast<int>(std::lround(rng_.normal() * P_.hum_ms * hf * ticksMs * 0.4 + P_.retraso_ms * hf * ticksMs));
                const double vel = rng_.real(C.vel_min, C.vel_max) + (pos % 16 == 0 ? 4 : 0);
                for (size_t k = 0; k < voz.size(); ++k) {
                    Nota n;
                    n.acorde = true;
                    n.altura = voz[k];
                    // Arpegiado mínimo, de grave a agudo (unos ms), como una mano en el piano.
                    const int rasgueo = static_cast<int>(std::lround(k * rng_.real(2, 7) * ticksMs * hf));
                    n.inicio = std::clamp(tick + humano + rasgueo, 0, total - 30);
                    n.duracion = std::max(30, dur * kSemicorchea - rasgueo);
                    n.velocity = std::clamp(static_cast<int>(std::lround(vel - 3.0 * k + rng_.normal() * 3 * hf)), 1, 127);
                    out.push_back(n);
                }
            }
        }
    }
    // Cada golpe corta el anterior y nada pasa de los 8 compases.
    std::vector<int> ataques;
    for (const auto& n : out) ataques.push_back(n.inicio);
    std::sort(ataques.begin(), ataques.end());
    for (auto& n : out) {
        const auto sig = std::upper_bound(ataques.begin(), ataques.end(), n.inicio + 40);  // las del mismo golpe no cuentan
        int fin = n.inicio + n.duracion;
        if (sig != ataques.end()) fin = std::min(fin, *sig - 10);
        fin = std::min(fin, total);
        n.duracion = std::max(30, fin - n.inicio);
    }
    return out;
}

}  // namespace

// ============================================================ Generador

Resultado Generador::generar(const Peticion& pet, Historial* historial) const {
    Resultado res;
    res.perfil = reglas_.resolver(pet.estilo, pet.productor);
    const Perfil& P = res.perfil;
    if (pet.tonica < 0 || pet.tonica > 11) throw std::invalid_argument("Tónica fuera de 0..11");
    if (pet.escala != "auto") reglas_.escala(pet.escala);  // valida

    // Tempo de FL frente al rango del perfil.
    res.bpm_efectivo = pet.bpm;
    auto dentro = [&](double b) { return b >= P.tempo_min - 0.5 && b <= P.tempo_max + 0.5; };
    if (!dentro(pet.bpm)) {
        if (dentro(pet.bpm * 2)) res.bpm_efectivo = pet.bpm * 2;
        else if (dentro(pet.bpm / 2)) res.bpm_efectivo = pet.bpm / 2;
        else
            res.aviso = "El tempo del proyecto (" + std::to_string(static_cast<int>(std::lround(pet.bpm))) +
                        " BPM) cae fuera del rango de " + P.nombre + " (" +
                        std::to_string(static_cast<int>(P.tempo_min)) + "–" + std::to_string(static_cast<int>(P.tempo_max)) +
                        " BPM). Se genera igual.";
    }

    const double v = std::clamp(pet.variedad, 0.0, 1.0);
    const double fuerza = 0.35 + 0.65 * v;
    const double maxParecidoOpciones = 0.92 - 0.42 * v;

    auto escalaNueva = [&](Aleatorio& r) {
        if (pet.escala != "auto") return pet.escala;
        std::map<std::string, double> w;
        for (const auto& [e, p] : P.escalas)
            if (reglas_.escalas.count(e)) w[e] = p;
        if (w.empty()) return std::string("menor_natural");
        return r.elegir(w);
    };
    auto progresionNueva = [&](Aleatorio& r, const std::string& esc) {
        std::vector<double> w;
        bool alguna = false;
        for (const auto& pr : P.progresiones) {
            // En el modo acordes, la progresión tiene que moverse: fuera las de un solo acorde. [REVISAR]
            if (pet.modo != "linea" && std::all_of(pr.acordes.begin(), pr.acordes.end(), [&](const std::string& x) { return x == pr.acordes.front(); })) {
                w.push_back(0);
                continue;
            }
            bool ok;
            if (!pr.escalas.empty()) ok = std::find(pr.escalas.begin(), pr.escalas.end(), esc) != pr.escalas.end();
            else ok = leerAcorde(pr.acordes.front()).menor == reglas_.esFamiliaMenor(esc);
            w.push_back(ok ? pr.peso : 0);
            alguna |= ok;
        }
        if (!alguna)
            for (size_t i = 0; i < w.size(); ++i)
                if (w[i] == 0 && (pet.modo == "linea" || !std::all_of(P.progresiones[i].acordes.begin(), P.progresiones[i].acordes.end(),
                                                                       [&](const std::string& x) { return x == P.progresiones[i].acordes.front(); })))
                    w[i] = P.progresiones[i].peso;
        return std::max(0, r.elegir(w));
    };
    auto bucleNuevo = [&](Aleatorio& r, bool pregunta) {
        std::map<int, double> w = P.bucle;
        if (pregunta) w = {{2, 0.6}, {4, 0.4}};
        int L = w.empty() ? 2 : r.elegir(w);
        if (L != 1 && L != 2 && L != 4) L = 4;  // bucle de 8: dos bloques de 4 (A B)
        return L;
    };
    auto formaNueva = [&](Aleatorio& r, int L, bool pregunta, bool bucle8) -> std::vector<std::string> {
        if (pregunta) return L == 2 ? std::vector<std::string>{"A", "B", "A", "B'"} : std::vector<std::string>{"A", "B"};
        const auto it = P.formas.find(L);
        if (it != P.formas.end() && !it->second.empty()) {
            std::vector<double> w;
            for (const auto& f : it->second) w.push_back(f.peso);
            return it->second[static_cast<size_t>(std::max(0, r.elegir(w)))].bloques;
        }
        if (L == 1) return {"A", "A", "A", "A'", "A", "A", "A", "A''"};
        if (L == 2) return r.prob(0.7) ? std::vector<std::string>{"A", "A'", "A", "A''"} : std::vector<std::string>{"A", "B", "A", "B'"};
        if (bucle8 || r.prob(0.3)) return {"A", "B"};
        return {"A", "A'"};
    };
    auto elegirTexto = [&](Aleatorio& r, const std::map<std::string, double>& w, const std::string& def) {
        return w.empty() ? def : r.elegir(w);
    };

    std::optional<Decisiones> base;
    std::vector<Huella> aceptadas;

    for (int o = 0; o < kOpciones; ++o) {
        const std::string caracter = reglas_.caracteres.size() == kOpciones ? reglas_.caracteres[static_cast<size_t>(o)] : "Cantable";
        const Mods mods = modsCaracter(caracter, fuerza);

        std::optional<Melodia> mejor;
        Decisiones mejorD;
        double mejorPena = 1e18;
        for (int intento = 0; intento < 28; ++intento) {
            Aleatorio rng(Aleatorio::derivar(pet.semilla, static_cast<uint64_t>(o) + 1, static_cast<uint64_t>(intento)));

            // Decisiones: con variedad baja se reutilizan las de la primera opción.
            Decisiones d;
            const bool reusar = base.has_value();
            const double pNueva = intento > 6 ? std::max(v, 0.5) : v;
            d.escala = reusar && !rng.prob(pNueva) ? base->escala : escalaNueva(rng);
            d.progresion = reusar && d.escala == base->escala && !rng.prob(0.3 + 0.7 * pNueva) ? base->progresion : progresionNueva(rng, d.escala);
            // El color de los acordes cambia más entre opciones que la idea melódica.
            if (reusar && !rng.prob(0.4 + 0.6 * pNueva)) {
                d.tipoAcorde = base->tipoAcorde;
                d.voicing = base->voicing;
                d.ritmoAcordes = base->ritmoAcordes;
                d.notasAcorde = base->notasAcorde;
            } else {
                d.tipoAcorde = elegirTexto(rng, P.extensiones, "triada");
                d.voicing = d.tipoAcorde == "quinta" ? "quinta" : elegirTexto(rng, P.acordes.voicings, "cerrado");
                if (d.voicing == "quinta" && d.tipoAcorde != "quinta") d.voicing = "cerrado";
                d.ritmoAcordes = elegirTexto(rng, P.acordes.ritmos, "sostenido");
                d.notasAcorde = rng.entero(P.acordes.notas_min, std::max(P.acordes.notas_min, P.acordes.notas_max));
            }
            if (reusar && !mods.pregunta && !rng.prob(pNueva)) {
                d.bucle = base->bucle;
                d.forma = base->forma;
            } else {
                const bool b8 = !mods.pregunta && rng.prob(P.bucle.count(8) ? P.bucle.at(8) : 0);
                d.bucle = b8 ? 4 : bucleNuevo(rng, mods.pregunta);
                d.forma = formaNueva(rng, d.bucle, mods.pregunta, b8);
            }
            if (reusar && base->motivo && !rng.prob(pNueva)) d.motivo = base->motivo;
            if (reusar && base->figura && !rng.prob(pNueva)) d.figura = base->figura;

            const bool modoAcordes = pet.modo != "linea";
            Constructor c(reglas_, P, pet, d, mods, rng);
            Melodia m = modoAcordes ? c.construirAcordes(caracter) : c.construir();
            m.caracter = caracter;

            // Pena: repetición del historial, parecido entre opciones y calidad frente al perfil.
            double pena = 0;
            if (historial && historial->contiene(m.huella, 0.8)) pena += 1000;
            for (const auto& h : aceptadas) {
                const double s = parecido(h, m.huella);
                if (h.clave() == m.huella.clave()) pena += 1000;
                if (s > maxParecidoOpciones) pena += 100 * (s - maxParecidoOpciones) + 10;
            }
            // Calidad del esqueleto: densidad dentro de lo razonable.
            int total = 0;
            std::map<int, int> porCompas;
            for (const auto& n : m.notas) {
                if (n.adorno || n.acorde) continue;  // solo el esqueleto de la melodía
                ++total;
                ++porCompas[n.inicio / kCompas];
            }
            const double npc = porCompas.empty() ? 0 : static_cast<double>(total) / static_cast<double>(porCompas.size());
            if (!modoAcordes && (npc < P.npc_min * 0.6 || npc > P.npc_max * 1.5)) pena += 5;
            if (!modoAcordes && total < 6) pena += 20;

            if (pena < mejorPena) {
                mejorPena = pena;
                mejor = m;
                mejorD = d;
                if (modoAcordes) mejorD.figura = c.figura();
                else mejorD.motivo = c.motivo();
            }
            if (pena == 0) break;
        }
        // Las decisiones de la primera opción (incluido su motivo) son la idea base de las demás.
        if (o == 0) base = mejorD;
        aceptadas.push_back(mejor->huella);
        res.opciones.push_back(*mejor);
    }

    if (historial)
        for (const auto& m : res.opciones) historial->anadir(m.huella);
    return res;
}

}  // namespace pmidi
