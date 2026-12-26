#include <Selector_openGL.h>
#include <Animacion.h>
#include <Matematica.h>
#include <stdexcept>

Selector_openGL::Selector_openGL()
{
    glGenFramebuffers(1, &m_fbo);
    glGenRenderbuffers(1, &m_color);
    glGenRenderbuffers(1, &m_profundidad);
}

Selector_openGL::~Selector_openGL()
{
    glDeleteFramebuffers(1, &m_fbo);
    glDeleteRenderbuffers(1, &m_color);
    glDeleteRenderbuffers(1, &m_profundidad);
}

void Selector_openGL::redimensionar(int ancho, int alto)
{
    if (ancho == m_ancho && alto == m_alto)
        return;

    glBindFramebuffer(GL_FRAMEBUFFER, m_fbo);
    glBindRenderbuffer(GL_RENDERBUFFER, m_color);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_RG32UI, ancho, alto);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, m_color);
    glBindRenderbuffer(GL_RENDERBUFFER, m_profundidad);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, ancho, alto);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, m_profundidad);

    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
        throw std::runtime_error("Selector: framebuffer incompleto");

    m_ancho = ancho;
    m_alto = alto;
}

std::array<std::uint32_t, 4> Selector_openGL::seleccionar(const Escena &escena, const Gestor &gestor,
                                  const std::array<std::array<float, 4>, 4> &vp,
                                  int x, int y, int ancho, int alto, Nodo ignorar)
{
    // [0] = nodo, [1] = triángulo, [2] y [3] libres
    std::array<std::uint32_t, 4> resultado = {ID_INVALIDO, 0, 0, 0};

    if (x < 0 || y < 0 || x >= ancho || y >= alto)
        return resultado;

    redimensionar(ancho, alto);
    glBindFramebuffer(GL_FRAMEBUFFER, m_fbo);

    glEnable(GL_SCISSOR_TEST);          // solo se pinta el píxel del clic
    glScissor(x, alto - 1 - y, 1, 1);

    const GLuint nada[4] = {0, 0, 0, 0};
    glClearBufferuiv(GL_COLOR, 0, nada);
    glClear(GL_DEPTH_BUFFER_BIT);
    glDisable(GL_CULL_FACE);
    m_shader.activar();

    const Tabla_modelo &t = escena.obt_modelos();
    for (std::size_t k = 0; k < t.obt_cantidad(); k++)
    {
        const Nodo n = t.obt_nodo(k);
        if (!escena.es_visible(n) || n.valor == ignorar.valor)
            continue;

        const Piel piel = t.obt_piel(k);
        bool con_skin = false;
        if (piel.valido())
        {
            const auto &paleta = escena.obt_pieles().obt_paleta(piel);
            con_skin = !paleta.empty() && paleta.size() <= MAX_HUESOS;
            if (con_skin)
                m_shader.enviar_m4_arreglo("u_huesos", paleta.data(), paleta.size());
        }

        m_shader.enviar_int("u_skinning", con_skin ? 1 : 0);
        m_shader.enviar_m4("u_mvp", con_skin ? vp : Mate::x_m_m(vp, escena.obt_matriz(n)));
        m_shader.enviar_int("u_id", static_cast<int>(n.valor) + 1); // 0 = nada
        gestor.obt_malla(t.obt_malla(k)).dibujar();
    }

    const Tabla_texto &textos = escena.obt_textos();
    for (std::size_t k = 0; k < textos.obt_cantidad(); k++)
    {
        const Nodo n = textos.obt_nodo(k);
        if (!escena.es_visible(n) || n.valor == ignorar.valor)
            continue;

        m_shader.enviar_int("u_skinning", 0);
        m_shader.enviar_m4("u_mvp", Mate::x_m_m(vp, escena.obt_matriz(n)));
        m_shader.enviar_int("u_id", static_cast<int>(n.valor) + 1);
        gestor.obt_malla(textos.obt_malla(k)).dibujar();
    }

    //GLuint dato[4] = {0, 0, 0, 0};
    GLuint dato[4] = {0, 0};
    glReadPixels(x, alto - 1 - y, 1, 1, GL_RGBA_INTEGER, GL_UNSIGNED_INT, dato);

    glDisable(GL_SCISSOR_TEST);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    if (dato[0] != 0)
    {
        //resultado = {dato[0] - 1, dato[1], dato[2], dato[3]};
        resultado = {dato[0] - 1, dato[1], 0, 0};
    }

    return resultado;
}