#pragma once

#include <array>
#include <Tabla_nodo.h>
#include <Tabla_modelo.h>
#include <Tabla_animacion.h>
#include <id.h>
#include <Matematica.h>
#include <map>

// nodo original -> nodo copia (lo devuelve Escena::clonar)
using Mapa_nodos = std::map<std::uint32_t, std::uint32_t>;

class Escena
{
  public:

    // Lectura de las tablas de dibujo (solo const: no se pueden modificar desde fuera)
    const Tabla_modelo& mallas() const     { return m_mallas; }       // shader principal
    const Tabla_modelo& textos() const     { return m_textos; }       // texto en el mundo (cámara)
    const Tabla_modelo& textos_hud() const { return m_textos_hud; }   // texto de pantalla (ortográfica)
    const Tabla_modelo& formas_hud() const { return m_formas_hud; }   // formas de pantalla (ortográfica, shader principal)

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

    const Tabla_animacion& skins() const { return m_skins; }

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
    const std::array<std::array<float, 4>, 4>& matriz(Modelo id) const;
    bool visible(Modelo id) const;

  private:

    // Copia solo nodos y transformaciones (sin entradas de dibujo) y rellena 'mapa'.
    // 'cantidad_inicial' es el número de nodos antes de empezar a clonar.
    Modelo clonar_estructura(Modelo origen, Modelo padre, std::uint32_t cantidad_inicial, Mapa_nodos& mapa);

    Tabla_nodo nodos;

    Tabla_modelo m_mallas;
    Tabla_modelo m_textos;
    Tabla_modelo m_textos_hud;
    Tabla_modelo m_formas_hud;
    Tabla_animacion m_skins;
};