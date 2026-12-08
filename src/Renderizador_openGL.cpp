#include <Renderizador_openGL.h>

#include <lib/glad/glad.h>
#include <Datos_material.h>
#include <Gestor.h>
#include <Matematica.h>
#include <Shader_openGL.h>
#include <algorithm>

Renderizador_openGL::Renderizador_openGL()
{
  glEnable(GL_DEPTH_TEST);
  glClearColor(0.08f, 0.09f, 0.12f, 1.0f);
}

void Renderizador_openGL::dibujar(const Escena& escena, const Gestor& gestor,
                           const Shader_openGL& shader, const Shader_openGL& shader_texto,
                           const std::array<std::array<float, 4>, 4>& vp,
                           float ancho, float alto)
{
  glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

  // 1. Opacos (los transparentes se apartan para después)
  shader.activar();
  m_transparentes.clear();

  const Tabla_dibujo& t = escena.mallas();
  for (std::uint32_t k = 0; k < t.cantidad(); k++)
  {
    if (!escena.visible(Modelo{t.nodo(k)})) continue;

    if (gestor.obtener_material(t.material(k)).es_transparente())
      m_transparentes.push_back(k);
    else
      dibujar_modelo(escena, gestor, shader, vp, t, k);
  }

  // 2. Transparentes: de lejos a cerca, con blending y sin escribir profundidad
  if (!m_transparentes.empty())
  {
    auto profundidad = [&](std::uint32_t k)
    {
      const auto& m = escena.matriz(Modelo{t.nodo(k)});
      return vp[3][0] * m[0][3] + vp[3][1] * m[1][3] + vp[3][2] * m[2][3] + vp[3][3];
    };

    std::sort(m_transparentes.begin(), m_transparentes.end(),
              [&](std::uint32_t a, std::uint32_t b) { return profundidad(a) > profundidad(b); });

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);

    for (std::uint32_t k : m_transparentes)
      dibujar_modelo(escena, gestor, shader, vp, t, k);

    glDepthMask(GL_TRUE);
  }

  // 3. Textos
  glEnable(GL_BLEND);
  glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

  shader_texto.activar();
  dibujar_textos(escena, gestor, shader_texto, escena.textos(), vp);

  glDisable(GL_DEPTH_TEST);
  const auto ortho = Mate::obtener_m_ortografica(0.0f, ancho, 0.0f, alto, -1.0f, 1.0f);

  // Formas del HUD (shader principal, sin depth). Van primero para que el texto quede encima.
  shader.activar();
  const Tabla_dibujo& formas = escena.formas_hud();
  for (std::uint32_t k = 0; k < formas.cantidad(); k++)
  {
    if (!escena.visible(Modelo{formas.nodo(k)})) continue;
    dibujar_modelo(escena, gestor, shader, ortho, formas, k);
  }

  // Textos del HUD
  shader_texto.activar();
  dibujar_textos(escena, gestor, shader_texto, escena.textos_hud(), ortho);
  glEnable(GL_DEPTH_TEST);

  glDisable(GL_BLEND);
}

void Renderizador_openGL::dibujar_modelo(const Escena& escena, const Gestor& gestor, const Shader_openGL& shader,
                                  const std::array<std::array<float, 4>, 4>& vp,
                                  const Tabla_dibujo& tabla, std::uint32_t k) const
{
  const std::uint32_t fila = tabla.skin(k);

  // Con skin solo si la entrada tiene fila y la paleta cabe en el shader
  const bool con_skin = (fila != ID_INVALIDO) &&
                        !escena.skins().paleta(fila).empty() &&
                        escena.skins().paleta(fila).size() <= MAX_HUESOS;

  if (con_skin)
  {
    // La paleta ya está en espacio mundo: no se multiplica por la matriz de la malla
    const auto& paleta = escena.skins().paleta(fila);

    shader.enviar_int("u_skinning", 1);
    shader.enviar_m4_arreglo("u_huesos", paleta.data(), paleta.size());
    shader.enviar_m4("u_mvp", vp);
  }
  else
  {
    const auto& mundo = escena.matriz(Modelo{tabla.nodo(k)});

    shader.enviar_int("u_skinning", 0);
    shader.enviar_m4("u_mvp", Mate::x_m_m(vp, mundo));
    shader.enviar_m3("u_normal", Mate::obtener_m_normal(mundo));
  }

  aplicar_material(gestor.obtener_material(tabla.material(k)), tabla.tinte(k), shader, gestor);
  gestor.obtener_malla(tabla.malla(k)).dibujar();
}

void Renderizador_openGL::dibujar_textos(const Escena& escena, const Gestor& gestor, const Shader_openGL& shader_texto,
                                  const Tabla_dibujo& tabla,
                                  const std::array<std::array<float, 4>, 4>& matriz) const
{
  for (std::uint32_t k = 0; k < tabla.cantidad(); k++)
  {
    const std::uint32_t nodo = tabla.nodo(k);
    if (!escena.visible(Modelo{nodo})) continue;

    const Datos_material& m = gestor.obtener_material(tabla.material(k));
    const auto& c = m.obtener_color();
    const auto& t = tabla.tinte(k);

    gestor.obtener_textura(m.obtener_textura_color()).activar(Datos_material::RANURA_COLOR);
    shader_texto.enviar_int("u_atlas", Datos_material::RANURA_COLOR);
    shader_texto.enviar_v4("u_color", { c.r * t.r, c.g * t.g, c.b * t.b, c.a * t.a });
    shader_texto.enviar_float("u_rango_px", m.obtener_rango_msdf());
    shader_texto.enviar_m4("u_mvp", Mate::x_m_m(matriz, escena.matriz(Modelo{nodo})));

    gestor.obtener_malla(tabla.malla(k)).dibujar();
  }
}

void Renderizador_openGL::aplicar_material(const Datos_material& m, const Mate::Color& tinte,
                                    const Shader_openGL& shader, const Gestor& gestor) const
{
  const auto& c = m.obtener_color();

  // Textura de color
  gestor.obtener_textura(m.obtener_textura_color()).activar(Datos_material::RANURA_COLOR);
  shader.enviar_int("u_textura", Datos_material::RANURA_COLOR);
  shader.enviar_v4("u_color", { c.r * tinte.r, c.g * tinte.g, c.b * tinte.b, c.a * tinte.a });

  // Emisivo
  gestor.obtener_textura(m.obtener_textura_emisiva()).activar(Datos_material::RANURA_EMISIVO);
  shader.enviar_int("u_textura_emisiva", Datos_material::RANURA_EMISIVO);
  shader.enviar_v3("u_emisivo", m.obtener_emisivo());

  // La CPU traduce el modo: el shader solo recibe dos números y no conoce Modo_alfa
  const Modo_alfa modo = m.obtener_modo_alfa();
  shader.enviar_float("u_corte_alfa", modo == Modo_alfa::MASCARA ? m.obtener_corte_alfa() : 0.0f);
  shader.enviar_float("u_mezcla", modo == Modo_alfa::MEZCLA ? 1.0f : 0.0f);
  shader.enviar_int("u_sin_luz", m.es_sin_luz() ? 1 : 0);
}