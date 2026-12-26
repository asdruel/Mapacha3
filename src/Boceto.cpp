#include <Boceto.h>
#include <array>
#include <cmath>

Geometria Boceto::generar() const
{
  Geometria g;
  g.formulario.atributos = { 3 };   // la topología por defecto ya es TRIANGULOS

  const float medio = 0.03f;   // mitad del grosor

  for (const Linea& l : m_lineas)
  {
    const std::array<float, 3> dir = { l.p2.x - l.p1.x, l.p2.y - l.p1.y, l.p2.z - l.p1.z };
    if (Mate::x_punto(dir, dir) < 1e-10f) continue;   // línea sin largo

    // hacia dónde engordar la línea: perpendicular a su dirección
    std::array<float, 3> lado = Mate::x_cruz(dir, {0.0f, 1.0f, 0.0f});
    if (Mate::x_punto(lado, lado) < 1e-10f)             // era vertical
      lado = Mate::x_cruz(dir, {0.0f, 0.0f, 1.0f});
    lado = Mate::normalizar(lado);

    const float x = lado[0] * medio, y = lado[1] * medio, z = lado[2] * medio;
    const unsigned int base = static_cast<unsigned int>(g.vertices.size() / 3);

    g.vertices.insert(g.vertices.end(), {
      l.p1.x + x, l.p1.y + y, l.p1.z + z,
      l.p1.x - x, l.p1.y - y, l.p1.z - z,
      l.p2.x - x, l.p2.y - y, l.p2.z - z,
      l.p2.x + x, l.p2.y + y, l.p2.z + z });

    g.indices.insert(g.indices.end(), { base, base + 1, base + 2,
                                        base, base + 2, base + 3 });
  }
  return g;
}

std::size_t Boceto::agregar(const Linea& linea)
{
  m_lineas.push_back(linea);
  return m_lineas.size() - 1;
}