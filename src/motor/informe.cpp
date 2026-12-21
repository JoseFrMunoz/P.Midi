#include "informe.h"

#include <algorithm>
#include <set>

#include "teoria.h"

namespace pmidi {

namespace {

// Acorde que suena al principio del medio compás m (0..15).
const Acorde* acordeEn(const Opcion& o, int m) {
    for (const auto& a : o.acordes)
        if (a.inicio <= 2 * m && 2 * m < a.inicio + a.duracion) return &a;
    return nullptr;
}

}  // namespace

Metricas medir(const Opcion& o) {
    Metricas m;
    m.acordes = static_cast<int>(o.acordes.size());
    std::set<std::string> distintos;
    int voces = 0, color = 0;
    for (const auto& a : o.acordes) {
        if (a.inicio < 16) distintos.insert(a.grado + ":" + a.tipo);
        if (a.inicio % 4 == 2) ++m.compasesPartidos;
        m.maxTiemposAcorde = std::max(m.maxTiemposAcorde, a.duracion);
        voces += static_cast<int>(a.voz.size());
        const auto* iv = intervalosTipo(a.tipo);
        if (iv && std::any_of(iv->begin(), iv->end(), [](int x) { return x >= 10; })) ++color;
    }
    m.distintosEnA = static_cast<int>(distintos.size());
    m.notasPorAcorde = m.acordes ? static_cast<double>(voces) / m.acordes : 0;
    m.pctColor = m.acordes ? 100.0 * color / m.acordes : 0;
    for (int k = 0; k < 4; ++k) {
        bool igual = true;
        for (int h = 0; h < 2; ++h) {
            const auto* x = acordeEn(o, 2 * k + h);
            const auto* y = acordeEn(o, 2 * (k + 4) + h);
            if (!x || !y || x->grado != y->grado || x->tipo != y->tipo) igual = false;
        }
        m.compasesIgualesEnA2 += igual;
    }
    std::set<int> golpes;
    const auto& esc = escalaMenor();
    for (const auto& n : o.notas) {
        golpes.insert(n.inicio);
        const int rel = ((n.altura - o.tonica) % 12 + 12) % 12;
        if (std::find(esc.begin(), esc.end(), rel) == esc.end()) ++m.notasFueraDeEscala;
        m.grave = std::min(m.grave, n.altura);
        m.agudo = std::max(m.agudo, n.altura);
    }
    m.golpesPorCompas = static_cast<double>(golpes.size()) / kCompases;
    return m;
}

}  // namespace pmidi
