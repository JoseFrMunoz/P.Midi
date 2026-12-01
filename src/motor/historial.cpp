#include "historial.h"

#include <fstream>

#include "nlohmann/json.hpp"

namespace pmidi {

bool Historial::guardar(const std::string& ruta) const {
    std::ofstream f(ruta, std::ios::binary);
    if (!f) return false;
    for (const auto& h : huellas_) {
        nlohmann::json j = {{"estilo", h.estilo}, {"productor", h.productor}, {"escala", h.escala},
                            {"progresion", h.progresion}, {"tonica", h.tonica},
                            {"ritmo", h.ritmo}, {"intervalos", h.intervalos}};
        f << j.dump() << '\n';
    }
    return static_cast<bool>(f);
}

bool Historial::cargar(const std::string& ruta) {
    std::ifstream f(ruta, std::ios::binary);
    if (!f) return false;
    std::string linea;
    while (std::getline(f, linea)) {
        if (linea.empty()) continue;
        try {
            const auto j = nlohmann::json::parse(linea);
            Huella h;
            h.estilo = j.value("estilo", "");
            h.productor = j.value("productor", "");
            h.escala = j.value("escala", "");
            h.progresion = j.value("progresion", "");
            h.tonica = j.value("tonica", 0);
            h.ritmo = j.value("ritmo", std::vector<int>{});
            h.intervalos = j.value("intervalos", std::vector<int>{});
            anadir(h);
        } catch (const std::exception&) {
            // Línea dañada: se ignora.
        }
    }
    return true;
}

}  // namespace pmidi
