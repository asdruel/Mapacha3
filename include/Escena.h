#pragma once

#include <array>
#include <Tabla_nodo.h>
#include <Tabla_modelo.h>
#include <Tabla_piel.h>
#include <Id.h>
#include <Matematica.h>
#include <map>
#include <Tabla_texto.h>

// nodo original -> nodo copia (lo devuelve Escena::clonar)
using Mapa_nodos = std::map<std::uint32_t, std::uint32_t>;

class Escena
{
  public:

    // Lectura de las tablas de dibujo (solo const: no se pueden modificar desde fuera)
    const Tabla_modelo& obt_modelos() const     { return m_modelos; }       // shader principal
    const Tabla_texto& obt_textos() const     { return m_textos; }       // texto en el mundo (cámara)
    const Tabla_texto& obt_textos_hud() const { return m_textos_hud; }   // texto de pantalla (ortográfica)
    const Tabla_modelo& obt_formas_hud() const { return m_formas_hud; }   // formas de pantalla (ortográfica, shader principal)
    const Tabla_piel& obt_pieles() const { return m_pieles; }

    // Crea un nodo vacío (solo transformación). El padre debe existir ya.
    Nodo crear_nodo(Nodo padre = Nodo{});

    // Atajos: nodo + una entrada en la tabla correspondiente
    Modelo crear_modelo(Malla malla, Nodo padre = Nodo{}, Material material = Material{});
    Texto crear_texto(Malla malla, Material material, Nodo padre = Nodo{});
    Texto_hud crear_texto_hud(Malla malla, Material material, Nodo padre = Nodo{});
    Forma_hud crear_forma_hud(Malla malla, Material material, Nodo padre = Nodo{});

    // 'skin' = fila de la Tabla_skin (ver crear_skin), o ID_INVALIDO si la malla no tiene esqueleto
    Modelo agregar_malla(Nodo nodo, Malla malla, Material material, Piel piel = Piel{});

    // Registra una instancia con esqueleto y devuelve su fila en la Tabla_skin.
    Piel crear_piel(Esqueleto esqueleto, std::vector<Nodo> nodos);

    // Recalcula las paletas de todas las instancias con esqueleto.
    // Llamar DESPUÉS de actualizar_matrices().
    void actualizar_paletas(const Gestor& gestor);

    // Cambia el tinte de todas las entradas de dibujo del nodo (recorre las tablas: no usar cada frame)
    void tinturar(Modelo id, const Mate::Color& c);

    void tinturar(Texto id, const Mate::Color& c);

    void tinturar(Texto_hud id, const Mate::Color& c);

    void tinturar(Forma_hud id, const Mate::Color& c);

    // Copia el nodo, sus entradas y todo su subárbol
    Nodo clonar(Nodo origen, Nodo padre = Nodo{});

    // Igual que clonar, pero además devuelve en 'mapa' la correspondencia nodo original -> nodo copia
    // (se vacía al empezar). Cada fila de skin usada por las mallas copiadas se duplica:
    // la copia tiene su propia paleta y sus propios huesos.
    Nodo clonar(Nodo origen, Nodo padre, Mapa_nodos& mapa);

    // Pasada de matrices (delega en la tabla de nodos)
    void actualizar_matrices();

    void posicionar(Nodo id, const Mate::Trio& p);
    void posicionar(Modelo id, const Mate::Trio& t);
    void posicionar(Texto id, const Mate::Trio& t);
    void posicionar(Texto_hud id, const Mate::Trio& t);
    void posicionar(Forma_hud id, const Mate::Trio& t);
    void trasladar(Nodo id, const Mate::Trio& d);
    void escalar(Nodo id, const Mate::Trio& s);
    void escalar(Nodo id, float s);   // escala uniforme
    void escalar(Modelo id, float s);   // escala uniforme
    void orientar(Nodo id, const Mate::Cuate& q);
    void rotar(Nodo id, const std::array<float, 3>& eje, float angulo);
    void rotar(Modelo id, const std::array<float, 3>& eje, float angulo);
    void mostrar(Nodo id, bool valor);

    // Lectura (las usa el Renderizador)
    const std::array<std::array<float, 4>, 4>& obt_matriz(Nodo id) const;
    bool obt_visibilidad(Nodo id) const;

    Nodo obt_nodo(Modelo id) const;
    Nodo obt_nodo(Texto id) const; 
    Nodo obt_nodo(Texto_hud id) const; 
    Nodo obt_nodo(Forma_hud id) const;

    Texto crear_texto(Malla malla, Fuente fuente, Nodo padre = Nodo{});
    Texto_hud crear_texto_hud(Malla malla, Fuente fuente, Nodo padre = Nodo{});



  private:

    // Copia solo nodos y transformaciones (sin entradas de dibujo) y rellena 'mapa'.
    // 'cantidad_inicial' es el número de nodos antes de empezar a clonar.
    Nodo clonar_estructura(Nodo origen, Nodo padre, std::uint32_t cantidad_inicial, Mapa_nodos& mapa);

    Tabla_nodo m_nodos;
    Tabla_modelo m_modelos;
    Tabla_texto m_textos;
    Tabla_texto m_textos_hud;
    Tabla_modelo m_formas_hud;
    Tabla_piel m_pieles;
};