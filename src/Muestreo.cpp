#include <Muestreo.h>

#include <cmath>

namespace
{
  // Devuelve el valor del keyframe 'k' (el valor, no las tangentes) con 'n' componentes.
  // En SPLINE_CUBICA cada keyframe ocupa 3*n floats: [tan_entrada, valor, tan_salida].
  const float* valor_del_keyframe(const Canal_animacion& c, std::size_t k, std::size_t n)
  {
    if (c.modo == Interpolacion::SPLINE_CUBICA)
      return &c.valores[(k * 3 + 1) * n];
    return &c.valores[k * n];
  }

  Mate::Trio a_trio(const float* v)   { return { v[0], v[1], v[2] }; }
  Mate::Cuate a_cuate(const float* v) { return { v[0], v[1], v[2], v[3] }; }
}

namespace Muestreo
{
  std::size_t buscar_intervalo(const std::vector<float>& tiempos, float t)
  {
    const std::size_t n = tiempos.size();
    if (n < 2 || t <= tiempos.front()) return 0;
    if (t >= tiempos.back()) return n - 2;

    // Búsqueda binaria: último k con tiempos[k] <= t
    std::size_t bajo = 0;
    std::size_t alto = n - 1;
    while (alto - bajo > 1)
    {
      const std::size_t medio = (bajo + alto) / 2;
      if (tiempos[medio] <= t) bajo = medio;
      else                     alto = medio;
    }
    return bajo;
  }

  Mate::Trio muestrear_trio(const Canal_animacion& canal, float t)
  {
    const std::size_t n = canal.tiempos.size();
    if (n == 0) return Mate::Trio{};

    // Un solo keyframe, o tiempo fuera de rango: se satura, no se extrapola
    if (n == 1 || t <= canal.tiempos.front()) return a_trio(valor_del_keyframe(canal, 0, 3));
    if (t >= canal.tiempos.back())            return a_trio(valor_del_keyframe(canal, n - 1, 3));

    const std::size_t k = buscar_intervalo(canal.tiempos, t);
    const Mate::Trio a = a_trio(valor_del_keyframe(canal, k, 3));
    const Mate::Trio b = a_trio(valor_del_keyframe(canal, k + 1, 3));

    if (canal.modo == Interpolacion::ESCALON) return a;

    // LINEAL. SPLINE_CUBICA usa por ahora el valor central con interpolación lineal.
    const float dt = canal.tiempos[k + 1] - canal.tiempos[k];
    const float f  = (dt > 0.0f) ? (t - canal.tiempos[k]) / dt : 0.0f;

    return { a.x + (b.x - a.x) * f,
             a.y + (b.y - a.y) * f,
             a.z + (b.z - a.z) * f };
  }

  Mate::Cuate muestrear_cuate(const Canal_animacion& canal, float t)
  {
    const std::size_t n = canal.tiempos.size();
    if (n == 0) return Mate::Cuate{};

    if (n == 1 || t <= canal.tiempos.front()) return a_cuate(valor_del_keyframe(canal, 0, 4));
    if (t >= canal.tiempos.back())            return a_cuate(valor_del_keyframe(canal, n - 1, 4));

    const std::size_t k = buscar_intervalo(canal.tiempos, t);
    const Mate::Cuate a = a_cuate(valor_del_keyframe(canal, k, 4));
    const Mate::Cuate b = a_cuate(valor_del_keyframe(canal, k + 1, 4));

    if (canal.modo == Interpolacion::ESCALON) return a;

    const float dt = canal.tiempos[k + 1] - canal.tiempos[k];
    const float f  = (dt > 0.0f) ? (t - canal.tiempos[k]) / dt : 0.0f;

    return Mate::slerp(a, b, f);
  }
}