#include <Boceto.h>
#include <array>
#include <cmath>

void Boceto::agregar_linea(Mate::Trio p1, Mate::Trio p2)
{
  m_orden.push_back({ Boceto_figura::LINEA, static_cast<std::uint32_t>(lineas.p1.size()) });
  contornos.agregar({}, 0.1f);
  lineas.agregar(p1, p2);
}

Figura Boceto::localizar(std::uint32_t triangulo) const
{
  std::uint32_t acumulado = 0;

  for (size_t i=0; i < m_orden.size(); i++)
  {
    switch (m_orden[i].forma)
    {
      case Boceto_figura::LINEA: 
        if(contornos.vivo[lineas.contorno[i]] == 0) continue;
        acumulado += 2; break;

      default: break;   // aquí sumarás las otras figuras
    }

    if (triangulo < acumulado) return m_orden[i];
  }

  return { Boceto_figura::VACIO, 0 };
}

void Boceto::desconectar(Figura figura)
{
  if(figura.forma == Boceto_figura::LINEA)
  {
    contornos.vivo[figura.indice]=0;
  }
}

Geometria Boceto::generar() const
{
  Geometria g;
  g.formulario.atributos = { 3 };

  for (size_t i = 0; i < lineas.p1.size(); i++)
  {
    if(contornos.vivo[lineas.contorno[i]] == 0) continue;

    const auto& p1 = lineas.p1[i];
    const auto& p2 = lineas.p2[i];

    // 1. Vector dirección sin normalizar
    std::array<float, 3> delta = { p2.x - p1.x, p2.y - p1.y, p2.z - p1.z };

    // Evitar líneas de longitud cero (longitud^2 == 0)
    if (Mate::x_punto(delta, delta) == 0.0f) continue;

    std::array<float, 3> dir = Mate::normalizar(delta);

    // 2. Vector de referencia (cambia si la línea es vertical)
    std::array<float, 3> ref = (std::abs(dir[1]) > 0.999f)
      ? std::array<float, 3>{ 0.0f, 0.0f, 1.0f }
      : std::array<float, 3>{ 0.0f, 1.0f, 0.0f };

    // 3. Vector perpendicular normalizado y escalado al medio grosor
    std::array<float, 3> perp = Mate::normalizar(Mate::x_cruz(dir, ref));
    float medio = contornos.grosor[i] * 0.5f;

    float nx = perp[0] * medio;
    float ny = perp[1] * medio;
    float nz = perp[2] * medio;

    // 4. Índice base seguro
    std::uint32_t base = static_cast<std::uint32_t>(g.vertices.size() / 3);

    // Vértice 0: p1 - perp
    g.vertices.push_back(p1.x - nx);
    g.vertices.push_back(p1.y - ny);
    g.vertices.push_back(p1.z - nz);

    // Vértice 1: p2 - perp
    g.vertices.push_back(p2.x - nx);
    g.vertices.push_back(p2.y - ny);
    g.vertices.push_back(p2.z - nz);

    // Vértice 2: p1 + perp
    g.vertices.push_back(p1.x + nx);
    g.vertices.push_back(p1.y + ny);
    g.vertices.push_back(p1.z + nz);

    // Vértice 3: p2 + perp
    g.vertices.push_back(p2.x + nx);
    g.vertices.push_back(p2.y + ny);
    g.vertices.push_back(p2.z + nz);

    // Índices (2 triángulos)
    g.indices.push_back(base + 0);
    g.indices.push_back(base + 1);
    g.indices.push_back(base + 2);

    g.indices.push_back(base + 2);
    g.indices.push_back(base + 1);
    g.indices.push_back(base + 3);
  }

  return g;
}