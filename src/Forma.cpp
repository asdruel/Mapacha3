#include <Forma.h>
#include <cmath>
#include <stdexcept>

// Formato de cada vértice (8 floats): [px py pz  nx ny nz  u v]
// Es el mismo que usa Malla_openGL.
// Convención de UV: v = 0 es la fila de ARRIBA de la imagen (igual que glTF y la carga de texturas del motor).

namespace Forma
{
  Malla crear_rectangulo(float ancho, float alto, Gestor& gestor)
  {
    const float x = ancho * 0.5f;
    const float y = alto * 0.5f;

    const std::vector<float> vertices =
    {
      -x, -y, 0.0f,   0.0f, 0.0f, 1.0f,   0.0f, 1.0f,
       x, -y, 0.0f,   0.0f, 0.0f, 1.0f,   1.0f, 1.0f,
       x,  y, 0.0f,   0.0f, 0.0f, 1.0f,   1.0f, 0.0f,
      -x,  y, 0.0f,   0.0f, 0.0f, 1.0f,   0.0f, 0.0f
    };

    const std::vector<unsigned int> indices = { 0, 1, 2,   0, 2, 3 };

    return gestor.crear_malla(vertices, indices);
  }

  // Abanico de triángulos: un vértice en el centro y 'sectores' vértices en el borde.
  Malla crear_elipse(float rx, float ry, int sectores, Gestor& gestor)
  {
    if (sectores < 3)
      throw std::runtime_error("Forma::crear_elipse: 'sectores' debe ser al menos 3");

    std::vector<float> vertices;
    std::vector<unsigned int> indices;

    // Centro (índice 0)
    vertices.insert(vertices.end(), { 0.0f, 0.0f, 0.0f,   0.0f, 0.0f, 1.0f,   0.5f, 0.5f });

    // Borde (índices 1..sectores)
    for (int i = 0; i < sectores; i++)
    {
      const float theta = 2.0f * Mate::PI * i / sectores;
      const float c = std::cos(theta);
      const float s = std::sin(theta);

      vertices.insert(vertices.end(), { rx * c, ry * s, 0.0f,   0.0f, 0.0f, 1.0f,   0.5f + 0.5f * c, 0.5f - 0.5f * s });
    }

    for (int i = 0; i < sectores; i++)
    {
      const unsigned int actual    = 1 + i;
      const unsigned int siguiente = 1 + (i + 1) % sectores;
      indices.insert(indices.end(), { 0u, actual, siguiente });
    }

    return gestor.crear_malla(vertices, indices);
  }

  // FLAT: 24 vértices (4 por cara). Cada cara tiene su propia normal y su UV completo.
  Malla crear_ortoedro(float ancho, float alto, float profundidad, Gestor& gestor)
  {
    const float hx = ancho * 0.5f;
    const float hy = alto * 0.5f;
    const float hz = profundidad * 0.5f;

    // Normal de cada cara: +Z, -Z, -Y, +Y, +X, -X
    const float normales[6][3] =
    {
      { 0, 0, 1}, { 0, 0,-1}, { 0,-1, 0}, { 0, 1, 0}, { 1, 0, 0}, {-1, 0, 0}
    };

    // 4 esquinas por cara (signos), en el orden que respeta el sentido de giro
    const float esquinas[6][4][3] =
    {
      {{-1,-1, 1}, { 1,-1, 1}, { 1, 1, 1}, {-1, 1, 1}},   // +Z (frontal)
      {{ 1,-1,-1}, {-1,-1,-1}, {-1, 1,-1}, { 1, 1,-1}},   // -Z (trasera)
      {{-1,-1,-1}, { 1,-1,-1}, { 1,-1, 1}, {-1,-1, 1}},   // -Y (abajo)
      {{-1, 1, 1}, { 1, 1, 1}, { 1, 1,-1}, {-1, 1,-1}},   // +Y (arriba)
      {{ 1,-1, 1}, { 1,-1,-1}, { 1, 1,-1}, { 1, 1, 1}},   // +X (derecha)
      {{-1,-1,-1}, {-1,-1, 1}, {-1, 1, 1}, {-1, 1,-1}}    // -X (izquierda)
    };

    // UV de las 4 esquinas de cada cara: la imagen completa en cada cara (v = 0 arriba)
    const float uvs[4][2] = { {0,1}, {1,1}, {1,0}, {0,0} };

    std::vector<float> vertices;
    std::vector<unsigned int> indices;

    for (int f = 0; f < 6; f++)
    {
      for (int k = 0; k < 4; k++)
      {
        // posición
        vertices.push_back(esquinas[f][k][0] * hx);
        vertices.push_back(esquinas[f][k][1] * hy);
        vertices.push_back(esquinas[f][k][2] * hz);

        // normal
        vertices.push_back(normales[f][0]);
        vertices.push_back(normales[f][1]);
        vertices.push_back(normales[f][2]);

        // uv
        vertices.push_back(uvs[k][0]);
        vertices.push_back(uvs[k][1]);
      }

      const unsigned int base = f * 4;
      indices.insert(indices.end(), { base, base + 1, base + 2,   base, base + 2, base + 3 });
    }

    return gestor.crear_malla(vertices, indices);
  }

  // SMOOTH: vértices compartidos, normal suave en cada vértice.
  // Con rx = ry = rz queda una esfera.
  Malla crear_elipsoide_smooth(float rx, float ry, float rz, int sectores, int anillos, Gestor& gestor)
  {
    std::vector<float> vertices;
    std::vector<unsigned int> indices;

    for (int i = 0; i <= anillos; i++)
    {
      float phi = Mate::PI * i / anillos;                  // 0 = polo superior, PI = polo inferior

      for (int j = 0; j <= sectores; j++)
      {
        float theta = 2.0f * Mate::PI * j / sectores;

        float x = rx * std::sin(phi) * std::cos(theta);
        float y = ry * std::cos(phi);
        float z = rz * std::sin(phi) * std::sin(theta);

        // normal suave: gradiente de la superficie, normalizado
        float nx = x / (rx * rx);
        float ny = y / (ry * ry);
        float nz = z / (rz * rz);
        float len = std::sqrt(nx*nx + ny*ny + nz*nz);

        // posición
        vertices.push_back(x);
        vertices.push_back(y);
        vertices.push_back(z);

        // normal
        vertices.push_back(nx / len);
        vertices.push_back(ny / len);
        vertices.push_back(nz / len);

        // uv: j recorre la vuelta (horizontal), i va de polo a polo (vertical)
        vertices.push_back((float)j / sectores);
        vertices.push_back((float)i / anillos);
      }
    }

    for (int i = 0; i < anillos; i++)
    {
      for (int j = 0; j < sectores; j++)
      {
        unsigned int actual    = i * (sectores + 1) + j;
        unsigned int siguiente = actual + sectores + 1;

        indices.push_back(actual + 1);
        indices.push_back(siguiente);
        indices.push_back(actual);

        indices.push_back(actual + 1);
        indices.push_back(siguiente + 1);
        indices.push_back(siguiente);
      }
    }
    return gestor.crear_malla(vertices, indices);
  }

  // FLAT: cada triángulo tiene sus 3 vértices propios y la normal de su cara.
  Malla crear_elipsoide_flat(float rx, float ry, float rz, int sectores, int anillos, Gestor& gestor)
  {
    std::vector<float> vertices;
    std::vector<unsigned int> indices;

    // 1. La cuadrícula de puntos: posición y uv de cada uno
    std::vector<float> pos;   // x,y,z
    std::vector<float> tex;   // u,v

    for (int i = 0; i <= anillos; i++)
    {
      float phi = Mate::PI * i / anillos;

      for (int j = 0; j <= sectores; j++)
      {
        float theta = 2.0f * Mate::PI * j / sectores;

        pos.push_back(rx * std::sin(phi) * std::cos(theta));
        pos.push_back(ry * std::cos(phi));
        pos.push_back(rz * std::sin(phi) * std::sin(theta));

        tex.push_back((float)j / sectores);
        tex.push_back((float)i / anillos);
      }
    }

    // 2. Emite un triángulo con vértices propios y normal de cara
    auto agregar_triangulo = [&](unsigned int a, unsigned int b, unsigned int c)
    {
      float e1x = pos[b*3]   - pos[a*3];
      float e1y = pos[b*3+1] - pos[a*3+1];
      float e1z = pos[b*3+2] - pos[a*3+2];

      float e2x = pos[c*3]   - pos[a*3];
      float e2y = pos[c*3+1] - pos[a*3+1];
      float e2z = pos[c*3+2] - pos[a*3+2];

      // normal = e1 × e2 (apunta hacia afuera con este orden de vértices)
      float nx = e1y*e2z - e1z*e2y;
      float ny = e1z*e2x - e1x*e2z;
      float nz = e1x*e2y - e1y*e2x;

      float len = std::sqrt(nx*nx + ny*ny + nz*nz);
      if (len < 1e-8f) return;          // triángulo degenerado (en los polos): se omite
      nx /= len; ny /= len; nz /= len;

      unsigned int base = vertices.size() / 8;
      unsigned int ids[3] = { a, b, c };

      for (int k = 0; k < 3; k++)
      {
        // posición
        vertices.push_back(pos[ids[k]*3]);
        vertices.push_back(pos[ids[k]*3+1]);
        vertices.push_back(pos[ids[k]*3+2]);

        // normal
        vertices.push_back(nx);
        vertices.push_back(ny);
        vertices.push_back(nz);

        // uv
        vertices.push_back(tex[ids[k]*2]);
        vertices.push_back(tex[ids[k]*2+1]);
      }

      indices.push_back(base);
      indices.push_back(base + 1);
      indices.push_back(base + 2);
    };

    // 3. Recorre la cuadrícula, dos triángulos por celda
    for (int i = 0; i < anillos; i++)
    {
      for (int j = 0; j < sectores; j++)
      {
        unsigned int actual    = i * (sectores + 1) + j;
        unsigned int siguiente = actual + sectores + 1;

        agregar_triangulo(actual + 1, siguiente,     actual);
        agregar_triangulo(actual + 1, siguiente + 1, siguiente);
      }
    }

    return gestor.crear_malla(vertices, indices);
  }

  Malla crear_cuadrado(float lado, Gestor& gestor)
  {
    return crear_rectangulo(lado, lado, gestor);
  }

  Malla crear_circulo(float radio, int sectores, Gestor& gestor)
  {
    return crear_elipse(radio, radio, sectores, gestor);
  }

  Malla crear_cubo(float lado, Gestor& gestor)
  {
    return crear_ortoedro(lado, lado, lado, gestor);
  }

  Malla crear_esfera_smooth(float radio, int sectores, int anillos, Gestor& gestor)
  {
    return crear_elipsoide_smooth(radio, radio, radio, sectores, anillos, gestor);
  }

  Malla crear_esfera_flat(float radio, int sectores, int anillos, Gestor& gestor)
  {
    return crear_elipsoide_flat(radio, radio, radio, sectores, anillos, gestor);
  }


}