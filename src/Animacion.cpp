#include <Animacion.h>
#include <cmath>
#include <utility>
#include <Escena.h>
#include <Gestor.h>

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

  // Tangente de entrada (a) o de salida (b) del keyframe k, con 'n' componentes.
  // Con SPLINE_CUBICA cada keyframe ocupa 3*n floats: [tan_entrada, valor, tan_salida].
  const float* tangente_entrada(const Canal_animacion& c, std::size_t k, std::size_t n)
  {
    return &c.valores[(k * 3 + 0) * n];
  }

  const float* tangente_salida(const Canal_animacion& c, std::size_t k, std::size_t n)
  {
    return &c.valores[(k * 3 + 2) * n];
  }

  // Spline cúbica de Hermite (spec glTF) para un componente.
  //   v0, v1: valores de los dos keyframes
  //   b0: tangente de salida del primero; a1: tangente de entrada del segundo
  //   dt: duración del intervalo; f: posición dentro del intervalo (0..1)
  // Las tangentes se multiplican por dt.
  float hermite(float v0, float b0, float v1, float a1, float dt, float f)
  {
    const float f2 = f * f;
    const float f3 = f2 * f;

    return (2.0f * f3 - 3.0f * f2 + 1.0f) * v0
         + dt * (f3 - 2.0f * f2 + f) * b0
         + (-2.0f * f3 + 3.0f * f2) * v1
         + dt * (f3 - f2) * a1;
  }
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

    const float dt = canal.tiempos[k + 1] - canal.tiempos[k];
    const float f  = (dt > 0.0f) ? (t - canal.tiempos[k]) / dt : 0.0f;

    if (canal.modo == Interpolacion::SPLINE_CUBICA)
    {
      const float* b0 = tangente_salida(canal, k, 3);
      const float* a1 = tangente_entrada(canal, k + 1, 3);

      return { hermite(a.x, b0[0], b.x, a1[0], dt, f),
               hermite(a.y, b0[1], b.y, a1[1], dt, f),
               hermite(a.z, b0[2], b.z, a1[2], dt, f) };
    }

    // LINEAL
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

    if (canal.modo == Interpolacion::SPLINE_CUBICA)
    {
      const float* b0 = tangente_salida(canal, k, 4);
      const float* a1 = tangente_entrada(canal, k + 1, 4);

      // Misma fórmula en los 4 componentes y se normaliza el resultado (no se usa slerp)
      return Mate::normalizar_q({ hermite(a.x, b0[0], b.x, a1[0], dt, f),
                                  hermite(a.y, b0[1], b.y, a1[1], dt, f),
                                  hermite(a.z, b0[2], b.z, a1[2], dt, f),
                                  hermite(a.w, b0[3], b.w, a1[3], dt, f) });
    }

    return Mate::slerp(a, b, f);
  }
}

Reproductor::Reproductor(Animacion c, std::vector<Nodo> n)
  : clip(c), nodos(std::move(n))
{
}

void Reproductor::reproducir() { activo = true; }

void Reproductor::pausar() { activo = false; }

void Reproductor::detener()
{
  activo = false;
  tiempo = 0.0f;
}

void Reproductor::actualizar(float dt, Escena& escena, const Gestor& gestor)
{
  if (!clip.valido()) return;

  const Clip_animacion& datos = gestor.obt_animacion(clip);

  if (activo)
  {
    tiempo += dt * velocidad;

    if (datos.duracion > 0.0f)
    {
      if (bucle)
      {
        tiempo = std::fmod(tiempo, datos.duracion);
        if (tiempo < 0.0f) tiempo += datos.duracion;   // velocidad negativa
      }
      else if (tiempo >= datos.duracion)
      {
        tiempo = datos.duracion;
        activo = false;                                // llegó al final: se detiene ahí
      }
      else if (tiempo < 0.0f)
      {
        tiempo = 0.0f;
        activo = false;
      }
    }
    else
    {
      tiempo = 0.0f;
    }
  }

  // Se escribe también en pausa: así definir_tiempo() se refleja en la escena
  for (const Canal_animacion& canal : datos.canales)
  {
    if (canal.nodo_local >= nodos.size()) continue;

    const Nodo nodo = nodos[canal.nodo_local];
    if (!nodo.valido()) continue;

    switch (canal.propiedad)
    {
      case Propiedad_canal::TRASLACION:
        escena.posicionar(nodo, Muestreo::muestrear_trio(canal, tiempo));
        break;
      case Propiedad_canal::ESCALA:
        escena.escalar(nodo, Muestreo::muestrear_trio(canal, tiempo));
        break;
      case Propiedad_canal::ROTACION:
        escena.orientar(nodo, Muestreo::muestrear_cuate(canal, tiempo));
        break;
    }
  }
}

/*
void calcular_paleta(const Escena& escena, const Datos_esqueleto& esqueleto,
                     const std::vector<Nodo>& nodos_instancia,
                     std::vector<std::array<std::array<float, 4>, 4>>& paleta)
{
  const std::size_t cantidad = esqueleto.huesos.size();
  paleta.resize(cantidad);

  for (std::size_t k = 0; k < cantidad; k++)
  {
    const std::uint32_t nodo_gltf = esqueleto.huesos[k];

    if (nodo_gltf >= nodos_instancia.size() || !nodos_instancia[nodo_gltf].valido())
    {
      paleta[k] = Mate::matriz_identidad;
      continue;
    }

    paleta[k] = Mate::x_m_m(escena.obt_matriz(nodos_instancia[nodo_gltf]), esqueleto.ibm[k]);
  }
}

*/

void calcular_paleta(const Escena& escena, const Datos_esqueleto& esqueleto,
                     const std::vector<Nodo>& nodos_instancia,
                     std::vector<std::array<std::array<float, 4>, 4>>& paleta,
                     std::vector<std::array<std::array<float, 3>, 3>>& paleta_normal)
{
  const std::size_t cantidad = esqueleto.huesos.size();
  paleta.resize(cantidad);
  paleta_normal.resize(cantidad);

  for (std::size_t k = 0; k < cantidad; k++)
  {
    const std::uint32_t nodo_gltf = esqueleto.huesos[k];

    if (nodo_gltf >= nodos_instancia.size() || !nodos_instancia[nodo_gltf].valido())
    {
      paleta[k] = Mate::matriz_identidad;
      paleta_normal[k] = {{ {1, 0, 0}, {0, 1, 0}, {0, 0, 1} }};
      continue;
    }

    paleta[k] = Mate::x_m_m(escena.obt_matriz(nodos_instancia[nodo_gltf]), esqueleto.ibm[k]);
    paleta_normal[k] = Mate::obt_m_normal(paleta[k]);
  }
}
