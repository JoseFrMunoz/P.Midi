// Pruebas del motor de P.Midi (parte 1: solo acordes, estructura 4 + 4; parte 4: búsqueda, candados, historial).
#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <map>
#include <set>
#include <tuple>

#include "generador.h"
#include "historial.h"
#include "informe.h"
#include "midi.h"
#include "puntuacion.h"
#include "serializacion.h"
#include "teoria.h"

using namespace pmidi;

namespace {

const Reglas& reglas() {
    static const Reglas r = Reglas::cargarArchivo(PMIDI_REGLAS);
    return r;
}

const std::vector<std::string> kEstilos = {"trap", "rage_synth", "piano_emocional"};

Resultado generar(const std::string& estilo, uint64_t semilla, Historial* h = nullptr) {
    Peticion p;
    p.estilo = estilo;
    p.semilla = semilla;
    p.tonica = static_cast<int>(semilla % 12);
    p.bpm = 140;
    return Generador(reglas()).generar(p, h);
}

Peticion peticion(const std::string& estilo, uint64_t semilla) {
    Peticion p;
    p.estilo = estilo;
    p.semilla = semilla;
    p.tonica = static_cast<int>(semilla % 12);
    p.bpm = 140;
    return p;
}

// Búsqueda repetible: sin tiempo, exactamente `candidatas`.
Resultado buscar(const std::string& estilo, uint64_t semilla, int candidatas = 400, const Historial* h = nullptr,
                 std::vector<Opcion> anteriores = {}) {
    Busqueda b;
    b.segundos = 0;
    b.minimo = candidatas;
    b.anteriores = std::move(anteriores);
    return Generador(reglas()).buscar(peticion(estilo, semilla), b, h);
}

// Lo que cualquier opción tiene que cumplir.
void comprobarOpcion(const Opcion& o) {
    int fin = 0;
    for (const auto& n : o.notas) fin = std::max(fin, n.inicio + n.duracion);
    CHECK(fin <= kCompases * kCompas);
    for (int c = 0; c < kCompases; ++c) {
        bool hay = false;
        for (const auto& n : o.notas) hay |= n.inicio == c * kCompas;
        CHECK(hay);
    }
    CHECK(medir(o).notasFueraDeEscala == 0);
    std::map<int, int> finNota;
    for (const auto& n : o.notas) {
        CHECK(n.duracion > 0);
        if (finNota.count(n.altura)) CHECK(n.inicio >= finNota[n.altura]);
        finNota[n.altura] = n.inicio + n.duracion;
    }
}

std::vector<Nota> notasDelCompas(const Opcion& o, int c) {
    std::vector<Nota> out;
    for (const auto& n : o.notas)
        if (n.inicio >= c * kCompas && n.inicio < (c + 1) * kCompas) out.push_back(n);
    return out;
}

std::set<std::tuple<int, int, int>> conjunto(const std::vector<Nota>& v) {
    std::set<std::tuple<int, int, int>> s;
    for (const auto& n : v) s.insert({n.inicio, n.altura, n.velocity});
    return s;
}

bool mismasNotas(const std::vector<Nota>& a, const std::vector<Nota>& b) { return conjunto(a) == conjunto(b); }

template <typename F>
void paraTodas(int semillas, F f) {
    for (const auto& e : kEstilos)
        for (uint64_t s = 1; s <= static_cast<uint64_t>(semillas); ++s)
            for (const auto& o : generar(e, s).opciones) f(e, o);
}

}  // namespace

TEST_CASE("Las reglas tienen los 3 estilos de P.P.") {
    REQUIRE(reglas().estilos.size() == 3);
    for (const auto& e : kEstilos) {
        const auto& s = reglas().estilo(e);
        CHECK_FALSE(s.formas.empty());
        CHECK_FALSE(s.variaciones.empty());
        CHECK_FALSE(s.tipo_por_grado.empty());
    }
    CHECK_THROWS(reglas().estilo("drill"));
}

TEST_CASE("Siempre 3 opciones de 8 compases") {
    for (const auto& e : kEstilos)
        for (uint64_t s = 1; s <= 40; ++s) {
            const auto r = generar(e, s);
            REQUIRE(r.opciones.size() == static_cast<size_t>(kOpciones));
            for (const auto& o : r.opciones) {
                int fin = 0;
                for (const auto& n : o.notas) fin = std::max(fin, n.inicio + n.duracion);
                CHECK(fin <= kCompases * kCompas);
                CHECK(o.acordes.front().inicio == 0);
                CHECK(o.acordes.back().inicio + o.acordes.back().duracion == 4 * kCompases);
                for (size_t i = 1; i < o.acordes.size(); ++i)  // seguidos, sin huecos
                    CHECK(o.acordes[i].inicio == o.acordes[i - 1].inicio + o.acordes[i - 1].duracion);
            }
        }
}

TEST_CASE("Las 3 opciones tienen progresiones distintas") {
    for (const auto& e : kEstilos)
        for (uint64_t s = 1; s <= 40; ++s) {
            std::set<std::string> progs;
            for (const auto& o : generar(e, s).opciones) progs.insert(o.huella.progresion);
            CHECK(progs.size() == 3);
        }
}

TEST_CASE("Un acorde suena al empezar cada compás") {
    paraTodas(40, [](const std::string&, const Opcion& o) {
        for (int c = 0; c < kCompases; ++c) {
            bool hay = false;
            for (const auto& n : o.notas) hay |= n.inicio == c * kCompas;
            CHECK(hay);
        }
    });
}

TEST_CASE("Ninguna nota fuera de la escala menor") {
    paraTodas(60, [](const std::string&, const Opcion& o) { CHECK(medir(o).notasFueraDeEscala == 0); });
}

TEST_CASE("Dentro del rango y con velocity válida") {
    paraTodas(60, [](const std::string&, const Opcion& o) {
        for (const auto& n : o.notas) {
            CHECK(n.altura >= 36);
            CHECK(n.altura <= 96);
            CHECK(n.velocity >= 1);
            CHECK(n.velocity <= 127);
            CHECK(n.duracion > 0);
        }
    });
}

TEST_CASE("Sin solapes de la misma nota") {
    paraTodas(40, [](const std::string&, const Opcion& o) {
        std::map<int, int> fin;
        for (const auto& n : o.notas) {
            if (fin.count(n.altura)) CHECK(n.inicio >= fin[n.altura]);
            fin[n.altura] = n.inicio + n.duracion;
        }
    });
}

TEST_CASE("Estructura 4 + 4: A′ es copia con variación, nunca exacta") {
    paraTodas(60, [](const std::string&, const Opcion& o) {
        const auto m = medir(o);
        CHECK(m.compasesIgualesEnA2 < 4);
        CHECK_FALSE(o.forma.empty());
        CHECK_FALSE(o.variacion.empty());
    });
}

TEST_CASE("Acordes equilibrados: ninguno pasa de 8 tiempos") {
    paraTodas(60, [](const std::string&, const Opcion& o) {
        for (const auto& a : o.acordes) CHECK(a.duracion <= 8);
        for (int m : {0, 16}) {
            std::set<int> durs;
            int n = 0;
            for (const auto& a : o.acordes)
                if (a.inicio >= m && a.inicio < m + 16) {
                    durs.insert(a.duracion);
                    ++n;
                }
            if (n <= 2) CHECK(durs.size() == 1);
        }
    });
}

TEST_CASE("Solo tipos de acorde que el estilo usa en ese grado") {
    paraTodas(40, [](const std::string& e, const Opcion& o) {
        const auto& s = reglas().estilo(e);
        for (const auto& a : o.acordes) {
            CHECK(s.excluir.count(a.tipo) == 0);
            const auto it = s.tipo_por_grado.find(a.grado);
            REQUIRE(it != s.tipo_por_grado.end());
            CHECK(it->second.count(a.tipo) == 1);
        }
    });
}

TEST_CASE("La opción 1 lleva ritmo amplio y las otras el del estilo") {
    const auto r = generar("trap", 5);
    CHECK(r.opciones[0].ritmo == "amplio");
    CHECK(r.opciones[1].ritmo == "estilo");
    CHECK(r.opciones[2].ritmo == "estilo");
}

TEST_CASE("Misma semilla = mismo resultado") {
    for (const auto& e : kEstilos) {
        const auto a = generar(e, 77), b = generar(e, 77);
        for (size_t i = 0; i < a.opciones.size(); ++i) {
            CHECK(a.opciones[i].huella.clave() == b.opciones[i].huella.clave());
            CHECK(midiBytes(a.opciones[i], 140, "x") == midiBytes(b.opciones[i], 140, "x"));
        }
    }
}

TEST_CASE("Sin huellas repetidas en 1000 generaciones") {
    Historial h;
    std::set<std::string> claves;
    int total = 0;
    for (uint64_t s = 1; s <= 1000; ++s) {
        const auto& e = kEstilos[s % 3];
        for (const auto& o : generar(e, s, &h).opciones) {
            claves.insert(o.huella.clave());
            ++total;
        }
    }
    CHECK(static_cast<int>(claves.size()) == total);
}

TEST_CASE("MIDI válido con el tempo dentro") {
    const auto r = generar("rage_synth", 3);
    const auto b = midiBytes(r.opciones[0], 140, "P.Midi");
    REQUIRE(b.size() > 22);
    CHECK(std::string(b.begin(), b.begin() + 4) == "MThd");
    // Tempo: 60 000 000 / 140 = 428 571 microsegundos por negra (0x068A1B).
    const std::vector<uint8_t> tempo = {0xFF, 0x51, 0x03, 0x06, 0x8A, 0x1B};
    CHECK(std::search(b.begin(), b.end(), tempo.begin(), tempo.end()) != b.end());
}

TEST_CASE("Teoría: grados, tipos y escala") {
    CHECK(semitonosGrado("bVI") == 8);
    CHECK(gradoDeSemitonos(7) == "V");
    CHECK(enEscala("I", "m9"));
    CHECK_FALSE(enEscala("V", "7"));  // la 3.ª mayor del V no está en la menor natural
    CHECK(simbolo("bVI", "maj7") == "bVImaj7");
    CHECK(notaDesdeTexto("A") == 9);
    CHECK(notaDesdeTexto("Eb") == 3);
}

TEST_CASE("Ajustes: el rango de octavas se respeta") {
    for (const auto& e : kEstilos)
        for (uint64_t s = 1; s <= 30; ++s) {
            Peticion p;
            p.estilo = e;
            p.semilla = s;
            p.tonica = static_cast<int>(s % 12);
            p.nota_min = 60;  // C5–C6 en FL: rango estrecho
            p.nota_max = 72;
            for (const auto& o : Generador(reglas()).generar(p).opciones)
                for (const auto& n : o.notas) {
                    CHECK(n.altura >= 60);
                    CHECK(n.altura <= 72);
                }
        }
}

TEST_CASE("Ajustes: variedad 0 y 100 generan bien") {
    for (double v : {0.0, 100.0})
        for (const auto& e : kEstilos)
            for (uint64_t s = 1; s <= 20; ++s) {
                Peticion p;
                p.estilo = e;
                p.semilla = s;
                p.variedad = v;
                const auto r = Generador(reglas()).generar(p);
                REQUIRE(r.opciones.size() == 3);
                for (const auto& o : r.opciones) CHECK(medir(o).notasFueraDeEscala == 0);
            }
}

TEST_CASE("Ajustes: swing y humanización no cambian la progresión") {
    Peticion p;
    p.estilo = "trap";
    p.semilla = 9;
    const auto a = Generador(reglas()).generar(p);
    p.swing = 60;
    p.humanizar = 50;
    const auto b = Generador(reglas()).generar(p);
    for (size_t i = 0; i < 3; ++i) {
        CHECK(a.opciones[i].huella.progresion == b.opciones[i].huella.progresion);
        CHECK(a.opciones[i].notas.size() == b.opciones[i].notas.size());
        for (const auto& n : b.opciones[i].notas) {
            CHECK(n.inicio >= 0);
            CHECK(n.duracion > 0);
        }
    }
}

// ---------------------------------------------------------------- parte 4

TEST_CASE("Búsqueda: 10 opciones distintas que cumplen todas las reglas") {
    for (const auto& e : kEstilos)
        for (uint64_t s = 1; s <= 6; ++s) {
            const auto r = buscar(e, s);
            REQUIRE(r.opciones.size() == static_cast<size_t>(kLista));
            CHECK(r.candidatas == 400);
            CHECK(r.opciones.front().ritmo == "amplio");
            std::set<std::string> progresiones;
            for (const auto& o : r.opciones) {
                comprobarOpcion(o);
                CHECK(o.estilo == e);
                CHECK(o.puntuacion > 0);
                progresiones.insert(o.huella.progresion + "|" + std::to_string(o.huella.ritmo.size()));
            }
            CHECK(progresiones.size() == r.opciones.size());
            for (size_t i = 0; i < r.opciones.size(); ++i)
                for (size_t j = i + 1; j < r.opciones.size(); ++j)
                    CHECK(parecido(r.opciones[i].huella, r.opciones[j].huella) <= reglas().ajustes.parecido_max + 1e-9);
        }
}

TEST_CASE("Búsqueda: misma semilla y mismas candidatas = mismo resultado") {
    const auto a = buscar("trap", 9), b = buscar("trap", 9);
    REQUIRE(a.opciones.size() == b.opciones.size());
    for (size_t i = 0; i < a.opciones.size(); ++i) CHECK(a.opciones[i].huella.clave() == b.opciones[i].huella.clave());
}

TEST_CASE("Búsqueda: las elegidas puntúan más que una generación normal") {
    for (const auto& e : kEstilos) {
        double normal = 0, busqueda = 0;
        int n = 0, m = 0;
        for (uint64_t s = 1; s <= 10; ++s) {
            for (const auto& o : generar(e, s).opciones) {
                normal += puntuar(o, reglas()).total;
                ++n;
            }
            const auto r = buscar(e, s);
            for (int i = 0; i < kOpciones; ++i) {
                busqueda += r.opciones[static_cast<size_t>(i)].puntuacion;
                ++m;
            }
        }
        CHECK(busqueda / m > normal / n + 5);
    }
}

TEST_CASE("Búsqueda: la lista es variada (formas y variaciones distintas)") {
    for (const auto& e : kEstilos) {
        const auto r = buscar(e, 21, 2000);
        std::set<std::string> formas, variaciones;
        for (const auto& o : r.opciones) {
            formas.insert(o.forma);
            variaciones.insert(claveVariacion(o.variacion));
        }
        CHECK(formas.size() >= 5);
        CHECK(variaciones.size() >= 3);
    }
}

TEST_CASE("Búsqueda: respeta el tiempo y se puede parar") {
    Busqueda b;
    b.segundos = 0.3;
    b.minimo = 10;
    const auto t0 = std::chrono::steady_clock::now();
    const auto r = Generador(reglas()).buscar(peticion("trap", 3), b);
    const double t = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    CHECK(t < 1.5);
    CHECK(r.candidatas > 10);
    CHECK(r.opciones.size() == static_cast<size_t>(kLista));

    Busqueda c;
    c.segundos = 5;
    c.progreso = [](double, int n) { return n < 50; };
    const auto parada = Generador(reglas()).buscar(peticion("trap", 3), c);
    CHECK(parada.cancelada);
    CHECK(parada.opciones.empty());
}

TEST_CASE("Búsqueda: nada que ya esté en el historial") {
    Historial h;
    for (uint64_t s = 1; s <= 30; ++s) {
        const auto r = buscar("piano_emocional", s, 200, &h);
        for (const auto& o : r.opciones) {
            CHECK_FALSE(h.existe(o.huella));
            h.anadir(o.huella);
        }
    }
}

TEST_CASE("Candados: los compases bloqueados no cambian y el resto sí") {
    for (const auto& e : kEstilos)
        for (uint64_t s = 1; s <= 5; ++s) {
            auto antes = buscar(e, s).opciones;
            antes[0].bloqueados = 0b00001111;  // compases 1–4
            antes[3].bloqueados = 0b10100100;  // compases 3, 6 y 8
            antes[5].bloqueados = 0xFF;        // todo
            auto q = peticion(e, s);  // misma tonalidad, otra semilla
            q.semilla += 100;
            Busqueda bq;
            bq.segundos = 0;
            bq.minimo = 400;
            bq.anteriores = antes;
            const auto despues = Generador(reglas()).buscar(q, bq).opciones;
            REQUIRE(despues.size() == static_cast<size_t>(kLista));
            for (int i : {0, 3, 5}) {
                const auto& a = antes[static_cast<size_t>(i)];
                const auto& d = despues[static_cast<size_t>(i)];
                comprobarOpcion(d);
                CHECK(d.bloqueados == a.bloqueados);
                bool algoCambia = false;
                for (int c = 0; c < kCompases; ++c) {
                    const bool fijo = (a.bloqueados >> c) & 1;
                    // Un compás con candado suena igual, salvo una nota larga cortada al final del tramo.
                    if (fijo) {
                        auto antesC = notasDelCompas(a, c);
                        const bool previoLibre = c > 0 && !((a.bloqueados >> (c - 1)) & 1);
                        if (previoLibre) {  // un acorde que venía sonando de antes del candado no cuenta
                            auto x = conjunto(antesC), y = conjunto(notasDelCompas(d, c));
                            for (auto it = y.begin(); it != y.end();)
                                it = (std::get<0>(*it) == c * kCompas && !x.count(*it)) ? y.erase(it) : std::next(it);
                            for (auto it = x.begin(); it != x.end();)
                                it = (std::get<0>(*it) == c * kCompas && !y.count(*it)) ? x.erase(it) : std::next(it);
                            CHECK(x == y);
                        } else {
                            CHECK(mismasNotas(antesC, notasDelCompas(d, c)));
                        }
                    }
                    else algoCambia |= !mismasNotas(notasDelCompas(a, c), notasDelCompas(d, c));
                }
                if (a.bloqueados != 0xFF) CHECK(algoCambia);
            }
        }
}

TEST_CASE("Candados: si cambia la tonalidad no se aplican") {
    auto antes = buscar("trap", 4).opciones;
    antes[1].bloqueados = 0b11;
    auto p = peticion("trap", 4);
    p.tonica = (antes[1].tonica + 5) % 12;
    Busqueda b;
    b.segundos = 0;
    b.minimo = 200;
    b.anteriores = antes;
    const auto r = Generador(reglas()).buscar(p, b);
    CHECK_FALSE(r.aviso.empty());
    for (const auto& o : r.opciones) {
        CHECK(o.tonica == p.tonica);
        CHECK(o.bloqueados == 0);
    }
}

TEST_CASE("Historial en disco: se guarda, se lee y se recorta") {
    const auto ruta = (std::filesystem::temp_directory_path() / "pmidi_prueba_historial.jsonl").string();
    std::remove(ruta.c_str());
    std::vector<Generacion> gens;
    for (uint64_t s = 1; s <= 5; ++s) {
        Generacion g;
        g.fecha = "2026-12-22T20:0" + std::to_string(s);
        g.estilo = "rage_synth";
        g.tonica = 4;
        g.bpm = 150;
        g.opciones = buscar("rage_synth", s, 100).opciones;
        g.opciones[2].bloqueados = 0b101;
        gens.push_back(g);
    }
    REQUIRE(escribirHistorial(ruta, gens, 3));
    const auto leidas = leerHistorial(ruta);
    REQUIRE(leidas.size() == 3);  // las 3 más recientes
    CHECK(leidas.front().fecha == gens[2].fecha);
    CHECK(leidas.back().bpm == 150);
    const auto& a = gens[4].opciones[2];
    const auto& b = leidas.back().opciones[2];
    CHECK(b.bloqueados == 0b101);
    CHECK(b.huella.clave() == a.huella.clave());
    CHECK(b.notas.size() == a.notas.size());
    CHECK(std::abs(b.puntuacion - a.puntuacion) < 1e-9);
    std::remove(ruta.c_str());
    CHECK(leerHistorial(ruta).empty());  // sin archivo: historial vacío
}
