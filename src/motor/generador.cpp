// Motor de P.Midi: solo acordes con la estructura 4 + 4 de los MIDI de P.P. Sigue la maqueta v6
// (analisis/prototipo/maqueta_v6.py), aprobada por P.P. el 21 dic. 2026.
//
// 1. Patrón A de 4 compases con una forma de P.P. (AAAA, AABB, ABAB...). AAAA pesa poco y las formas con
//    3 o 4 acordes distintos pesan más (v6). Grados por las transiciones de P.P.; tipo de acorde por grado.
// 2. A′ (compases 5–8): copia de A con una variación medida (otro grado, compás 8, compases 7–8, color).
//    Nunca es una copia exacta.
// 3. Compases partidos en dos acordes: se deciden en A y se copian en A′. Ningún acorde pasa de 8 tiempos y
//    una mitad con 2 acordes los reparte por igual.
// 4. Ritmo: patrón base en los compases impares, una variante en los pares y un remate en el compás 8.
//    La opción 1 lleva un ritmo amplio (pocos golpes largos).
// 5. Voicings abiertos con notas comunes; el mismo acorde repite voicing, y en A′ puede cambiar de inversión.

#include "generador.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <map>
#include <set>
#include <sstream>
#include <stdexcept>

#include "aleatorio.h"
#include "informe.h"
#include "puntuacion.h"
#include "teoria.h"

namespace pmidi {

namespace {

struct Ac {
    std::string grado, tipo;
    std::string clave() const { return grado + ":" + tipo; }
};
using Compases = std::vector<Ac>;

struct Golpe {
    double t, d;  // tiempos dentro del compás
};
using Patron = std::vector<Golpe>;

int divSuelo(int a, int b) { return a >= 0 ? a / b : -((-a + b - 1) / b); }

// Ajusta cada duración para que no pase del golpe siguiente (ni del final del compás).
Patron recortar(Patron g) {
    std::sort(g.begin(), g.end(), [](const Golpe& a, const Golpe& b) { return a.t < b.t; });
    for (size_t i = 0; i < g.size(); ++i) g[i].d = std::min(g[i].d, (i + 1 < g.size() ? g[i + 1].t : 4.0) - g[i].t);
    return g;
}

bool lejos(const Patron& g, double t, int salvo = -1) {
    for (size_t i = 0; i < g.size(); ++i)
        if (static_cast<int>(i) != salvo && std::abs(t - g[i].t) <= 0.4) return false;
    return true;
}

std::pair<std::string, std::string> partirCambio(const std::string& c) {
    const std::string flecha = " → ";
    const auto p = c.find(flecha);
    if (p == std::string::npos) return {"", ""};
    return {c.substr(0, p), c.substr(p + flecha.size())};
}

class Motor {
public:
    Motor(const Reglas& r, const Estilo& e, const Peticion& p, Aleatorio& rnd)
        : reglas_(r), e_(e), aj_(conVariedad(r.ajustes, p.variedad)), tonica_(p.tonica), rnd_(rnd),
          min_(std::min(p.nota_min, p.nota_max - 12)), max_(std::max(p.nota_max, p.nota_min + 12)) {}

    // Variedad: 50 deja los ajustes de la maqueta v6; 0 los anula (pesos de P.P. tal cual); 100 los dobla. [REVISAR]
    static Ajustes conVariedad(Ajustes a, double variedad) {
        const double f = std::clamp(variedad, 0.0, 100.0) / 50.0;
        for (auto& [k, w] : a.peso_acordes_distintos) w = std::pow(w, f);
        for (auto& [k, w] : a.peso_variacion) w = std::pow(w, f);
        a.factor_dos_acordes = 1.0 + (a.factor_dos_acordes - 1.0) * f;
        a.prob_inversion_A2 = std::min(0.8, a.prob_inversion_A2 * f);
        return a;
    }

    Opcion opcion(int indice) {
        Opcion o;
        o.estilo = e_.id;
        o.tonica = tonica_;
        o.acordes = progresion(o.forma, o.variacion);

        std::map<std::string, std::vector<int>> vistos;
        std::vector<int> previo;
        for (auto& a : o.acordes) {
            const std::string clave = a.grado + ":" + a.tipo;
            const auto it = vistos.find(clave);
            std::vector<int> v;
            if (it == vistos.end() || (a.inicio >= 16 && rnd_.prob(aj_.prob_inversion_A2))) {
                auto nuevo = voicing(a, previo);
                v = (it == vistos.end() || nuevo != it->second) ? nuevo : invertir(it->second);
            } else {
                v = it->second;
            }
            vistos.emplace(clave, v);
            a.voz = v;
            previo = v;
        }
        const bool amplio = indice == 0;
        o.ritmo = amplio ? "amplio" : "estilo";
        o.notas = sinSolapes(capaAcordes(o.acordes, amplio));
        o.huella = calcularHuella(o);
        return o;
    }

private:
    // ---------------------------------------------------------------- elegir
    std::string elegir(const Pesos& p) {
        double total = 0;
        for (const auto& [k, v] : p) total += v > 0 ? v : 0;
        if (total <= 0) return "";
        return rnd_.elegir(p);
    }
    template <typename T>
    T uno(const std::vector<T>& v) { return v[static_cast<size_t>(rnd_.entero(static_cast<int>(v.size())))]; }

    // ---------------------------------------------------------------- acordes
    // Tipos que P.P. usa en ese grado y caben en la escala (los simples pesan menos).
    Pesos medidos(const std::string& grado) const {
        Pesos out;
        const auto it = e_.tipo_por_grado.find(grado);
        if (it == e_.tipo_por_grado.end()) return out;
        for (const auto& [k, v] : it->second) {
            if (!intervalosTipo(k) || e_.excluir.count(k) || !enEscala(grado, k)) continue;
            out[k] = v * (tipoSimple(k) ? aj_.peso_simples : 1.0);
        }
        return out;
    }
    bool valido(const std::string& grado) const { return semitonosGrado(grado) >= 0 && !medidos(grado).empty(); }
    std::string tipo(const std::string& grado) { return elegir(medidos(grado)); }

    std::string gradoSiguiente(const std::string& actual, const std::set<std::string>& usados) {
        Pesos sig;
        const auto it = e_.transiciones.find(actual);
        if (it != e_.transiciones.end())
            for (const auto& [k, v] : it->second)
                if (valido(k) && !usados.count(k)) sig[k] = v;
        if (sig.empty())
            for (const auto& [k, v] : e_.inicio)
                if (valido(k) && !usados.count(k)) sig[k] = v;
        return elegir(sig);
    }

    // ---------------------------------------------------------------- patrón A
    std::pair<std::string, Compases> patronA() {
        Pesos formas;
        for (const auto& [k, v] : e_.formas) {
            const int n = static_cast<int>(std::set<char>(k.begin(), k.end()).size());
            const auto it = aj_.peso_acordes_distintos.find(n);
            formas[k] = v * (it == aj_.peso_acordes_distintos.end() ? 1.0 : it->second);
        }
        Pesos ini;
        for (const auto& [k, v] : e_.inicio)
            if (valido(k)) ini[k] = v;
        for (int intento = 0; intento < 300; ++intento) {
            const std::string forma = elegir(formas);
            if (forma.size() != 4) continue;
            std::string letras;
            for (char c : forma)
                if (letras.find(c) == std::string::npos) letras += c;
            std::map<char, std::string> grados;
            std::set<std::string> usados;
            grados[letras[0]] = elegir(ini);
            if (grados[letras[0]].empty()) continue;
            usados.insert(grados[letras[0]]);
            bool ok = true;
            for (size_t i = 1; i < letras.size(); ++i) {
                const auto g = gradoSiguiente(grados[letras[i - 1]], usados);
                if (g.empty()) {
                    ok = false;
                    break;
                }
                grados[letras[i]] = g;
                usados.insert(g);
            }
            if (!ok) continue;
            std::map<char, std::string> tipos;
            for (char c : letras) {
                tipos[c] = tipo(grados[c]);
                if (tipos[c].empty()) ok = false;
            }
            if (!ok) continue;
            Compases c;
            for (char l : forma) c.push_back({grados[l], tipos[l]});
            // No copiar el patrón de un proyecto de P.P.
            std::vector<std::string> todos, distintos;
            for (const auto& a : c) {
                todos.push_back(a.clave());
                if (std::find(distintos.begin(), distintos.end(), a.clave()) == distintos.end()) distintos.push_back(a.clave());
            }
            if (reglas_.copiaDePP(todos) || reglas_.copiaDePP(distintos)) continue;
            return {forma, c};
        }
        throw std::runtime_error("no sale un patrón de 4 compases para " + e_.id);
    }

    // ---------------------------------------------------------------- A′
    std::pair<Compases, std::string> variacion(const Compases& A, const std::string& forma) {
        static const std::map<std::string, std::string> nombres = {
            {"====", "igual"}, {"xxxx", "otro grado"}, {"===x", "compás 8 otro acorde"},
            {"===c", "compás 8 otro color"}, {"==xx", "compases 7–8"}, {"cccc", "otro color en la mitad"}};
        Pesos pesos;
        for (const auto& [k, v] : e_.variaciones) {
            if (!nombres.count(k)) continue;
            if (forma == "AAAA" && k != "xxxx" && k != "===x" && k != "==xx") continue;  // un solo acorde: A′ se mueve
            const auto it = aj_.peso_variacion.find(k);
            pesos[k] = v * (it == aj_.peso_variacion.end() ? 1.0 : it->second);
        }
        const std::string var = elegir(pesos);
        const std::string nombre = var.empty() ? "igual" : nombres.at(var);
        Compases B = A;
        std::string desc = "igual";

        if (nombre == "otro grado") {
            for (int intento = 0; intento < 50 && desc == "igual"; ++intento) {
                const auto [desde, hacia] = partirCambio(elegir(e_.cambios_otro_grado));
                if (semitonosGrado(desde) < 0 || semitonosGrado(hacia) < 0) continue;
                const int salto = semitonosGrado(hacia) - semitonosGrado(desde);
                std::map<std::string, Ac> mapa;  // cada acorde de A se convierte una sola vez
                Compases nueva;
                for (const auto& a : A) {
                    if (!mapa.count(a.clave())) {
                        const std::string& g2 = gradoDeSemitonos(semitonosGrado(a.grado) + salto);
                        mapa[a.clave()] = {g2, valido(g2) ? tipo(g2) : ""};
                    }
                    if (mapa[a.clave()].tipo.empty()) break;
                    nueva.push_back(mapa[a.clave()]);
                }
                if (nueva.size() == 4) {
                    B = nueva;
                    desc = "compases 5–8 sobre otro grado (" + desde + " → " + hacia + ")";
                }
            }
        } else if (nombre == "compás 8 otro acorde" || nombre == "compases 7–8") {
            const std::string desde = A[3].grado;
            Pesos opciones;
            for (const auto& [k, v] : e_.cambios_compas_8) {
                const auto [d, h] = partirCambio(k);
                if (d == desde) opciones[h] = v;
            }
            if (opciones.empty()) {
                const auto g = gradoSiguiente(desde, {desde});
                if (!g.empty()) opciones[g] = 1;
            }
            const std::string hacia = elegir(opciones);
            if (!hacia.empty() && valido(hacia)) {
                B[3] = {hacia, tipo(hacia)};
                if (nombre == "compases 7–8") B[2] = B[3];
                desc = nombre + " (" + desde + " → " + hacia + ")";
            }
        } else if (nombre == "compás 8 otro color" || nombre == "otro color en la mitad") {
            const std::vector<int> idx = nombre == "compás 8 otro color" ? std::vector<int>{3} : std::vector<int>{0, 1, 2, 3};
            for (int k : idx) {
                auto& b = B[static_cast<size_t>(k)];
                for (int i = 0; i < 10; ++i) {
                    const auto t2 = tipo(b.grado);
                    if (!t2.empty() && t2 != b.tipo) {
                        b.tipo = t2;
                        break;
                    }
                }
            }
            desc = nombre;
        }

        bool igualQueA = true;
        for (size_t k = 0; k < 4; ++k) igualQueA &= B[k].clave() == A[k].clave();
        if (igualQueA) {  // nunca una copia exacta: al menos el compás 8 cambia de color (v6)
            auto& b = B[3];
            for (int i = 0; i < 10; ++i) {
                const auto t2 = tipo(b.grado);
                if (!t2.empty() && t2 != b.tipo) {
                    b.tipo = t2;
                    return {B, "compás 8 otro color"};
                }
            }
            const auto g = gradoSiguiente(b.grado, {b.grado});
            if (!g.empty()) {
                const std::string desde = b.grado;
                b = {g, tipo(g)};
                return {B, "compás 8 otro acorde (" + desde + " → " + g + ")"};
            }
        }
        return {B, desc};
    }

    // ---------------------------------------------------------------- progresión
    std::vector<Acorde> progresionBase(std::string& forma, std::string& desc) {
        auto [f, A] = patronA();
        auto [B, d] = variacion(A, f);
        forma = f;
        desc = d;
        Compases c = A;
        c.insert(c.end(), B.begin(), B.end());

        const double p2 = std::min(aj_.max_pct_dos_acordes, e_.pct_dos_acordes * aj_.factor_dos_acordes) / 100.0;
        std::set<int> partidos;  // se decide en A y se copia en A′
        for (int k = 0; k < 3; ++k)
            if (rnd_.prob(p2 * aj_.partir_factor)) partidos.insert(k);

        std::vector<Acorde> prog;
        for (int k = 0; k < 8; ++k) {
            const Ac& a = c[static_cast<size_t>(k)];
            const Ac& sig = c[static_cast<size_t>((k + 1) % 8)];
            if (sig.grado != a.grado && partidos.count(k % 4)) {
                // Dos acordes en el compás: la segunda mitad adelanta el acorde siguiente.
                prog.push_back({a.grado, a.tipo, 4 * k, 2, {}});
                prog.push_back({sig.grado, sig.tipo, 4 * k + 2, 2, {}});
            } else if (!prog.empty() && prog.back().grado == a.grado && prog.back().tipo == a.tipo &&
                       prog.back().inicio / 16 == k / 4) {
                prog.back().duracion += 4;  // mismo acorde seguido dentro de la mitad: un acorde largo
            } else {
                prog.push_back({a.grado, a.tipo, 4 * k, 4, {}});
            }
        }
        std::vector<Acorde> limpia;  // si el adelanto ya puso el acorde, el compás siguiente lo continúa
        for (const auto& a : prog) {
            if (!limpia.empty() && limpia.back().grado == a.grado && limpia.back().tipo == a.tipo &&
                limpia.back().inicio + limpia.back().duracion == a.inicio && a.inicio % 16 != 0)
                limpia.back().duracion += a.duracion;
            else
                limpia.push_back(a);
        }
        return limpia;
    }

    // Ningún acorde pasa de 8 tiempos y una mitad con 2 acordes los reparte por igual (escucha de la v6).
    bool equilibrada(const std::vector<Acorde>& prog) const {
        for (const auto& a : prog)
            if (a.duracion > aj_.max_tiempos_acorde) return false;
        for (int m : {0, 16}) {
            std::set<int> durs;
            int n = 0;
            for (const auto& a : prog)
                if (a.inicio >= m && a.inicio < m + 16) {
                    durs.insert(a.duracion);
                    ++n;
                }
            if (n <= 2 && durs.size() > 1) return false;
        }
        return true;
    }

    std::vector<Acorde> progresion(std::string& forma, std::string& desc) {
        std::vector<Acorde> prog;
        for (int i = 0; i < 200; ++i) {
            prog = progresionBase(forma, desc);
            if (equilibrada(prog)) break;
        }
        return prog;
    }

    // ---------------------------------------------------------------- ritmo
    std::map<int, double> posiciones() const {
        std::map<int, double> pos;
        for (int i = 0; i < 16; ++i)
            if (e_.pos16[static_cast<size_t>(i)] > 0) pos[i] = e_.pos16[static_cast<size_t>(i)];
        return pos;
    }

    Patron ritmoCompas() {
        const auto pos = posiciones();
        const int n = std::min(static_cast<int>(pos.size()),
                               std::max(1, static_cast<int>(std::lround(e_.golpes_mediana + 0.7 * rnd_.normal()))));
        std::set<int> ps = {0};
        while (static_cast<int>(ps.size()) < n) ps.insert(rnd_.elegir(pos));
        const std::vector<int> v(ps.begin(), ps.end());
        Patron g;
        for (size_t i = 0; i < v.size(); ++i) {
            const double t = v[i] / 4.0;
            const double hueco = (i + 1 < v.size() ? v[i + 1] / 4.0 : 4.0) - t;
            g.push_back({t, std::min(hueco, rnd_.elegir(e_.duracion_negras))});
        }
        return g;
    }

    // Mueve, quita o añade un golpe (nunca el del tiempo 1).
    Patron variante(const Patron& base) {
        Patron g = base;
        const std::string accion = g.size() > 1 ? uno<std::string>({"mover", "añadir", "añadir", "quitar"}) : "añadir";
        if (accion == "quitar") {
            g.erase(g.begin() + 1 + rnd_.entero(static_cast<int>(g.size()) - 1));
        } else if (accion == "mover") {
            const int k = 1 + rnd_.entero(static_cast<int>(g.size()) - 1);
            const double t = g[static_cast<size_t>(k)].t + uno<double>({-0.5, 0.5});
            if (t >= 0.5 && t <= 3.5 && lejos(g, t, k)) g[static_cast<size_t>(k)].t = t;
        } else {
            const auto pos = posiciones();
            for (int i = 0; i < 20; ++i) {
                const double t = rnd_.elegir(pos) / 4.0;
                if (t > 0 && lejos(g, t)) {
                    g.push_back({t, 0.5});
                    break;
                }
            }
        }
        return recortar(g);
    }

    // Compás 8: la primera mitad del patrón base y un empuje de corcheas o semicorcheas. [REVISAR]
    Patron remate(const Patron& base) {
        Patron g;
        for (const auto& x : base)
            if (x.t < 2) g.push_back(x);
        const double inicio = uno<double>({2.0, 2.5, 3.0});
        const double paso = e_.id != "piano_emocional" ? uno<double>({0.5, 0.5, 0.25}) : 0.5;
        for (double t = inicio; t < 4;) {
            g.push_back({t, paso});
            t += rnd_.prob(0.7) ? paso : 2 * paso;
        }
        return recortar(g);
    }

    std::vector<Nota> capaAcordes(const std::vector<Acorde>& prog, bool amplio) {
        Patron base = ritmoCompas();
        if (amplio) {  // pocos golpes largos: el tiempo 1 y un empuje
            base = {{0.0, 2.5}};
            base.push_back(rnd_.prob(0.5) ? Golpe{2.5, 1.5} : Golpe{3.0, 1.0});
        }
        const Patron var = variante(base);
        const Patron fin = (!amplio || rnd_.prob(0.6)) ? remate(base) : variante(var);
        std::vector<Patron> porCompas(8);
        for (int k = 0; k < 8; ++k) porCompas[static_cast<size_t>(k)] = k % 2 == 0 ? base : var;
        porCompas[7] = fin;

        std::vector<Nota> notas;
        for (const auto& a : prog) {
            std::vector<Golpe> golpes;
            for (int k = a.inicio / 4; k <= (a.inicio + a.duracion - 1) / 4; ++k)
                for (const auto& g : porCompas[static_cast<size_t>(k)]) {
                    const double tt = 4 * k + g.t;
                    if (tt >= a.inicio && tt < a.inicio + a.duracion)
                        golpes.push_back({tt - a.inicio, std::min(g.d, a.inicio + a.duracion - tt)});
                }
            if (golpes.empty() || golpes.front().t > 0)  // un acorde nuevo siempre suena al entrar
                golpes.insert(golpes.begin(), {0.0, std::min<double>(a.duracion, golpes.empty() ? a.duracion : golpes.front().t)});
            for (const auto& g : golpes) {
                const double t = a.inicio + g.t;
                const int acento = std::fmod(t, 4.0) == 0 ? 8 : (std::fmod(t, 1.0) == 0 ? 3 : -4);
                const int vel = 74 + acento + 2 * ((static_cast<int>(t) / 4) % 4) + rnd_.entero(-5, 5);
                for (size_t k = 0; k < a.voz.size(); ++k) {
                    Nota n;
                    n.inicio = static_cast<int>(std::lround(t * kPPQ));
                    n.duracion = static_cast<int>(std::lround(std::max(0.2, g.d) * kPPQ));
                    n.altura = a.voz[k];
                    n.velocity = std::clamp(vel - 2 * static_cast<int>(k), 40, 110);
                    notas.push_back(n);
                }
            }
        }
        return notas;
    }

  public:
    // Una nota no se solapa con su propia repetición.
    static std::vector<Nota> sinSolapes(std::vector<Nota> notas) {
        constexpr int kMargen = kPPQ / 50, kMinimo = kPPQ / 20;
        std::sort(notas.begin(), notas.end(), [](const Nota& a, const Nota& b) {
            return a.inicio != b.inicio ? a.inicio > b.inicio : a.altura > b.altura;
        });
        std::map<int, int> siguiente;  // altura -> inicio de la siguiente
        for (auto& n : notas) {
            const auto it = siguiente.find(n.altura);
            if (it != siguiente.end() && n.inicio + n.duracion > it->second - kMargen)
                n.duracion = std::max(kMinimo, it->second - n.inicio - kMargen);
            siguiente[n.altura] = n.inicio;
        }
        std::sort(notas.begin(), notas.end(), [](const Nota& a, const Nota& b) {
            return a.inicio != b.inicio ? a.inicio < b.inicio : a.altura < b.altura;
        });
        return notas;
    }

  private:
    // ---------------------------------------------------------------- voicing
    std::vector<int> voicing(const Acorde& a, const std::vector<int>& previo) {
        const int raiz = (tonica_ + semitonosGrado(a.grado)) % 12;
        const auto& iv = *intervalosTipo(a.tipo);
        std::vector<int> orden = {0};
        auto anadir = [&](auto cond) {
            for (int x : iv)
                if (x != 0 && cond(x)) orden.push_back(x);
        };
        anadir([](int x) { return x >= 2 && x <= 5; });   // 3.ª o sus
        anadir([](int x) { return x >= 9 && x <= 11; });  // 6.ª o 7.ª
        anadir([](int x) { return x >= 13; });            // tensiones
        anadir([](int x) { return x >= 6 && x <= 8; });   // 5.ª, lo primero que sobra
        const int len = static_cast<int>(orden.size());
        int n = rnd_.elegir(e_.notas_voicing);
        n = std::max(n, std::min(len, len - ((std::find(orden.begin(), orden.end(), 7) != orden.end() && len > 3) ? 1 : 0)));
        std::vector<int> pcs;
        for (int i = 0; i < std::min(n, len); ++i) pcs.push_back((raiz + orden[static_cast<size_t>(i)]) % 12);

        const double grave = std::clamp<double>(std::max<double>(e_.grave, aj_.grave_minimo), min_, max_ - 12);
        const double abertura = e_.abertura;
        std::vector<int> mejor;
        double mejorPena = 1e9;
        for (int intento = 0; intento < 80; ++intento) {
            const int bajoPc = (rnd_.prob(0.23) && pcs.size() > 1) ? pcs[1] : pcs[0];  // inversiones: 23 %
            const int bajo = bajoPc + 12 * static_cast<int>(std::lround((grave - bajoPc) / 12.0));
            std::vector<int> resto;
            for (int p : pcs)
                if (p != bajoPc) resto.push_back(p);
            for (size_t i = resto.size(); i > 1; --i) std::swap(resto[i - 1], resto[static_cast<size_t>(rnd_.entero(static_cast<int>(i)))]);
            std::vector<int> voz = {bajo};
            int suelo = bajo + uno<int>({7, 9, 12});
            for (int p : resto) {
                int nota = p + 12 * divSuelo(suelo - p, 12);
                while (nota < suelo) nota += 12;
                voz.push_back(nota);
                suelo = nota + 1;
            }
            std::sort(voz.begin(), voz.end());
            if (rnd_.prob(e_.doblaje)) {
                voz.push_back(rnd_.prob(0.4) ? voz.back() + 12 : voz.front() + 12);
                std::sort(voz.begin(), voz.end());
                voz.erase(std::unique(voz.begin(), voz.end()), voz.end());
            }
            double pena = std::abs((voz.back() - voz.front()) - abertura) * 0.5 + std::abs(voz.front() - grave) * 0.3;
            for (size_t i = 0; i + 1 < voz.size(); ++i)
                if (voz[i] < 53 && voz[i + 1] - voz[i] < 5) {
                    pena += 10;  // intervalos cerrados en el grave embarran
                    break;
                }
            if (!previo.empty()) {
                int comunes = 0;
                for (int x : voz) comunes += std::count(previo.begin(), previo.end(), x) > 0 ? 1 : 0;
                pena -= 2.5 * comunes;
                pena += 0.8 * std::abs(voz.back() - previo.back());
                for (size_t i = 1; i + 1 < voz.size(); ++i) {  // voces internas: que se muevan poco
                    int m = 1000;
                    for (int y : previo) m = std::min(m, std::abs(voz[i] - y));
                    pena += 0.15 * m;
                }
            }
            if (voz.back() > 86) pena += 10;
            for (int x : voz)
                if (x < min_ || x > max_) pena += 15;  // rango del usuario
            if (pena < mejorPena) {
                mejor = voz;
                mejorPena = pena;
            }
        }
        return enRango(mejor);
    }

    // Lo que quede fuera del rango se quita (si quedan al menos 2 notas) o se mueve de octava.
    std::vector<int> enRango(std::vector<int> v) const {
        std::vector<int> dentro;
        for (int x : v)
            if (x >= min_ && x <= max_) dentro.push_back(x);
        if (dentro.size() >= 2 && dentro.size() + 1 >= v.size()) return dentro;
        for (int& x : v) {
            while (x < min_) x += 12;
            while (x > max_) x -= 12;
        }
        std::sort(v.begin(), v.end());
        v.erase(std::unique(v.begin(), v.end()), v.end());
        return v;
    }

    // Sube una octava la nota más grave de las de arriba (el bajo se queda).
    std::vector<int> invertir(const std::vector<int>& v) {
        if (v.size() < 3) return v;
        std::vector<int> resto(v.begin() + 1, v.end());
        std::sort(resto.begin(), resto.end());
        if (resto.front() + 12 > std::min(84, max_)) return v;
        std::vector<int> out = {v.front()};
        out.insert(out.end(), resto.begin() + 1, resto.end());
        out.push_back(resto.front() + 12);
        std::sort(out.begin(), out.end());
        out.erase(std::unique(out.begin(), out.end()), out.end());
        return out;
    }

    const Reglas& reglas_;
    const Estilo& e_;
    const Ajustes aj_;
    int tonica_;
    Aleatorio& rnd_;
    int min_, max_;
};

// Swing y humanización: se aplican al final, con su propio generador, para no cambiar la progresión. [REVISAR]
void interpretar(Opcion& o, const Peticion& p) {
    if (p.swing <= 0 && p.humanizar <= 0) return;
    Aleatorio rnd(Aleatorio::derivar(p.semilla, 0x5157, static_cast<uint64_t>(o.notas.size())));
    const double s = std::clamp(p.swing, 0.0, 100.0) / 100.0, h = std::clamp(p.humanizar, 0.0, 100.0) / 100.0;
    const double ticksPorMs = std::max(1.0, p.bpm) / 60.0 * kPPQ / 1000.0;
    std::map<int, int> desvioGolpe;  // el mismo golpe se mueve junto (las notas del acorde, casi a la vez)
    for (auto& n : o.notas) {
        const int pos = n.inicio % kPPQ;
        int d = 0;
        if (pos == kPPQ / 2) d = static_cast<int>(std::lround(s * kPPQ / 4.0));                      // corchea débil
        else if (pos == kPPQ / 4 || pos == 3 * kPPQ / 4) d = static_cast<int>(std::lround(s * kPPQ / 8.0));  // semicorchea débil
        if (h > 0) {
            if (!desvioGolpe.count(n.inicio)) desvioGolpe[n.inicio] = static_cast<int>(std::lround(rnd.real(-12, 12) * h * ticksPorMs));
            d += desvioGolpe[n.inicio] + static_cast<int>(std::lround(rnd.real(0, 4) * h * ticksPorMs));
            n.velocity = std::clamp(n.velocity + static_cast<int>(std::lround(rnd.real(-10, 10) * h)), 1, 127);
        }
        const int nuevo = std::max(0, n.inicio + d);
        n.duracion = std::max(kPPQ / 20, n.duracion - (nuevo - n.inicio));
        n.inicio = nuevo;
    }
}

std::string claveProgresion(const Opcion& o) {
    std::string s;
    for (const auto& a : o.acordes) s += a.grado + ":" + a.tipo + "/" + std::to_string(a.duracion) + " ";
    return s;
}

// Une una opción con candados y una candidata: los compases con candado salen de `base` y el resto de
// `nueva`. Los tramos se cortan en los límites; si un acorde venía sonando, se vuelve a tocar al empezar el tramo.
Opcion empalmar(const Opcion& base, const Opcion& nueva, int bloqueados) {
    Opcion o;
    o.estilo = base.estilo;
    o.tonica = base.tonica;
    o.forma = base.forma;
    o.variacion = "con candados";
    o.ritmo = base.ritmo;
    o.bloqueados = bloqueados & 0xFF;
    for (int c0 = 0; c0 < kCompases;) {
        const bool fijo = (bloqueados >> c0) & 1;
        int c1 = c0 + 1;
        while (c1 < kCompases && (((bloqueados >> c1) & 1) != 0) == fijo) ++c1;
        const Opcion& src = fijo ? base : nueva;
        const int t0 = 4 * c0, t1 = 4 * c1;  // tiempos
        for (const auto& a : src.acordes) {
            const int ini = std::max(a.inicio, t0), fin = std::min(a.inicio + a.duracion, t1);
            if (fin <= ini) continue;
            Acorde x = a;
            x.inicio = ini;
            x.duracion = fin - ini;
            o.acordes.push_back(x);
        }
        const int k0 = t0 * kPPQ, k1 = t1 * kPPQ;  // ticks
        for (const auto& n : src.notas) {
            const int ini = std::max(n.inicio, k0), fin = std::min(n.inicio + n.duracion, k1);
            if (fin - ini < kPPQ / 16) continue;
            Nota x = n;
            x.inicio = ini;
            x.duracion = fin - ini;
            o.notas.push_back(x);
        }
        c0 = c1;
    }
    std::sort(o.acordes.begin(), o.acordes.end(), [](const Acorde& a, const Acorde& b) { return a.inicio < b.inicio; });
    o.notas = Motor::sinSolapes(std::move(o.notas));
    o.huella = calcularHuella(o);
    return o;
}

}  // namespace

Resultado Generador::buscar(const Peticion& p, const Busqueda& b, const Historial* historial) const {
    const Estilo& e = reglas_.estilo(p.estilo);
    if (p.tonica < 0 || p.tonica > 11) throw std::invalid_argument("tónica fuera de 0..11");
    Aleatorio rnd(p.semilla);
    Motor motor(reglas_, e, p, rnd);
    const int cuantas = std::max(1, b.cuantas);
    const int minimo = b.maximo > 0 ? std::min(b.minimo, b.maximo) : b.minimo;

    // ---- 1. candidatas: generar y puntuar mientras haya tiempo
    struct Cand {
        Opcion o;
        std::string clave;
    };
    std::vector<Cand> cands;
    Resultado r;
    const auto t0 = std::chrono::steady_clock::now();
    for (int n = 0;; ++n) {
        const double t = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
        const bool seguir = n < minimo || (t < b.segundos && (b.maximo <= 0 || n < b.maximo));
        if (!seguir) break;
        if (b.progreso && n % 8 == 0) {
            const double frac = b.segundos > 0 ? std::min(1.0, t / b.segundos) : (minimo ? double(n) / minimo : 1.0);
            if (!b.progreso(frac, n)) {
                r.cancelada = true;
                r.candidatas = n;
                return r;
            }
        }
        Opcion o = motor.opcion(n % 3 == 0 ? 0 : 1);  // una de cada 3, con ritmo amplio
        o.puntuacion = puntuar(o, reglas_).total;
        std::string clave = claveProgresion(o);
        cands.push_back({std::move(o), std::move(clave)});
    }
    r.candidatas = static_cast<int>(cands.size());
    std::stable_sort(cands.begin(), cands.end(), [](const Cand& x, const Cand& y) { return x.o.puntuacion > y.o.puntuacion; });

    // ---- 2. elegir: las mejores, distintas entre sí y nuevas frente al historial
    std::vector<Opcion> lista(static_cast<size_t>(cuantas));
    std::vector<bool> lleno(static_cast<size_t>(cuantas), false);
    std::vector<bool> usada(cands.size(), false);
    std::set<std::string> claves;
    std::vector<Huella> elegidas;
    const double parecidoMax = reglas_.ajustes.parecido_max;
    bool parecidaAlHistorial = false;
    auto choca = [&](const Opcion& o, const std::string& clave, int nivel) {
        if (claves.count(clave)) return true;
        if (historial && historial->existe(o.huella)) return true;
        if (nivel < 1 && historial && historial->contiene(o.huella)) return true;
        if (nivel < 2)
            for (const auto& h : elegidas)
                if (parecido(h, o.huella) > parecidoMax) return true;
        return false;
    };
    auto tomar = [&](size_t puesto, Opcion o, const std::string& clave) {
        if (historial && historial->contiene(o.huella)) parecidaAlHistorial = true;
        claves.insert(clave);
        elegidas.push_back(o.huella);
        lista[puesto] = std::move(o);
        lleno[puesto] = true;
    };

    // Puestos con candados: la mejor candidata para lo que no tiene candado.
    bool candadosIgnorados = false;
    for (size_t i = 0; i < b.anteriores.size() && i < lista.size(); ++i) {
        const Opcion& base = b.anteriores[i];
        if (!(base.bloqueados & 0xFF)) continue;
        if (base.estilo != p.estilo || base.tonica != p.tonica) {
            candadosIgnorados = true;
            continue;
        }
        if ((base.bloqueados & 0xFF) == 0xFF) {  // todo con candado: se queda igual
            Opcion o = base;
            tomar(i, std::move(o), claveProgresion(base));
            continue;
        }
        int mejor = -1;
        double mejorPts = -1;
        Opcion mejorOp;
        const size_t limite = std::min<size_t>(cands.size(), 400);  // las 400 mejores bastan
        for (int nivel = 0; nivel < 3 && mejor < 0; ++nivel)
            for (size_t c = 0; c < limite; ++c) {
                if (usada[c]) continue;
                Opcion x = empalmar(base, cands[c].o, base.bloqueados);
                x.puntuacion = puntuar(x, reglas_).total;
                if (x.puntuacion <= mejorPts) continue;
                if (choca(x, claveProgresion(x), nivel)) continue;
                mejor = static_cast<int>(c);
                mejorPts = x.puntuacion;
                mejorOp = std::move(x);
            }
        if (mejor < 0) {  // no hay candidatas: se queda como estaba
            tomar(i, base, claveProgresion(base));
            continue;
        }
        usada[static_cast<size_t>(mejor)] = true;
        Opcion nueva = cands[static_cast<size_t>(mejor)].o;
        interpretar(nueva, p);
        Opcion final = empalmar(base, nueva, base.bloqueados);
        final.puntuacion = mejorPts;
        tomar(i, std::move(final), claveProgresion(mejorOp));
    }

    // Puestos libres: la 1.ª (si está libre) es la mejor con ritmo amplio; luego, por puntuación.
    std::vector<size_t> libres;
    for (size_t i = 0; i < lista.size(); ++i)
        if (!lleno[i]) libres.push_back(i);
    // Diversidad: cada opción ya elegida con la misma forma, variación, acorde de entrada o número de acordes
    // distintos resta puntos a las demás candidatas.
    const auto& dv = reglas_.ajustes.diversidad;
    auto pesoDv = [&](const char* k) {
        const auto it = dv.find(k);
        return it == dv.end() ? 0.0 : it->second;
    };
    struct Rasgos {
        std::string forma, variacion, inicio;
        int distintos = 0;
    };
    auto rasgos = [](const Opcion& o) {
        return Rasgos{o.forma, claveVariacion(o.variacion),
                      o.acordes.empty() ? "" : o.acordes.front().grado + ":" + o.acordes.front().tipo,
                      medir(o).distintosEnA};
    };
    std::vector<Rasgos> rasgosCand(cands.size());
    for (size_t c = 0; c < cands.size(); ++c) rasgosCand[c] = rasgos(cands[c].o);
    std::vector<Rasgos> rasgosElegidas;
    for (size_t i = 0; i < lista.size(); ++i)
        if (lleno[i]) rasgosElegidas.push_back(rasgos(lista[i]));
    auto efectiva = [&](size_t c) {
        double pts = cands[c].o.puntuacion;
        const auto& x = rasgosCand[c];
        for (const auto& y : rasgosElegidas) {
            if (x.forma == y.forma) pts -= pesoDv("forma");
            if (x.variacion == y.variacion) pts -= pesoDv("variacion");
            if (x.inicio == y.inicio) pts -= pesoDv("inicio");
            if (x.distintos == y.distintos) pts -= pesoDv("distintos");
        }
        return pts;
    };
    auto siguiente = [&](bool soloAmplio) -> int {
        std::vector<std::pair<double, size_t>> orden;
        for (size_t c = 0; c < cands.size(); ++c)
            if (!usada[c] && (!soloAmplio || cands[c].o.ritmo == "amplio")) orden.push_back({efectiva(c), c});
        std::stable_sort(orden.begin(), orden.end(), [](const auto& a, const auto& b2) { return a.first > b2.first; });
        for (int nivel = 0; nivel < 3; ++nivel)
            for (const auto& [pts, c] : orden)
                if (!choca(cands[c].o, cands[c].clave, nivel)) return static_cast<int>(c);
        return -1;
    };
    for (size_t k = 0; k < libres.size(); ++k) {
        int c = (k == 0 && libres[0] == 0) ? siguiente(true) : -1;
        if (c < 0) c = siguiente(false);
        if (c < 0) break;
        usada[static_cast<size_t>(c)] = true;
        rasgosElegidas.push_back(rasgosCand[static_cast<size_t>(c)]);
        Opcion o = cands[static_cast<size_t>(c)].o;
        tomar(libres[k], std::move(o), cands[static_cast<size_t>(c)].clave);
    }

    // Swing y humanización, al final (las de candados ya los llevan).
    for (size_t i = 0; i < lista.size(); ++i) {
        if (!lleno[i]) continue;
        if (!lista[i].bloqueados) interpretar(lista[i], p);
        lista[i].notas = Motor::sinSolapes(std::move(lista[i].notas));
        r.opciones.push_back(std::move(lista[i]));
    }
    if (candadosIgnorados) r.aviso = "los candados no se aplican si cambian el estilo o la tonalidad";
    else if (parecidaAlHistorial) r.aviso = "el historial está lleno: alguna opción se parece a otra que ya salió";
    return r;
}

Resultado Generador::generar(const Peticion& p, Historial* historial) const {
    const Estilo& e = reglas_.estilo(p.estilo);
    if (p.tonica < 0 || p.tonica > 11) throw std::invalid_argument("tónica fuera de 0..11");
    Aleatorio rnd(p.semilla);
    Motor motor(reglas_, e, p, rnd);

    Resultado r;
    std::set<std::string> progresiones;
    int parecidas = 0;
    for (int intento = 0; static_cast<int>(r.opciones.size()) < kOpciones; ++intento) {
        Opcion o = motor.opcion(static_cast<int>(r.opciones.size()));
        const std::string clave = claveProgresion(o);
        if (progresiones.count(clave) && intento < 30) continue;  // las 3 con progresiones distintas
        if (historial) {
            if (historial->existe(o.huella) && intento < 500) continue;  // nunca lo mismo
            if (historial->contiene(o.huella) && intento < 60) continue;  // ni algo muy parecido, si se puede
            if (historial->contiene(o.huella)) ++parecidas;
        }
        progresiones.insert(clave);
        r.opciones.push_back(std::move(o));
    }
    if (parecidas) r.aviso = "el historial está lleno: alguna opción se parece a otra que ya salió";
    if (historial)
        for (const auto& o : r.opciones) historial->anadir(o.huella);
    for (auto& o : r.opciones) {
        interpretar(o, p);
        o.notas = Motor::sinSolapes(std::move(o.notas));
    }
    return r;
}

}  // namespace pmidi
