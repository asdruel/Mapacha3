#include <Datos_material.h>
#include <Gestor.h>

void Datos_material::agregar_textura_color(Textura textura)
{
  textura_color = textura;
}

void Datos_material::colorear(const Mate::Color& c)
{
  color = c;
}

void Datos_material::agregar_textura_emisiva(Textura textura) { textura_emisiva = textura; }

void Datos_material::emitir(float r, float g, float b) { color_emisivo = {r, g, b}; }

void Datos_material::definir_alfa(Modo_alfa modo, float corte)
{
  modo_alfa = modo;
  if (corte < 0.0f) corte = 0.0f;
  if (corte > 1.0f) corte = 1.0f;
  corte_alfa = corte;
}

void Datos_material::definir_doble_cara(bool valor) { doble_cara = valor; }

Modo_alfa Datos_material::obtener_modo_alfa() const { return modo_alfa; }
float     Datos_material::obtener_corte_alfa() const { return corte_alfa; }
bool      Datos_material::es_doble_cara() const { return doble_cara; }
bool      Datos_material::es_transparente() const { return modo_alfa == Modo_alfa::MEZCLA; }

void Datos_material::definir_sin_luz(bool valor) { sin_luz = valor; }
bool Datos_material::es_sin_luz() const { return sin_luz; }