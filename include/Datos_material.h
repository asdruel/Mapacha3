#pragma once

#include <array>
#include "Id.h"
#include <Matematica.h>

class Gestor; 

enum class Modo_alfa
{
  OPACO,     // el alfa se ignora
  MASCARA,   // si alfa < corte, el pixel se descarta (hojas, rejas)
  MEZCLA     // se mezcla con el fondo (vidrio, humo)
};

class Datos_material
{
  public:
    // Ranuras fijas: cada textura con nombre tiene la suya
    static constexpr unsigned int RANURA_COLOR = 0;
    static constexpr unsigned int RANURA_EMISIVO = 1;

    // Las demás ranuras según las texturas. Por ejemplo: RANURA_ESPECULAR, RANURA_NORMAL_MAPS, ETC.

    Datos_material() = default;

    // Texturas (solo ids: el Gestor es el dueño)
    void agregar_textura_color(Textura textura);

    void colorear(const Mate::Color& c);

    void agregar_textura_emisiva(Textura textura);

    // Luz propia del material; (0,0,0) = no emite
    void emitir(float r, float g, float b);

    // 'corte' solo se usa en MASCARA (glTF: alphaCutoff, 0.5 por defecto)
    void def_alfa(Modo_alfa modo, float corte = 0.5f);

    // true = se dibujan las dos caras de cada triángulo
    void def_doble_cara(bool valor);

    // true = el color se dibuja tal cual, sin iluminación (HUD, efectos)
    void def_sin_luz(bool valor);

    Modo_alfa obt_modo_alfa() const;
    float     obt_corte_alfa() const;
    bool      es_doble_cara() const;
    bool      es_sin_luz() const;
    bool      es_transparente() const;   // true si el modo es MEZCLA

    const Mate::Color& obt_color() const { return color; }
    const std::array<float, 3>& obt_emisivo() const { return color_emisivo; }
    Textura obt_textura_color() const { return textura_color; }
    Textura obt_textura_emisiva() const { return textura_emisiva; }

    void def_orden(int valor) { orden = valor; }
    int  obt_orden() const    { return orden; }

  private:

    Mate::Color color;

    Textura textura_color;   // 0 = blanca por defecto

    std::array<float, 3> color_emisivo = {0.0f, 0.0f, 0.0f};
    Textura textura_emisiva;   // 0 = blanca por defecto
    Modo_alfa modo_alfa  = Modo_alfa::OPACO;
    float corte_alfa = 0.5f;
    bool doble_cara = true;
    bool sin_luz = false;

    int orden = 0;   // capa de dibujo entre transparentes: menor = antes

    // Todas las demás texturas. Por ejemplo: especular, matalica, normal maps, brillos, etc.
    
};