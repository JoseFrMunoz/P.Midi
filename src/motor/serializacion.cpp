#include "serializacion.h"

#include <fstream>

namespace pmidi {

using json = nlohmann::json;

json opcionAJson(const Opcion& o) {
    json acordes = json::array(), notas = json::array();
    for (const auto& a : o.acordes) acordes.push_back({a.grado, a.tipo, a.inicio, a.duracion, a.voz});
    for (const auto& n : o.notas) notas.push_back({n.inicio, n.duracion, n.altura, n.velocity, static_cast<int>(n.capa)});
    return {{"estilo", o.estilo},         {"tonica", o.tonica},   {"forma", o.forma},
            {"variacion", o.variacion},   {"ritmo", o.ritmo},     {"acordes", acordes},
            {"notas", notas},             {"puntuacion", o.puntuacion}, {"bloqueados", o.bloqueados},
            {"huella", {o.huella.progresion, o.huella.ritmo}}};
}

Opcion opcionDeJson(const json& j) {
    Opcion o;
    o.estilo = j.at("estilo").get<std::string>();
    o.tonica = j.at("tonica").get<int>();
    o.forma = j.value("forma", "");
    o.variacion = j.value("variacion", "");
    o.ritmo = j.value("ritmo", "estilo");
    o.puntuacion = j.value("puntuacion", 0.0);
    o.bloqueados = j.value("bloqueados", 0) & 0xFF;
    for (const auto& a : j.at("acordes"))
        o.acordes.push_back({a.at(0).get<std::string>(), a.at(1).get<std::string>(), a.at(2).get<int>(),
                             a.at(3).get<int>(), a.at(4).get<std::vector<int>>()});
    for (const auto& n : j.at("notas")) {
        Nota x;
        x.inicio = n.at(0).get<int>();
        x.duracion = n.at(1).get<int>();
        x.altura = n.at(2).get<int>();
        x.velocity = n.at(3).get<int>();
        o.notas.push_back(x);
    }
    o.huella.estilo = o.estilo;
    o.huella.tonica = o.tonica;
    if (j.contains("huella")) {
        o.huella.progresion = j.at("huella").at(0).get<std::string>();
        o.huella.ritmo = j.at("huella").at(1).get<std::vector<int>>();
    } else {
        o.huella = calcularHuella(o);
    }
    return o;
}

json generacionAJson(const Generacion& g) {
    json ops = json::array();
    for (const auto& o : g.opciones) ops.push_back(opcionAJson(o));
    return {{"fecha", g.fecha}, {"estilo", g.estilo}, {"tonica", g.tonica}, {"bpm", g.bpm}, {"opciones", ops}};
}

Generacion generacionDeJson(const json& j) {
    Generacion g;
    g.fecha = j.value("fecha", "");
    g.estilo = j.at("estilo").get<std::string>();
    g.tonica = j.at("tonica").get<int>();
    g.bpm = j.value("bpm", 140.0);
    for (const auto& o : j.at("opciones")) g.opciones.push_back(opcionDeJson(o));
    return g;
}

std::vector<Generacion> leerHistorial(const std::string& ruta) {
    std::vector<Generacion> out;
    std::ifstream f(ruta, std::ios::binary);
    std::string linea;
    while (f && std::getline(f, linea)) {
        if (linea.empty()) continue;
        try {
            out.push_back(generacionDeJson(json::parse(linea)));
        } catch (const std::exception&) {
            // Línea dañada (o de otra versión): se ignora.
        }
    }
    return out;
}

bool escribirHistorial(const std::string& ruta, const std::vector<Generacion>& generaciones, size_t maximo) {
    const std::string temporal = ruta + ".tmp";
    {
        std::ofstream f(temporal, std::ios::binary | std::ios::trunc);
        if (!f) return false;
        const size_t desde = generaciones.size() > maximo ? generaciones.size() - maximo : 0;
        for (size_t i = desde; i < generaciones.size(); ++i) f << generacionAJson(generaciones[i]).dump() << '\n';
        if (!f) return false;
    }
    // Se escribe aparte y se cambia de nombre: si FL se cierra a medias, el historial no se pierde.
    std::remove(ruta.c_str());
    return std::rename(temporal.c_str(), ruta.c_str()) == 0;
}

}  // namespace pmidi
