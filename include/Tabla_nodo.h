#pragma once
#include <vector>
#include <array>
#include <cstdint>
#include <Matematica.h>
// ---------------------------------------------------------------
// Tabla de nodos: el índice ES el id. Todo nodo tiene una fila aquí.
//
// Reglas que esta clase garantiza:
//   1. Todas las columnas tienen siempre el mismo largo.
//   2. padre[i] < i (o ID_INVALIDO si es raíz).
//   3. Solo 'agregar' crea filas.
// ---------------------------------------------------------------
class Tabla_nodo
{
  public:
    // Única forma de crear un nodo. El padre debe existir ya.
    std::uint32_t agregar(std::uint32_t p);

    std::size_t cantidad() const { return m_padre.size(); }

    // Lectura
    std::uint32_t padre(std::uint32_t id) const;
    const std::array<std::array<float, 4>, 4>& matriz(std::uint32_t id) const;   // matriz mundo
    bool visible(std::uint32_t id) const;

    // Escritura de valores de nodos que ya existen
    void posicionar(std::uint32_t id, const Mate::Trio& p);
    void trasladar(std::uint32_t id, const Mate::Trio& delta);
    void escalar(std::uint32_t id, const Mate::Trio& s);
    void orientar(std::uint32_t id, const Mate::Cuate& q);
    void rotar(std::uint32_t id, const std::array<float, 3>& eje, float angulo);
    void mostrar(std::uint32_t id, bool valor);

    // Copia posición, giro, escala y visibilidad (lo usa clonar)
    void copiar_transformacion(std::uint32_t destino, std::uint32_t origen);

    // Pasada: calcula la matriz mundo de los nodos sucios
    void actualizar_matrices();

    // Lectura (junto a padre, matriz, visible)
    std::uint32_t primer_hijo(std::uint32_t id) const;
    std::uint32_t siguiente_hermano(std::uint32_t id) const;

  private:
    std::vector<std::uint32_t> m_padre;
    std::vector<Mate::Trio> m_pos;
    std::vector<Mate::Cuate> m_giro;     // identidad = (0,0,0,1)
    std::vector<Mate::Trio> m_escala;   // por defecto (1,1,1)
    std::vector<std::array<std::array<float, 4>, 4>> m_matriz;   // matriz mundo
    std::vector<std::uint8_t> m_sucio;
    std::vector<std::uint8_t> m_visible;
    std::vector<std::uint32_t> m_primer_hijo;
    std::vector<std::uint32_t> m_ultimo_hijo;        // solo sirve para añadir al final en O(1)
    std::vector<std::uint32_t> m_siguiente_hermano;
};