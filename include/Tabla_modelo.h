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

    void agregar(std::uint32_t n, Malla m, Material mat,
                 Mate::Color c = Mate::Color{}, std::uint32_t skin = ID_INVALIDO);

    std::size_t obt_cantidad() const { return m_nodo.size(); }

    // Lectura por número de entrada
    std::uint32_t obt_nodo(std::size_t k) const;
    Malla obt_malla(std::size_t k) const;
    Material obt_material(std::size_t k) const;
    const Mate::Color& obt_tinte(std::size_t k) const;
    std::uint32_t obt_piel(std::size_t k) const;   // fila en Tabla_skin, o ID_INVALIDO si no tiene

    // Cambia el tinte de todas las entradas de un nodo (recorre la tabla: no usar cada frame)
    void tintar_nodo(std::uint32_t nodo_id, const Mate::Color& c);

    // Duplica las entradas de 'origen' para 'destino' (lo usa clonar).
    // 'traducir_skin' recibe la fila de skin de cada entrada copiada y devuelve la fila
    // que debe usar la copia (ID_INVALIDO se traduce a ID_INVALIDO).
    void copiar_nodo(std::uint32_t origen, std::uint32_t destino,
                     const std::function<std::uint32_t(std::uint32_t)>& traducir_skin);

  private:
    std::vector<std::uint32_t> m_nodo;
    std::vector<std::uint32_t> m_siguiente_entrada;   // por entrada: la siguiente entrada del MISMO nodo
    std::vector<std::uint32_t> m_primera_entrada;     // por nodo: su primera entrada
    std::vector<std::uint32_t> m_ultima_entrada; 
    std::vector<Malla> m_malla;
    std::vector<Material> m_material;
    std::vector<Mate::Color> m_tinte;
    std::vector<std::uint32_t> m_skin;

 
};