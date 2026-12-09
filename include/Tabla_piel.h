#pragma once

#include <array>
#include <vector>
#include <Id.h>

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
    // Devuelve el índice de la fila nueva.
    std::uint32_t agregar(Esqueleto esqueleto, std::vector<Modelo> nodos);

    std::size_t cantidad() const { return m_esqueleto.size(); }

    Esqueleto esqueleto(std::uint32_t i) const;
    const std::vector<Modelo>& nodos(std::uint32_t i) const;
    const std::vector<std::array<std::array<float, 4>, 4>>& paleta(std::uint32_t i) const;

    // Recalcula la paleta de TODAS las filas. Va después de actualizar_matrices().
    void actualizar_paletas(const class Escena& escena, const class Gestor& gestor);

  private:
    std::vector<std::vector<Modelo>> m_nodos;
    std::vector<Esqueleto> m_esqueleto;
    std::vector<std::vector<std::array<std::array<float, 4>, 4>>> m_paleta;
};