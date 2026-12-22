#include "puntuacion.h"

#include <algorithm>
#include <cmath>
#include <set>

#include "informe.h"
#include "teoria.h"

namespace pmidi {

namespace {

bool conColor(const std::string& tipo) {
    const auto* iv = intervalosTipo(tipo);
    return iv && std::any_of(iv->begin(), iv->end(), [](int x) { return x >= 10; });
}

double relativo(const Pesos& p, const std::string& k) {
    double maximo = 0;
    for (const auto& [x, v] : p) maximo = std::max(maximo, v);
    const auto it = p.find(k);
    return (maximo <= 0 || it == p.end()) ? 0.0 : it->second / maximo;
}

double banda(double x, double lo, double hi, double caida) {
    if (x < lo) return std::max(0.0, 1.0 - (lo - x) / caida);
    if (x > hi) return std::max(0.0, 1.0 - (x - hi) / caida);
    return 1.0;
}

}  // namespace

// Clave de la variación (====, xxxx...) a partir de la descripción que guarda la opción.
std::string claveVariacion(const std::string& d) {
    if (d.rfind("compases 5–8 sobre otro grado", 0) == 0) return "xxxx";
    if (d.rfind("compás 8 otro acorde", 0) == 0) return "===x";
    if (d.rfind("compás 8 otro color", 0) == 0) return "===c";
    if (d.rfind("compases 7–8", 0) == 0) return "==xx";
    if (d.rfind("otro color en la mitad", 0) == 0) return "cccc";
    if (d == "igual") return "====";
    return "";
}

double colorDePP(const Estilo& e) {
    double total = 0, color = 0;
    for (const auto& [grado, tipos] : e.tipo_por_grado) {
        double peso = 0;  // cuánto aparece el grado: inicio + llegadas
        const auto it = e.inicio.find(grado);
        if (it != e.inicio.end()) peso += it->second;
        for (const auto& [desde, sig] : e.transiciones) {
            const auto jt = sig.find(grado);
            if (jt != sig.end()) peso += jt->second;
        }
        double suma = 0;
        for (const auto& [t, v] : tipos) suma += v;
        if (suma <= 0) continue;
        for (const auto& [t, v] : tipos) {
            if (!intervalosTipo(t) || e.excluir.count(t)) continue;
            total += peso * v / suma;
            if (conColor(t)) color += peso * v / suma;
        }
    }
    return total > 0 ? 100.0 * color / total : 50.0;
}

Puntuacion puntuar(const Opcion& o, const Reglas& r) {
    Puntuacion p;
    const auto it = r.estilos.find(o.estilo);
    if (it == r.estilos.end() || o.acordes.empty()) return p;
    const Estilo& e = it->second;
    const Ajustes& aj = r.ajustes;
    const Metricas m = medir(o);

    // ---- armonía: lo que P.P. hace, frente a lo que más hace
    double trans = 0, tipos = 0;
    int nTrans = 0;
    for (size_t i = 0; i < o.acordes.size(); ++i) {
        const auto& a = o.acordes[i];
        const auto tg = e.tipo_por_grado.find(a.grado);
        tipos += tg == e.tipo_por_grado.end() ? 0.0 : std::sqrt(relativo(tg->second, a.tipo));
        if (i + 1 < o.acordes.size() && o.acordes[i + 1].grado != a.grado) {
            const auto tr = e.transiciones.find(a.grado);
            trans += tr == e.transiciones.end() ? 0.0 : std::sqrt(relativo(tr->second, o.acordes[i + 1].grado));
            ++nTrans;
        }
    }
    tipos /= static_cast<double>(o.acordes.size());
    trans = nTrans ? trans / nTrans : 0.5;  // un solo grado: ni premio ni castigo
    p.armonia = 0.6 * trans + 0.4 * tipos;

    // ---- riqueza: acordes distintos en 1–4 y color
    const auto ad = aj.punto_acordes_distintos.find(std::clamp(m.distintosEnA, 1, 4));
    const double distintos = ad == aj.punto_acordes_distintos.end() ? 0.5 : ad->second;
    const double objetivo = std::min(90.0, colorDePP(e) + aj.color_extra);
    const double color = 1.0 - std::min(1.0, std::abs(m.pctColor - objetivo) / 45.0);
    p.riqueza = 0.55 * distintos + 0.45 * color;

    // ---- ritmo: golpes por compás y compases con ritmos distintos
    std::vector<std::set<int>> compases(kCompases);
    for (const auto& n : o.notas) {
        const int c = n.inicio / kCompas;
        if (c >= 0 && c < kCompases) compases[static_cast<size_t>(c)].insert((n.inicio % kCompas) / kSemicorchea);
    }
    const size_t patrones = std::set<std::set<int>>(compases.begin(), compases.end()).size();
    const double variedadRitmo = patrones >= 3 ? 1.0 : patrones == 2 ? 0.7 : 0.3;
    p.ritmo = 0.6 * banda(m.golpesPorCompas, aj.golpes_min, aj.golpes_max, 2.0) + 0.4 * variedadRitmo;

    // ---- voces: notas comunes y voz de arriba
    double comunes = 0, arriba = 0;
    int pares = 0;
    for (size_t i = 0; i + 1 < o.acordes.size(); ++i) {
        const auto& x = o.acordes[i].voz;
        const auto& y = o.acordes[i + 1].voz;
        if (x.empty() || y.empty() || x == y) continue;
        int c = 0;
        for (int n : y) c += std::find(x.begin(), x.end(), n) != x.end();
        comunes += std::min(1.0, c / 2.0);
        arriba += 1.0 - std::min(1.0, std::abs(y.back() - x.back()) / 9.0);
        ++pares;
    }
    p.voces = pares ? 0.5 * comunes / pares + 0.5 * arriba / pares : 0.7;

    // ---- estructura: la variación de 5–8
    Pesos var;
    for (const auto& [k, v] : e.variaciones) {
        const auto w = aj.peso_variacion.find(k);
        var[k] = v * (w == aj.peso_variacion.end() ? 1.0 : w->second);
    }
    const std::string cv = claveVariacion(o.variacion);
    p.estructura = cv.empty() ? 0.6 : std::sqrt(relativo(var, cv));  // con candados: neutro

    // ---- equilibrio: compases partidos
    const int partidos = m.compasesPartidos;
    p.equilibrio = partidos == 0 ? 0.6 : partidos <= 4 ? 1.0 : partidos <= 6 ? 0.8 : 0.5;
    if (m.maxTiemposAcorde > aj.max_tiempos_acorde) p.equilibrio *= 0.5;

    auto w = [&](const char* k) {
        const auto x = aj.peso_puntuacion.find(k);
        return x == aj.peso_puntuacion.end() ? 0.0 : x->second;
    };
    const double suma = w("armonia") + w("riqueza") + w("ritmo") + w("voces") + w("estructura") + w("equilibrio");
    p.total = suma <= 0 ? 0
                        : 100.0 *
                              (w("armonia") * p.armonia + w("riqueza") * p.riqueza + w("ritmo") * p.ritmo +
                               w("voces") * p.voces + w("estructura") * p.estructura + w("equilibrio") * p.equilibrio) /
                              suma;
    return p;
}

}  // namespace pmidi
