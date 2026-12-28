#pragma once
#include <cstddef>
#include <cstdint>
#include <vector>
#include <Gestor.h>
#include <Id.h>
#include <Matematica.h>

enum class Boceto_figura : std::uint8_t { VACIO, LINEA, RECTANGULO, CIRCULO };

struct Figura
{
  Boceto_figura forma;
  std::uint32_t indice;
  std::uint32_t fin = 0;   // NUEVO: donde terminan sus vértices en la malla
};

class Tabla_contorno
{
  public:
    void agregar(Mate::Color c, float g)
    {
      color.push_back(c);
      grosor.push_back(g);
      vivo.push_back(1);
    }

    std::vector<Mate::Color> color;
    std::vector<float> grosor;
    std::vector<std::uint8_t> vivo;
};

class Tabla_linea
{
  public:
    void agregar(Mate::Trio p1C, Mate::Trio p2C, std::uint32_t c)   // CAMBIO
    {
      p1.push_back(p1C);
      p2.push_back(p2C);
      contorno.push_back(c);                                        // CAMBIO
    }

    std::vector<std::uint32_t> contorno;
    std::vector<Mate::Trio> p1;
    std::vector<Mate::Trio> p2;
};

class Boceto
{
  public:
    Modelo numero;

    void agregar_linea(Mate::Trio p1, Mate::Trio p2);

    std::string obt_nombre(Figura e)
    {
      if (e.forma == Boceto_figura::LINEA) return "Linea";
      return "Vacio";
    }

    Geometria generar();                        // CAMBIO: sin const
    Figura localizar(std::uint32_t vertice) const;
    void desconectar(Figura figura);

  private:
    std::vector<Figura> orden;
    Tabla_contorno contornos;
    Tabla_linea lineas;
};