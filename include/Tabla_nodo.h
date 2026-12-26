#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>
#include <array>
#include <Id.h>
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
    Nodo agregar(Nodo p);

    std::size_t obt_cantidad() const { return m_padre.size(); }

    // Lectura
    Nodo obt_raiz(Nodo id) const;
    Nodo obt_padre(Nodo id) const;
    Nodo obt_primer_hijo(Nodo id) const;
    Nodo obt_siguiente_hermano(Nodo id) const;
    const std::array<std::array<float, 4>, 4>& obt_matriz(Nodo id) const;   // matriz mundo
    bool es_visible(Nodo id) const;

    bool es_vivo(Nodo id) const { return m_vivo[id.valor] != 0; }

    // Escritura de valores de nodos que ya existen
    void posicionar(Nodo id, const Mate::Trio& p);
    void trasladar(Nodo id, const Mate::Trio& delta);
    void escalar(Nodo id, const Mate::Trio& s);
    void orientar(Nodo id, const Mate::Cuate& q);
    void rotar(Nodo id, const std::array<float, 3>& eje, float angulo);
    void mostrar(Nodo id, bool valor);

    // Copia posición, giro, escala y visibilidad (lo usa clonar)
    void copiar_transformacion(Nodo destino, Nodo origen);

    // Pasada: calcula la matriz mundo de los nodos sucios
    void actualizar_matrices();

    bool desconectar(Nodo id);

    bool comprobar_vivo(Nodo id, const char* operacion) const;

  private:
    std::vector<Nodo> m_padre;
    std::vector<Nodo> m_primer_hijo;
    std::vector<Nodo> m_ultimo_hijo;        // solo sirve para añadir al final en O(1)
    std::vector<Nodo> m_siguiente_hermano;
    std::vector<Mate::Trio> m_pos;
    std::vector<Mate::Cuate> m_giro;     // identidad = (0,0,0,1)
    std::vector<Mate::Trio> m_escala;   // por defecto (1,1,1)
    std::vector<std::array<std::array<float, 4>, 4>> m_matriz;   // matriz mundo
    std::vector<std::uint8_t> m_sucio;
    std::vector<std::uint8_t> m_visible;

    void marcar_borrado(Nodo id);
    std::vector<std::uint8_t> m_vivo;
};