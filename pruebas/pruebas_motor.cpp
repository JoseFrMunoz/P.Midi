// Pruebas del motor de P.Midi (parte 1: solo acordes, estructura 4 + 4).
#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <map>
#include <set>

#include "generador.h"
#include "historial.h"
#include "informe.h"
#include "midi.h"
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
