#include <Datos_fuente.h>

#include <Archivo.h>
#include <Formulario.h>
#include <Gestor.h>
#include <lib/json.hpp> 

#include <stdexcept>
#include <iostream>

using json = nlohmann::json;

namespace
{
  // Lee un código Unicode de un string UTF-8 y avanza el índice
  std::uint32_t siguiente_codigo(const std::string& s, std::size_t& i)
  {
    const unsigned char c = static_cast<unsigned char>(s[i]);
    int extra = 0;
    std::uint32_t codigo = c;

    if      (c < 0x80)           { extra = 0; }
    else if ((c & 0xE0) == 0xC0) { extra = 1; codigo = c & 0x1F; }
    else if ((c & 0xF0) == 0xE0) { extra = 2; codigo = c & 0x0F; }
    else if ((c & 0xF8) == 0xF0) { extra = 3; codigo = c & 0x07; }

    i++;
    for (int k = 0; k < extra && i < s.size(); k++, i++)
      codigo = (codigo << 6) | (static_cast<unsigned char>(s[i]) & 0x3F);

    return codigo;
  }
}

Datos_fuente::Datos_fuente(const std::string& ruta_json, Textura atlas)
  : m_atlas(atlas)
{
  float rango_px = 0.0f;

  try
  {
    const json j = json::parse(Archivo::leer_texto(ruta_json));

    const json& atlas = j.at("atlas");
    rango_px = atlas.at("distanceRange").get<float>();
    m_rango_px = rango_px;
    const float ancho = atlas.at("width").get<float>();
    const float alto  = atlas.at("height").get<float>();
    const bool origen_abajo = (atlas.value("yOrigin", "bottom") == "bottom");

    m_altura_linea = j.at("metrics").at("lineHeight").get<float>();

    // La imagen se sube sin voltear: v = 0 es la fila superior de la imagen.
    auto a_v = [&](float y) { return origen_abajo ? 1.0f - y / alto : y / alto; };

    for (const json& g : j.at("glyphs"))
    {
      Glifo glifo;
      glifo.avance = g.at("advance").get<float>();

      if (g.contains("planeBounds") && g.contains("atlasBounds"))
      {
        const json& p = g["planeBounds"];
        const json& a = g["atlasBounds"];

        glifo.dibujable = true;
        glifo.x0 = p.at("left").get<float>();
        glifo.y0 = p.at("bottom").get<float>();
        glifo.x1 = p.at("right").get<float>();
        glifo.y1 = p.at("top").get<float>();

        glifo.u0 = a.at("left").get<float>()  / ancho;
        glifo.u1 = a.at("right").get<float>() / ancho;
        glifo.v0 = a_v(a.at("bottom").get<float>());   // abajo del glifo
        glifo.v1 = a_v(a.at("top").get<float>());      // arriba del glifo
      }

      m_glifos[g.at("unicode").get<std::uint32_t>()] = glifo;
    }

    if (j.contains("kerning"))
    {
      for (const json& k : j["kerning"])
      {
        const std::uint64_t a = k.at("unicode1").get<std::uint32_t>();
        const std::uint64_t b = k.at("unicode2").get<std::uint32_t>();
        m_kerning[(a << 32) | b] = k.at("advance").get<float>();
      }
    }
  }
  catch (const json::exception& e)
  {
    throw std::runtime_error("Fuente '" + ruta_json + "': " + e.what());
  }
}

const Datos_fuente::Glifo* Datos_fuente::buscar(std::uint32_t codigo) const
{
  auto it = m_glifos.find(codigo);
  if (it != m_glifos.end()) return &it->second;

  it = m_glifos.find('?');   // plan B: el signo de interrogación
  return (it != m_glifos.end()) ? &it->second : nullptr;
}

float Datos_fuente::kerning(std::uint32_t a, std::uint32_t b) const
{
  auto it = m_kerning.find((static_cast<std::uint64_t>(a) << 32) | b);
  return (it != m_kerning.end()) ? it->second : 0.0f;
}

Malla Datos_fuente::crear_malla_texto(const std::string& texto, float tamano, Gestor& gestor) const
{
  std::vector<float> vertices;      // [px py pz  u v] por vértice
  std::vector<unsigned int> indices;
  generar_geometria(texto, tamano, vertices, indices);

  if (indices.empty())
    throw std::runtime_error("Fuente: el texto '" + texto + "' no tiene glifos dibujables");

  Formulario_malla formulario;
  formulario.atributos = { 3, 2 };
  return gestor.crear_malla(vertices, indices, formulario);
}

void Datos_fuente::generar_geometria(const std::string& texto, float tamano,
                       std::vector<float>& vertices, std::vector<unsigned int>& indices) const
{
  float cursor_x = 0.0f;
  float cursor_y = 0.0f;
  std::uint32_t anterior = 0;

  std::size_t i = 0;
  while (i < texto.size())
  {
    const std::uint32_t codigo = siguiente_codigo(texto, i);

    if (codigo == '\n')
    {
      cursor_x = 0.0f;
      cursor_y -= m_altura_linea * tamano;
      anterior = 0;
      continue;
    }

    const Glifo* g = buscar(codigo);
    if (!g) continue;

    if (anterior != 0) cursor_x += kerning(anterior, codigo) * tamano;

    if (g->dibujable)
    {
      const float x0 = cursor_x + g->x0 * tamano;
      const float x1 = cursor_x + g->x1 * tamano;
      const float y0 = cursor_y + g->y0 * tamano;
      const float y1 = cursor_y + g->y1 * tamano;

      const unsigned int base = static_cast<unsigned int>(vertices.size() / 5);

      const float quad[4][5] =
      {
        { x0, y0, 0.0f, g->u0, g->v0 },   // inferior-izquierda
        { x1, y0, 0.0f, g->u1, g->v0 },   // inferior-derecha
        { x1, y1, 0.0f, g->u1, g->v1 },   // superior-derecha
        { x0, y1, 0.0f, g->u0, g->v1 }    // superior-izquierda
      };
      for (const auto& v : quad) vertices.insert(vertices.end(), v, v + 5);

      indices.insert(indices.end(), { base, base + 1, base + 2, base, base + 2, base + 3 });
    }

    cursor_x += g->avance * tamano;
    anterior = codigo;
  }
}

Malla Datos_fuente::crear_malla_texto_dinamico(int max_caracteres, Gestor& gestor) const
{
  std::vector<float> v(max_caracteres * 4 * 5, 0.0f);          // 4 vértices x 5 floats por letra
  std::vector<unsigned int> i(max_caracteres * 6, 0u);         // 6 índices por letra

  Formulario_malla f;
  f.atributos = { 3, 2 };
  f.uso = Formulario_malla::Modo::DINAMICO;
  Malla malla = gestor.crear_malla(v, i, f);
  gestor.actualizar_malla(malla, {}, {});                      // empieza vacía: no dibuja nada
  return malla;
}

void Datos_fuente::actualizar_malla_texto(Malla malla, const std::string& texto, float tamano, Gestor& gestor) const
{
  std::vector<float> v;
  std::vector<unsigned int> i;
  generar_geometria(texto, tamano, v, i);
  gestor.actualizar_malla(malla, v, i);
}

// version que limita el texto, para que no crezca el buffer
/*
void Datos_fuente::actualizar_malla_texto(Malla malla, const std::string& texto, float tamano, Gestor& gestor) const
{
  std::vector<float> v;
  std::vector<unsigned int> i;
  generar_geometria(texto, tamano, v, i);

  // Cada letra = 4 vértices (4*5 floats) y 6 índices. Se dibujan solo las letras que caben.
  const std::size_t max_letras = gestor.obt_malla(malla).obt_capacidad_indices() / 6;
  const std::size_t letras     = i.size() / 6;

  if (letras > max_letras)
  {
    static bool avisado = false;
    if (!avisado)
    {
      std::cerr << "AVISO::TEXTO: texto recortado a " << max_letras << " letras (tenia " << letras << ")\n";
      avisado = true;
    }
    i.resize(max_letras * 6);
    v.resize(max_letras * 4 * 5);
  }

  gestor.actualizar_malla(malla, v, i);
}
  */