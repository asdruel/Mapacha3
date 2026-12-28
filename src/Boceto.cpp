#include <Boceto.h>
#include <array>
#include <cmath>

void Boceto::agregar_linea(Mate::Trio p1, Mate::Trio p2)
{
  const auto c = static_cast<std::uint32_t>(contornos.vivo.size());   // NUEVO
  orden.push_back({ Boceto_figura::LINEA, static_cast<std::uint32_t>(lineas.p1.size()) });
  contornos.agregar({}, 0.1f);
  lineas.agregar(p1, p2, c);                                          // CAMBIO
}

Figura Boceto::localizar(std::uint32_t vertice) const   // CAMBIO: toda la función
{
  for (const Figura& f : orden)
    if (vertice < f.fin) return f;

  return { Boceto_figura::VACIO, 0 };
}

void Boceto::desconectar(Figura figura)
{
  if (figura.forma == Boceto_figura::LINEA)
    contornos.vivo[lineas.contorno[figura.indice]] = 0;   // CAMBIO
}

static void crear_linea(Geometria& g, Mate::Trio p1, Mate::Trio p2, float grosor)
{
  const std::array<float, 3> delta = { p2.x - p1.x, p2.y - p1.y, p2.z - p1.z };
  if (Mate::x_punto(delta, delta) == 0.0f) return;

  const std::array<float, 3> dir = Mate::normalizar(delta);
  const std::array<float, 3> ref = (std::abs(dir[1]) > 0.999f)
    ? std::array<float, 3>{ 0.0f, 0.0f, 1.0f }
    : std::array<float, 3>{ 0.0f, 1.0f, 0.0f };

  const std::array<float, 3> perp = Mate::normalizar(Mate::x_cruz(dir, ref));
  const float medio = grosor * 0.5f;
  const float nx = perp[0] * medio, ny = perp[1] * medio, nz = perp[2] * medio;

  const auto base = static_cast<std::uint32_t>(g.vertices.size() / 3);

  g.vertices.insert(g.vertices.end(), {
    p1.x - nx, p1.y - ny, p1.z - nz,
    p2.x - nx, p2.y - ny, p2.z - nz,
    p1.x + nx, p1.y + ny, p1.z + nz,
    p2.x + nx, p2.y + ny, p2.z + nz });

  g.indices.insert(g.indices.end(), {
    base, base + 1, base + 2,
    base + 2, base + 1, base + 3 });
}

Geometria Boceto::generar()
{
  Geometria g;
  g.formulario.atributos = { 3 };

  for (Figura& f : orden)
  {
    const std::size_t i = f.indice;

    if (f.forma == Boceto_figura::LINEA)
    {
      const std::uint32_t c = lineas.contorno[i];
      if (contornos.vivo[c] != 0)
      {
        crear_linea(g, lineas.p1[i], lineas.p2[i], contornos.grosor[c]);
      }
    }
    else if (f.forma == Boceto_figura::RECTANGULO)
    {
    }

    f.fin = static_cast<std::uint32_t>(g.vertices.size() / 3);
  }

  return g;
}


/*
Geometria Boceto::generar()                               // CAMBIO: sin const
{
  Geometria g;
  g.formulario.atributos = { 3 };

  for (Figura& f : orden)                               // CAMBIO: recorre m_orden
  {
    if (f.forma == Boceto_figura::LINEA)
    {
      const std::size_t i = f.indice;
      const std::uint32_t c = lineas.contorno[i];
      const auto& p1 = lineas.p1[i];
      const auto& p2 = lineas.p2[i];

      const std::array<float, 3> delta = { p2.x - p1.x, p2.y - p1.y, p2.z - p1.z };

      // CAMBIO: antes eran dos "continue", ahora es un solo if
      if (contornos.vivo[c] != 0 && Mate::x_punto(delta, delta) != 0.0f)
      {
        const std::array<float, 3> dir = Mate::normalizar(delta);
        const std::array<float, 3> ref = (std::abs(dir[1]) > 0.999f)
          ? std::array<float, 3>{ 0.0f, 0.0f, 1.0f }
          : std::array<float, 3>{ 0.0f, 1.0f, 0.0f };

        const std::array<float, 3> perp = Mate::normalizar(Mate::x_cruz(dir, ref));
        const float medio = contornos.grosor[c] * 0.5f;
        const float nx = perp[0] * medio;
        const float ny = perp[1] * medio;
        const float nz = perp[2] * medio;

        const auto base = static_cast<std::uint32_t>(g.vertices.size() / 3);

        g.vertices.insert(g.vertices.end(), {
          p1.x - nx, p1.y - ny, p1.z - nz,
          p2.x - nx, p2.y - ny, p2.z - nz,
          p1.x + nx, p1.y + ny, p1.z + nz,
          p2.x + nx, p2.y + ny, p2.z + nz });

        g.indices.insert(g.indices.end(), {
          base, base + 1, base + 2,
          base + 2, base + 1, base + 3 });
      }
    }

    f.fin = static_cast<std::uint32_t>(g.vertices.size() / 3);   // NUEVO
  }

  return g;
}
  */