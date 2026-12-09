#pragma once

#include <vector>
#include <cstdint>
#include <functional>
#include <Id.h>
#include <Matematica.h>

// Tabla de modelo: el índice es solo número de entrada.
// 'nodo' dice a qué nodo pertenece cada entrada.
// Se usa para tres tablas: mallas, textos del mundo y textos del HUD.
//
// Reglas que esta clase garantiza:
//   1. Las cuatro columnas tienen siempre el mismo largo.
//   2. Solo 'agregar' crea entradas.
// ---------------------------------------------------------------
class Tabla_modelo
{
  public:
    // Única forma de crear una entrada. Todo por valor: copiar_nodo
    // llama a agregar con datos de la propia tabla.

    Modelo agregar(Nodo n, Malla m, Material mat,
                 Mate::Color c = Mate::Color{}, Piel piel = Piel{});

    std::size_t obt_cantidad() const { return m_nodo.size(); }

    // Lectura por número de entrada
    Nodo obt_nodo(std::size_t k) const;
    Malla obt_malla(std::size_t k) const;
    Material obt_material(std::size_t k) const;
    const Mate::Color& obt_tinte(std::size_t k) const;
    Piel obt_piel(std::size_t k) const;   // fila en Tabla_skin, o ID_INVALIDO si no tiene

    // Cambia el tinte de todas las entradas de un nodo (recorre la tabla: no usar cada frame)
    void tintar(Modelo id, const Mate::Color& c);

    // Duplica las entradas de 'origen' para 'destino' (lo usa clonar).
    // 'traducir_skin' recibe la fila de skin de cada entrada copiada y devuelve la fila
    // que debe usar la copia (ID_INVALIDO se traduce a ID_INVALIDO).
    void copiar_nodo(Nodo origen, Nodo destino,
                 const std::function<Piel(Piel)>& traducir_piel);

  private:
    std::vector<Nodo> m_nodo;              // modelo → nodo
    std::vector<Modelo> m_modelo_de_nodo;    // nodo → modelo (la vuelta)
    std::vector<Malla> m_malla;
    std::vector<Material> m_material;
    std::vector<Mate::Color> m_tinte;
    std::vector<Piel> m_skin;
    
};