#include "informe.h"

#include <algorithm>
#include <cmath>
#include <set>

#include "teoria.h"

namespace pmidi {

std::string categoriaIntervalo(int d) {
    const int a = std::abs(d);
    if (a == 0) return "repetir";
    if (a <= 2) return "1-2 st";
    if (a <= 4) return "3-4 st";
    if (a == 5 || a == 7) return "5 y 7 st";
    if (a >= 12) return "octava o más";
    return "otros saltos";
}

std::map<std::string, double> categoriasPerfil(const Perfil& p) {
    std::map<std::string, double> c;
    double t = 0;
    for (const auto& [d, w] : p.intervalos) {
        c[categoriaIntervalo(d)] += w;
        t += w;
    }
    for (auto& [k, v] : c) v = t > 0 ? 100 * v / t : 0;
    return c;
}

Metricas medir(const Melodia& m, const Reglas& r) {
    Metricas x;
    const Escala& e = r.escala(m.escala);
    std::vector<const Nota*> esq;
    for (const auto& n : m.notas) {
        if (n.acorde) continue;
        if (n.adorno) ++x.adornos;
        else esq.push_back(&n);
    }
    x.notas = static_cast<int>(esq.size());
    if (esq.empty()) return x;

    std::set<int> compases;
    int enAcorde = 0, pulso = 0, pulsoAcorde = 0;
    std::vector<int> alturas;
    for (const Nota* n : esq) {
        compases.insert(n->inicio / kCompas);
        alturas.push_back(n->altura);
        // Posición en la rejilla sin humanizar: la semicorchea más cercana.
        const int sc = static_cast<int>(std::lround(static_cast<double>(n->inicio) / kSemicorchea));
        const int pc = ((n->altura - m.tonica) % 12 + 12) % 12;
        const size_t medio = static_cast<size_t>(std::clamp(sc / 8, 0, 2 * kCompases - 1));
        const bool ac = medio < m.clasesAcorde.size() &&
                        std::find(m.clasesAcorde[medio].begin(), m.clasesAcorde[medio].end(), pc) != m.clasesAcorde[medio].end();
        enAcorde += ac;
        if (sc % 4 == 0) {
            ++pulso;
            pulsoAcorde += ac;
        }
        const auto it = std::find(e.notas.begin(), e.notas.end(), pc);
        std::string g;
        if (it != e.notas.end()) {
            g = e.pasos[static_cast<size_t>(it - e.notas.begin())];
        } else {
            static const char* crom[] = {"1", "b2", "2", "b3", "3", "4", "#4", "5", "b6", "6", "b7", "7"};
            g = std::string("color ") + crom[pc];
        }
        x.grados[g] += 1;
    }
    for (auto& [k, v] : x.grados) v = 100 * v / x.notas;
    x.notasPorCompas = static_cast<double>(x.notas) / static_cast<double>(compases.size());
    x.pctAcorde = 100.0 * enAcorde / x.notas;
    x.pctAcordePulso = pulso ? 100.0 * pulsoAcorde / pulso : 0;

    for (size_t i = 1; i < esq.size(); ++i) x.intervalos[categoriaIntervalo(esq[i]->altura - esq[i - 1]->altura)] += 1;
    if (esq.size() > 1)
        for (auto& [k, v] : x.intervalos) v = 100 * v / static_cast<double>(esq.size() - 1);

    // Ráfagas: notas del esqueleto seguidas de un adorno con la misma altura.
    int conRafaga = 0;
    std::vector<const Nota*> mel;
    for (const auto& n : m.notas)
        if (!n.acorde) mel.push_back(&n);
    for (size_t i = 0; i + 1 < mel.size(); ++i)
        if (!mel[i]->adorno && mel[i + 1]->adorno && mel[i + 1]->altura == mel[i]->altura) ++conRafaga;
    x.pctRafaga = 100.0 * conRafaga / x.notas;

    std::sort(alturas.begin(), alturas.end());
    x.rango = alturas.back() - alturas.front();
    x.registroMediana = alturas[alturas.size() / 2];
    return x;
}

}  // namespace pmidi
