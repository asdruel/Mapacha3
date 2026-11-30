#pragma once

#include <array>
#include <cstdint>
#include <vector>
#include <Id.h>
#include <Matematica.h>

using Matriz4 = std::array<std::array<float, 4>, 4>;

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
    std::uint32_t  padre(std::uint32_t id) const;
    const Matriz4& matriz(std::uint32_t id) const;   // matriz mundo
    bool           visible(std::uint32_t id) const;

    // Escritura de valores de nodos que ya existen
    void posicionar(std::uint32_t id, const Mate::Trio& p);
    void escalar(std::uint32_t id, const Mate::Trio& s);
    void orientar(std::uint32_t id, const Mate::Cuate& q);
    void rotar(std::uint32_t id, const std::array<float, 3>& eje, float angulo);
    void mostrar(std::uint32_t id, bool valor);

    // Copia posición, giro, escala y visibilidad (lo usa clonar)
    void copiar_transformacion(std::uint32_t destino, std::uint32_t origen);

    // Pasada: calcula la matriz mundo de los nodos sucios
    void actualizar_matrices();

  private:
    std::vector<std::uint32_t> m_padre;
    std::vector<Mate::Trio>    m_pos;
    std::vector<Mate::Cuate>   m_giro;     // identidad = (0,0,0,1)
    std::vector<Mate::Trio>    m_escala;   // por defecto (1,1,1)
    std::vector<Matriz4>       m_matriz;   // matriz mundo
    std::vector<std::uint8_t>  m_sucio;
    std::vector<std::uint8_t>  m_visible;
};

// ---------------------------------------------------------------
// Tabla de dibujo: el índice es solo número de entrada.
// 'nodo' dice a qué nodo pertenece cada entrada.
// Se usa para tres tablas: mallas, textos del mundo y textos del HUD.
//
// Reglas que esta clase garantiza:
//   1. Las cuatro columnas tienen siempre el mismo largo.
//   2. Solo 'agregar' crea entradas.
// ---------------------------------------------------------------
class Tabla_dibujo
{
  public:
    // Única forma de crear una entrada. Todo por valor: copiar_nodo
    // llama a agregar con datos de la propia tabla.
    void agregar(std::uint32_t n, Malla m, Material mat,
                 Mate::Color c = Mate::Color{});

    std::size_t cantidad() const { return m_nodo.size(); }

    // Lectura por número de entrada
    std::uint32_t               nodo(std::size_t k) const;
    Malla                       malla(std::size_t k) const;
    Material                    material(std::size_t k) const;
    const Mate::Color& tinte(std::size_t k) const;

    // Cambia el tinte de todas las entradas de un nodo (recorre la tabla: no usar cada frame)
    void tintar_nodo(std::uint32_t nodo_id, const Mate::Color& c);

    // Duplica las entradas de 'origen' para 'destino' (lo usa clonar)
    void copiar_nodo(std::uint32_t origen, std::uint32_t destino);

  private:
    std::vector<std::uint32_t>        m_nodo;
    std::vector<Malla>                m_malla;
    std::vector<Material>             m_material;
    std::vector<Mate::Color> m_tinte;
};

class Escena
{
  public:

    // Lectura de las tablas de dibujo (solo const: no se pueden modificar desde fuera)
    const Tabla_dibujo& mallas() const     { return m_mallas; }       // shader principal
    const Tabla_dibujo& textos() const     { return m_textos; }       // texto en el mundo (cámara)
    const Tabla_dibujo& textos_hud() const { return m_textos_hud; }   // texto de pantalla (ortográfica)

    // Crea un nodo vacío (solo transformación). El padre debe existir ya.
    Modelo crear_nodo(Modelo padre = Modelo{});

    // Atajos: nodo + una entrada en la tabla correspondiente
    Modelo crear_modelo(Malla malla, Modelo padre = Modelo{}, Material material = Material{});
    Modelo crear_texto(Malla malla, Material material, Modelo padre = Modelo{});
    Modelo crear_texto_hud(Malla malla, Material material, Modelo padre = Modelo{});

    // Añade una malla a un nodo que ya existe (lo usa el Importador)
    void agregar_malla(Modelo nodo, Malla malla, Material material);

    // Cambia el tinte de todas las entradas de dibujo del nodo (recorre las tablas: no usar cada frame)
    void tinturar(Modelo id, const Mate::Color& c);

    // Copia el nodo, sus entradas y todo su subárbol
    Modelo clonar(Modelo origen, Modelo padre = Modelo{});

    // Pasada de matrices (delega en la tabla de nodos)
    void actualizar_matrices();

    void posicionar(Modelo id, const Mate::Trio& p);
    void escalar(Modelo id, const Mate::Trio& s);
    void escalar(Modelo id, float s);   // escala uniforme
    void orientar(Modelo id, const Mate::Cuate& q);
    void rotar(Modelo id, const std::array<float, 3>& eje, float angulo);
    void mostrar(Modelo id, bool valor);

    

    // Lectura (las usa el Renderizador)
    const Matriz4& matriz(Modelo id) const;
    bool visible(Modelo id) const;

  private:
    Tabla_nodo nodos;

    Tabla_dibujo m_mallas;
    Tabla_dibujo m_textos;
    Tabla_dibujo m_textos_hud;
};