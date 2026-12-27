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
};

class Tabla_contorno
{
  public:

    void agregar(Mate::Color c, float g)
    {
      color.push_back(c);
      grosor.push_back(g);
    }

    std::vector<Mate::Color> color;
    std::vector<float> grosor;
};

class Tabla_linea
{
  public: 

    void agregar(Mate::Trio p1C, Mate::Trio p2C)
    {
      p1.push_back(p1C);
      p2.push_back(p2C);
    }

    std::vector<Mate::Trio> p1;
    std::vector<Mate::Trio> p2;
};

class Boceto
{
  public:

    void agregar(Mate::Trio p1, Mate::Trio p2);

    Geometria generar() const;

    //Figura localizar(std::uint32_t triangulo) const;
    //bool desconectar(Figura figura);

  private:
    std::vector<Figura> m_orden;

    Tabla_contorno contornos;
    Tabla_linea lineas;
};