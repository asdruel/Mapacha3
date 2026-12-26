#pragma once
#include <cstddef>
#include <vector>
#include <Gestor.h>
#include <Matematica.h>

enum class Boceto_figura { LINEA, RECTANGULO  };

struct Linea
{
  Mate::Trio p1, p2;
};

class Boceto
{
  public:
    std::size_t agregar(const Linea& linea);   // devuelve su índice
    Geometria generar() const;

  private:
    std::vector<Linea> m_lineas;
};