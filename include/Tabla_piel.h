#pragma once

#include <array>
#include <cstddef>
#include <vector>
#include <Id.h>

class Escena;
class Gestor;

// ---------------------------------------------------------------
// Tabla de piel: una fila por INSTANCIA animada con esqueleto.
// Cada fila guarda el esqueleto (datos compartidos), el mapeo de nodos
// de esa copia y la paleta de huesos ya calculada para el frame.
//
// Reglas que esta clase garantiza:
//   1. Las tres columnas tienen siempre el mismo largo.
//   2. Solo 'agregar' crea filas.
// ---------------------------------------------------------------
class Tabla_piel
{
  public:
    // Crea una fila nueva y devuelve su Piel.
    Piel agregar(Esqueleto esqueleto, std::vector<Nodo> nodos);

    std::size_t obt_cantidad() const { return m_esqueleto.size(); }

    Esqueleto obt_esqueleto(Piel id) const;
    const std::vector<Nodo>& obt_nodos(Piel id) const;
    const std::vector<std::array<std::array<float, 4>, 4>>& obt_paleta(Piel id) const;

    // Recalcula la paleta de TODAS las filas. Va después de actualizar_matrices().
    void actualizar_paletas(const Escena& escena, const Gestor& gestor);

    const std::vector<std::array<std::array<float, 3>, 3>>& obt_paleta_normal(Piel id) const;

  private:
    std::vector<Esqueleto> m_esqueleto;
    std::vector<std::vector<Nodo>> m_nodos;
    std::vector<std::vector<std::array<std::array<float, 4>, 4>>> m_paleta;
    std::vector<std::vector<std::array<std::array<float, 3>, 3>>> m_paleta_normal;
};