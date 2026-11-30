#include <Forma.h>
#include <cmath>

// Formato de cada vértice (8 floats): [px py pz  nx ny nz  u v]
// Es el mismo que usa Malla_openGL.

namespace Forma
{
  // SMOOTH: 8 vértices compartidos. La normal de cada esquina apunta en diagonal.
  void crear_cubo_smooth(float s, std::vector<float>& vertices, std::vector<unsigned int>& indices)
  {
    // Signos de cada esquina, en el mismo orden 0..7 de tu cubo original
    const float sg[8][3] =
    {
      {-1,-1,-1}, { 1,-1,-1}, { 1, 1,-1}, {-1, 1,-1},
      {-1,-1, 1}, { 1,-1, 1}, { 1, 1, 1}, {-1, 1, 1}
    };

    const float n = 0.57735027f;   // 1/raíz(3): normaliza (±1, ±1, ±1)

    std::vector<float> v;
    for (int i = 0; i < 8; i++)
    {
      v.push_back(sg[i][0] * s);            // posición
      v.push_back(sg[i][1] * s);
      v.push_back(sg[i][2] * s);

      v.push_back(sg[i][0] * n);            // normal
      v.push_back(sg[i][1] * n);
      v.push_back(sg[i][2] * n);

      v.push_back(sg[i][0] > 0 ? 1.0f : 0.0f);   // uv provisional
      v.push_back(sg[i][1] > 0 ? 1.0f : 0.0f);
    }

    std::vector<unsigned int> idx =
    {
      4, 5, 6,   4, 6, 7,   // Frontal (+Z)
      1, 0, 3,   1, 3, 2,   // Trasera (-Z)
      0, 1, 5,   0, 5, 4,   // Superior (-Y)
      7, 6, 2,   7, 2, 3,   // Inferior (+Y)
      5, 1, 2,   5, 2, 6,   // Derecha (+X)
      0, 4, 7,   0, 7, 3    // Izquierda (-X)
    };

    vertices = v;
    indices = idx;
  }

  // FLAT: 24 vértices (4 por cara). Cada cara tiene su propia normal y su UV completo.
  void crear_cubo_flat(float s, std::vector<float>& vertices, std::vector<unsigned int>& indices)
  {
    // Normal de cada cara: Frontal, Trasera, Superior, Inferior, Derecha, Izquierda
    const float normales[6][3] = {
      { 0, 0, 1}, { 0, 0,-1}, { 0,-1, 0}, { 0, 1, 0}, { 1, 0, 0}, {-1, 0, 0}
    };

    // 4 esquinas por cara (signos), en el orden que respeta tu sentido de giro
    const float esquinas[6][4][3] =
    {
      {{-1,-1, 1}, { 1,-1, 1}, { 1, 1, 1}, {-1, 1, 1}},   // Frontal
      {{ 1,-1,-1}, {-1,-1,-1}, {-1, 1,-1}, { 1, 1,-1}},   // Trasera
      {{-1,-1,-1}, { 1,-1,-1}, { 1,-1, 1}, {-1,-1, 1}},   // Superior
      {{-1, 1, 1}, { 1, 1, 1}, { 1, 1,-1}, {-1, 1,-1}},   // Inferior
      {{ 1,-1, 1}, { 1,-1,-1}, { 1, 1,-1}, { 1, 1, 1}},   // Derecha
      {{-1,-1,-1}, {-1,-1, 1}, {-1, 1, 1}, {-1, 1,-1}}    // Izquierda
    };

    // UV de las 4 esquinas de cada cara: la imagen completa en cada cara
    const float uvs[4][2] = { {0,0}, {1,0}, {1,1}, {0,1} };

    std::vector<float> v;
    std::vector<unsigned int> idx;

    for (int f = 0; f < 6; f++)
    {
      for (int k = 0; k < 4; k++)
      {
        // posición
        v.push_back(esquinas[f][k][0] * s);
        v.push_back(esquinas[f][k][1] * s);
        v.push_back(esquinas[f][k][2] * s);

        // normal
        v.push_back(normales[f][0]);
        v.push_back(normales[f][1]);
        v.push_back(normales[f][2]);

        // uv
        v.push_back(uvs[k][0]);
        v.push_back(uvs[k][1]);
      }

      unsigned int base = f * 4;
      idx.push_back(base);     idx.push_back(base + 1); idx.push_back(base + 2);
      idx.push_back(base);     idx.push_back(base + 2); idx.push_back(base + 3);
    }

    vertices = v;
    indices = idx;
  }

  // SMOOTH: vértices compartidos, normal suave en cada vértice.
  // Con rx = ry = rz queda una esfera.
  Malla crear_elipse_smooth(float rx, float ry, float rz, int sectores, int anillos, Gestor& gestor)
  {
    std::vector<float> vertices; 
    std::vector<unsigned int> indices;

    const float PI_F = 3.14159265f;

    for (int i = 0; i <= anillos; i++)
    {
      float phi = PI_F * i / anillos;                  // 0 = polo superior, PI = polo inferior

      for (int j = 0; j <= sectores; j++)
      {
        float theta = 2.0f * PI_F * j / sectores;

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
  Malla crear_elipse_flat(float rx, float ry, float rz, int sectores, int anillos, Gestor& gestor)
  {
    std::vector<float> vertices; 
    std::vector<unsigned int> indices;

    const float PI_F = 3.14159265f;

    // 1. La cuadrícula de puntos: posición y uv de cada uno
    std::vector<float> pos;   // x,y,z
    std::vector<float> tex;   // u,v

    for (int i = 0; i <= anillos; i++)
    {
      float phi = PI_F * i / anillos;

      for (int j = 0; j <= sectores; j++)
      {
        float theta = 2.0f * PI_F * j / sectores;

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
}