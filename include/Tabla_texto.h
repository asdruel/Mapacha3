#pragma once

#include <cstddef>
#include <vector>
#include <Id.h>
#include <Matematica.h>

// Tabla de texto: una columna por texto dibujable. El índice es el número de fila.
// 'm_nodo' dice a qué nodo pertenece cada fila; 'm_texto_de_nodo' hace el camino inverso
// (un nodo, como máximo un texto).
// Se usa para dos tablas: texto del mundo y texto del HUD. La fila se devuelve como 'Texto'
// y Escena la reetiqueta como 'Texto_hud' cuando corresponde.
//
// Reglas que esta clase garantiza:
//   1. Las columnas m_nodo, m_malla, m_fuente y m_color tienen siempre el mismo largo.
//   2. Solo 'agregar' crea filas.
//   3. Un nodo tiene como máximo un texto.
// ---------------------------------------------------------------
class Tabla_texto
{
  public:
    Texto agregar(Nodo n, Malla m, Fuente f, Mate::Color c = Mate::Color{});

    std::size_t obt_cantidad() const { return m_nodo.size(); }

    // Lectura por número de fila
    Nodo obt_nodo(std::size_t k) const;
    Malla obt_malla(std::size_t k) const;
    Fuente obt_fuente(std::size_t k) const;
    const Mate::Color& obt_color(std::size_t k) const;

    // Cambia el color de la fila 'id' (acceso directo)
    void tintar(Texto id, const Mate::Color& c);

    // Duplica el texto del nodo 'origen' para el nodo 'destino' (lo usa clonar).
    // Si el origen no tiene texto, no hace nada.
    void copiar_nodo(Nodo origen, Nodo destino);

  private:
    std::vector<Nodo> m_nodo;               // texto → nodo
    std::vector<Malla> m_malla;
    std::vector<Fuente> m_fuente;
    std::vector<Mate::Color> m_color;
    std::vector<Texto> m_texto_de_nodo;     // nodo → texto (la vuelta)
};