#pragma once

#include <array>
#include <cstdint>
#include <vector>
#include <Id.h>
#include <Matematica.h>
#include <Animacion.h>
#include <functional>
#include <map>


using Matriz4 = std::array<std::array<float, 4>, 4>;

// nodo original -> nodo copia (lo devuelve Escena::clonar)
using Mapa_nodos = std::map<std::uint32_t, std::uint32_t>;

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
    std::vector<Mate::Trio>    m_pos;
    std::vector<Mate::Cuate>   m_giro;     // identidad = (0,0,0,1)
    std::vector<Mate::Trio>    m_escala;   // por defecto (1,1,1)
    std::vector<Matriz4>       m_matriz;   // matriz mundo
    std::vector<std::uint8_t>  m_sucio;
    std::vector<std::uint8_t>  m_visible;
    std::vector<std::uint32_t> m_primer_hijo;
    std::vector<std::uint32_t> m_ultimo_hijo;        // solo sirve para añadir al final en O(1)
    std::vector<std::uint32_t> m_siguiente_hermano;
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
                 Mate::Color c = Mate::Color{}, std::uint32_t skin = ID_INVALIDO);

    std::size_t cantidad() const { return m_nodo.size(); }

    // Lectura por número de entrada
    std::uint32_t nodo(std::size_t k) const;
    Malla malla(std::size_t k) const;
    Material material(std::size_t k) const;
    const Mate::Color& tinte(std::size_t k) const;
    std::uint32_t skin(std::size_t k) const;   // fila en Tabla_skin, o ID_INVALIDO si no tiene

    // Cambia el tinte de todas las entradas de un nodo (recorre la tabla: no usar cada frame)
    void tintar_nodo(std::uint32_t nodo_id, const Mate::Color& c);

    // Duplica las entradas de 'origen' para 'destino' (lo usa clonar).
    // 'traducir_skin' recibe la fila de skin de cada entrada copiada y devuelve la fila
    // que debe usar la copia (ID_INVALIDO se traduce a ID_INVALIDO).
    void copiar_nodo(std::uint32_t origen, std::uint32_t destino,
                     const std::function<std::uint32_t(std::uint32_t)>& traducir_skin);

  private:
    std::vector<std::uint32_t> m_nodo;
    std::vector<Malla> m_malla;
    std::vector<Material> m_material;
    std::vector<Mate::Color> m_tinte;
    std::vector<std::uint32_t> m_skin;

    std::vector<std::uint32_t> m_siguiente_entrada;   // por entrada: la siguiente entrada del MISMO nodo
    std::vector<std::uint32_t> m_primera_entrada;     // por nodo: su primera entrada
    std::vector<std::uint32_t> m_ultima_entrada; 
};

// ---------------------------------------------------------------
// Tabla de skins: una fila por INSTANCIA animada con esqueleto.
// Cada fila guarda el esqueleto (datos compartidos), el mapeo de nodos
// de esa copia y la paleta de huesos ya calculada para el frame.
//
// Reglas que esta clase garantiza:
//   1. Las tres columnas tienen siempre el mismo largo.
//   2. Solo 'agregar' crea filas.
// ---------------------------------------------------------------
class Tabla_skin
{
  public:
    // Devuelve el índice de la fila nueva.
    std::uint32_t agregar(Esqueleto esqueleto, std::vector<Modelo> nodos);

    std::size_t cantidad() const { return m_esqueleto.size(); }

    Esqueleto                   esqueleto(std::uint32_t i) const;
    const std::vector<Modelo>&  nodos(std::uint32_t i) const;
    const std::vector<Matriz4>& paleta(std::uint32_t i) const;

    // Recalcula la paleta de TODAS las filas. Va después de actualizar_matrices().
    void actualizar_paletas(const class Escena& escena, const class Gestor& gestor);

  private:
    std::vector<Esqueleto>           m_esqueleto;
    std::vector<std::vector<Modelo>> m_nodos;
    std::vector<std::vector<Matriz4>> m_paleta;
};

class Escena
{
  public:

    // Lectura de las tablas de dibujo (solo const: no se pueden modificar desde fuera)
    const Tabla_dibujo& mallas() const     { return m_mallas; }       // shader principal
    const Tabla_dibujo& textos() const     { return m_textos; }       // texto en el mundo (cámara)
    const Tabla_dibujo& textos_hud() const { return m_textos_hud; }   // texto de pantalla (ortográfica)
    const Tabla_dibujo& formas_hud() const { return m_formas_hud; }   // formas de pantalla (ortográfica, shader principal)

    // Crea un nodo vacío (solo transformación). El padre debe existir ya.
    Modelo crear_nodo(Modelo padre = Modelo{});

    // Atajos: nodo + una entrada en la tabla correspondiente
    Modelo crear_modelo(Malla malla, Modelo padre = Modelo{}, Material material = Material{});
    Modelo crear_texto(Malla malla, Material material, Modelo padre = Modelo{});
    Modelo crear_texto_hud(Malla malla, Material material, Modelo padre = Modelo{});
    Modelo crear_forma_hud(Malla malla, Material material, Modelo padre = Modelo{});

    // 'skin' = fila de la Tabla_skin (ver crear_skin), o ID_INVALIDO si la malla no tiene esqueleto
    void agregar_malla(Modelo nodo, Malla malla, Material material, std::uint32_t skin = ID_INVALIDO);

    // Registra una instancia con esqueleto y devuelve su fila en la Tabla_skin.
    std::uint32_t crear_skin(Esqueleto esqueleto, std::vector<Modelo> nodos);

    // Recalcula las paletas de todas las instancias con esqueleto.
    // Llamar DESPUÉS de actualizar_matrices().
    void actualizar_paletas(const Gestor& gestor);

    const Tabla_skin& skins() const { return m_skins; }

    // Cambia el tinte de todas las entradas de dibujo del nodo (recorre las tablas: no usar cada frame)
    void tinturar(Modelo id, const Mate::Color& c);

    // Copia el nodo, sus entradas y todo su subárbol
    Modelo clonar(Modelo origen, Modelo padre = Modelo{});

        // Igual que clonar, pero además devuelve en 'mapa' la correspondencia nodo original -> nodo copia
    // (se vacía al empezar). Cada fila de skin usada por las mallas copiadas se duplica:
    // la copia tiene su propia paleta y sus propios huesos.
    Modelo clonar(Modelo origen, Modelo padre, Mapa_nodos& mapa);

    // Pasada de matrices (delega en la tabla de nodos)
    void actualizar_matrices();

    void posicionar(Modelo id, const Mate::Trio& p);
    void trasladar(Modelo id, const Mate::Trio& d);
    void escalar(Modelo id, const Mate::Trio& s);
    void escalar(Modelo id, float s);   // escala uniforme
    void orientar(Modelo id, const Mate::Cuate& q);
    void rotar(Modelo id, const std::array<float, 3>& eje, float angulo);
    void mostrar(Modelo id, bool valor);

    

    // Lectura (las usa el Renderizador)
    const Matriz4& matriz(Modelo id) const;
    bool visible(Modelo id) const;

  private:

    // Copia solo nodos y transformaciones (sin entradas de dibujo) y rellena 'mapa'.
    // 'cantidad_inicial' es el número de nodos antes de empezar a clonar.
    Modelo clonar_estructura(Modelo origen, Modelo padre, std::uint32_t cantidad_inicial, Mapa_nodos& mapa);

    Tabla_nodo nodos;

    Tabla_dibujo m_mallas;
    Tabla_dibujo m_textos;
    Tabla_dibujo m_textos_hud;
    Tabla_dibujo m_formas_hud;
    Tabla_skin m_skins;
};