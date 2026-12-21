// Historial de huellas: lo que ya salió no vuelve a salir (ni nada muy parecido).
#pragma once

#include <set>
#include <string>
#include <vector>

#include "melodia.h"

namespace pmidi {

class Historial {
public:
    // Exactamente igual a algo del historial.
    bool existe(const Huella& h) const;
    // Igual o con un parecido mayor que `umbral` a algo del historial (mismo estilo, cualquier tonalidad).
    bool contiene(const Huella& h, double umbral = 0.85) const;
    void anadir(const Huella& h);
    void borrar();
    size_t tam() const { return huellas_.size(); }
    const std::vector<Huella>& huellas() const { return huellas_; }

    // Guardado en disco (JSON, una huella por línea). La interfaz lo usará en la parte 4.
    bool guardar(const std::string& ruta) const;
    bool cargar(const std::string& ruta);

private:
    std::vector<Huella> huellas_;
    std::set<std::string> claves_;
};

}  // namespace pmidi
