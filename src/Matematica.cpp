
#include <Matematica.h>
#include <cmath>

namespace Mate
{
  std::array<std::array<float, 4>, 4> obtener_m_escala(float s) 
  {
    return obtener_m_escala(s,s,s);
  }

    std::array<std::array<float, 4>, 4> obtener_m_escala(float sx, float sy, float sz) 
  {
    return {{
      { sx, 0, 0, 0 },
      { 0, sy, 0, 0 },
      { 0, 0, sz, 0 },
      { 0, 0, 0, 1 }
    }};
  }
  
  std::array<std::array<float, 4>, 4> obtener_m_rotacionZ(float angulo) 
  {
    return {{
      { std::cos(angulo), -std::sin(angulo), 0, 0 },
      { std::sin(angulo),  std::cos(angulo), 0, 0 },
      { 0,                 0,                1, 0 },
      { 0,                 0,                0, 1 }
    }};
  }
  
  std::array<std::array<float, 4>, 4> obtener_m_rotacionX(float angulo) 
  {
    return {{
      { 1, 0,                 0,                0 },
      { 0, std::cos(angulo), -std::sin(angulo), 0 },
      { 0, std::sin(angulo),  std::cos(angulo), 0 },
      { 0, 0,                 0,                1 }
    }};
  }
  
  std::array<std::array<float, 4>, 4> obtener_m_rotacionY(float angulo) 
  {
    return {{
      {  std::cos(angulo), 0, std::sin(angulo), 0 },
      {  0,                1, 0,                0 },
      { -std::sin(angulo), 0, std::cos(angulo), 0 },
      {  0,                0, 0,                1 }
    }};
  }
  
  std::array<std::array<float, 4>, 4> obtener_m_traslacion(float tx, float ty, float tz) 
  {
    return {{
      { 1, 0, 0, tx },
      { 0, 1, 0, ty },
      { 0, 0, 1, tz },
      { 0, 0, 0, 1  }
    }};
  }
  
  std::array<std::array<float, 4>, 4> obtener_m_proyeccion(float fov, float aspecto, float cerca, float lejos) 
  {
    float f = 1.0f / std::tan(fov / 2.0f);   // fov en radianes
    float A = -(lejos + cerca) / (lejos - cerca);
    float B = -2.0f * lejos * cerca / (lejos - cerca);

    return {{
      { f / aspecto, 0, 0,  0 },
      { 0,           f, 0,  0 },
      { 0,           0, A,  B },
      { 0,           0, -1, 0 }   // w_clip = -z
    }};
  }

  std::array<std::array<float, 4>, 4> obtener_m_ortografica(float izq, float der, float abajo, float arriba,
                                                            float cerca, float lejos)
  {
    return {{
      { 2.0f / (der - izq), 0, 0, -(der + izq) / (der - izq) },
      { 0, 2.0f / (arriba - abajo), 0, -(arriba + abajo) / (arriba - abajo) },
      { 0, 0, -2.0f / (lejos - cerca), -(lejos + cerca) / (lejos - cerca) },
      { 0, 0, 0, 1 }
    }};
  }
  
  std::array<float, 4> x_m_v(const std::array<std::array<float, 4>, 4>& matriz, const std::array<float, 4>& punto) 
  {
    std::array<float, 4> resultado = {0.0f, 0.0f, 0.0f, 0.0f}; 
    for (int i = 0; i < 4; i++) {
      resultado[i] = matriz[i][0] * punto[0] + 
                     matriz[i][1] * punto[1] + 
                     matriz[i][2] * punto[2] + 
                     matriz[i][3] * punto[3];
    }
    return resultado;
  }
  
  std::array<std::array<float, 4>, 4> x_m_m( const std::array<std::array<float, 4>, 4>& A, const std::array<std::array<float, 4>, 4>& B) 
  {
    std::array<std::array<float, 4>, 4> R = {};
    for (int i = 0; i < 4; i++)
      for (int j = 0; j < 4; j++)
        for (int k = 0; k < 4; k++)
          R[i][j] += A[i][k] * B[k][j];
    return R;
  }
  
  float x_punto(const std::array<float, 3>& a, const std::array<float, 3>& b) 
  {
    return a[0]*b[0] + a[1]*b[1] + a[2]*b[2];
  }
  
  std::array<float, 3> x_cruz(const std::array<float, 3>& a, const std::array<float, 3>& b) 
  {
    return {
      a[1]*b[2] - a[2]*b[1],
      a[2]*b[0] - a[0]*b[2],
      a[0]*b[1] - a[1]*b[0]
    };
  }
  
  std::array<float, 3> normalizar(const std::array<float, 3>& v) 
  {
    float longitud = std::sqrt(x_punto(v, v));   // |v| = raíz de (v · v)
    return { v[0]/longitud, v[1]/longitud, v[2]/longitud };
  }

  // Un giro de 'angulo' radianes alrededor de 'eje'
  Cuate q_desde_eje(const std::array<float, 3>& eje, float angulo)
  {
    const std::array<float, 3> e = normalizar(eje);
    const float s = std::sin(angulo / 2.0f);
    return { e[0] * s, e[1] * s, e[2] * s, std::cos(angulo / 2.0f) };
  }

  // Combina dos giros: primero b, luego a (igual que x_m_m(A, B))
  Cuate x_q_q(const Cuate& a, const Cuate& b)
  {
    return {
      a.w*b.x + b.w*a.x + (a.y*b.z - a.z*b.y),
      a.w*b.y + b.w*a.y + (a.z*b.x - a.x*b.z),
      a.w*b.z + b.w*a.z + (a.x*b.y - a.y*b.x),
      a.w*b.w - (a.x*b.x + a.y*b.y + a.z*b.z)
    };
  }

  // Devuelve el cuaternión con longitud 1
  Cuate normalizar_q(const Cuate& q)
  {
    const float len = std::sqrt(q.x*q.x + q.y*q.y + q.z*q.z + q.w*q.w);
    return { q.x / len, q.y / len, q.z / len, q.w / len };
  }

  std::array<std::array<float, 4>, 4> obtener_m_rotacion(const Cuate& q)
  {
    const float x = q.x, y = q.y, z = q.z, w = q.w;
    return {{
      { 1 - 2*(y*y + z*z),  2*(x*y - z*w),      2*(x*z + y*w),      0 },
      { 2*(x*y + z*w),      1 - 2*(x*x + z*z),  2*(y*z - x*w),      0 },
      { 2*(x*z - y*w),      2*(y*z + x*w),      1 - 2*(x*x + y*y),  0 },
      { 0,                  0,                  0,                  1 }
    }};
  }

  std::array<std::array<float, 3>, 3> obtener_m_normal(const std::array<std::array<float, 4>, 4>& m)
  {
    // Cofactores de la parte 3x3. La inversa traspuesta es: cofactores / determinante
    const float c00 = m[1][1]*m[2][2] - m[1][2]*m[2][1];
    const float c01 = m[1][2]*m[2][0] - m[1][0]*m[2][2];
    const float c02 = m[1][0]*m[2][1] - m[1][1]*m[2][0];

    const float c10 = m[0][2]*m[2][1] - m[0][1]*m[2][2];
    const float c11 = m[0][0]*m[2][2] - m[0][2]*m[2][0];
    const float c12 = m[0][1]*m[2][0] - m[0][0]*m[2][1];

    const float c20 = m[0][1]*m[1][2] - m[0][2]*m[1][1];
    const float c21 = m[0][2]*m[1][0] - m[0][0]*m[1][2];
    const float c22 = m[0][0]*m[1][1] - m[0][1]*m[1][0];

    const float det = m[0][0]*c00 + m[0][1]*c01 + m[0][2]*c02;

    // Escala 0 en algún eje: no hay inversa, se devuelve la identidad
    if (std::fabs(det) < 1e-12f)
      return {{ {1, 0, 0}, {0, 1, 0}, {0, 0, 1} }};

    const float inv = 1.0f / det;
    return {{
      { c00 * inv, c01 * inv, c02 * inv },
      { c10 * inv, c11 * inv, c12 * inv },
      { c20 * inv, c21 * inv, c22 * inv }
    }};
  }

    Cuate slerp(const Cuate& a, const Cuate& b, float t)
  {
    float coseno = a.x*b.x + a.y*b.y + a.z*b.z + a.w*b.w;

    // q y -q son el mismo giro. Si el producto punto es negativo, se invierte 'b'
    // para recorrer el camino corto y no dar la vuelta larga.
    Cuate destino = b;
    if (coseno < 0.0f)
    {
      destino = { -b.x, -b.y, -b.z, -b.w };
      coseno = -coseno;
    }

    float peso_a;
    float peso_b;

    if (coseno > 0.9995f)
    {
      // Casi iguales: sin(theta) tiende a 0 y la división sería inestable.
      // La interpolación lineal es prácticamente exacta en este caso.
      peso_a = 1.0f - t;
      peso_b = t;
    }
    else
    {
      const float theta_total = std::acos(coseno);
      const float seno_total  = std::sin(theta_total);

      peso_a = std::sin((1.0f - t) * theta_total) / seno_total;
      peso_b = std::sin(t * theta_total) / seno_total;
    }

    return normalizar_q({
      peso_a * a.x + peso_b * destino.x,
      peso_a * a.y + peso_b * destino.y,
      peso_a * a.z + peso_b * destino.z,
      peso_a * a.w + peso_b * destino.w
    });
  }








  
}