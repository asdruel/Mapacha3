#include <Escena.h>
#include <cassert>

// ===============================================================
// Tabla_nodo
// ===============================================================
std::uint32_t Tabla_nodo::agregar(std::uint32_t p)
{
  assert(p == ID_INVALIDO || p < m_padre.size());   // garantiza padre < hijo

  m_padre.push_back(p);
  m_pos.push_back({0.0f, 0.0f, 0.0f});
  m_giro.push_back({0.0f, 0.0f, 0.0f, 1.0f});
  m_escala.push_back({1.0f, 1.0f, 1.0f});
  m_matriz.push_back(Mate::matriz_identidad);
  m_sucio.push_back(1);      // nace sucio: la primera vez hay que calcular
  m_visible.push_back(1);

  // Si añades una columna nueva y olvidas rellenarla aquí, esto avisa
  assert(m_pos.size() == m_padre.size() && m_giro.size() == m_padre.size() &&
         m_escala.size() == m_padre.size() && m_matriz.size() == m_padre.size() &&
         m_sucio.size() == m_padre.size() && m_visible.size() == m_padre.size());

  return static_cast<std::uint32_t>(m_padre.size() - 1);
}

std::uint32_t Tabla_nodo::padre(std::uint32_t id) const
{
  assert(id < m_padre.size());
  return m_padre[id];
}

const Matriz4& Tabla_nodo::matriz(std::uint32_t id) const
{
  assert(id < m_padre.size());
  return m_matriz[id];
}

bool Tabla_nodo::visible(std::uint32_t id) const
{
  assert(id < m_padre.size());
  return m_visible[id] != 0;
}

void Tabla_nodo::posicionar(std::uint32_t id, const Mate::Trio& p)
{
  assert(id < m_padre.size());
  m_pos[id] = p;
  m_sucio[id] = 1;
}

void Tabla_nodo::escalar(std::uint32_t id, const Mate::Trio& s)
{
  assert(id < m_padre.size());
  m_escala[id] = s;
  m_sucio[id] = 1;
}

void Tabla_nodo::orientar(std::uint32_t id, const Mate::Cuate& q)
{
  assert(id < m_padre.size());
  m_giro[id] = Mate::normalizar_q(q);
  m_sucio[id] = 1;
}

void Tabla_nodo::rotar(std::uint32_t id, const std::array<float, 3>& eje, float angulo)
{
  assert(id < m_padre.size());
  const Mate::Cuate q_nuevo = Mate::q_desde_eje(eje, angulo);
  m_giro[id] = Mate::normalizar_q(Mate::x_q_q(q_nuevo, m_giro[id]));
  m_sucio[id] = 1;
}

void Tabla_nodo::mostrar(std::uint32_t id, bool valor)
{
  assert(id < m_padre.size());
  m_visible[id] = valor ? 1 : 0;
}

void Tabla_nodo::copiar_transformacion(std::uint32_t destino, std::uint32_t origen)
{
  assert(destino < m_padre.size() && origen < m_padre.size());
  m_pos[destino]     = m_pos[origen];
  m_giro[destino]    = m_giro[origen];
  m_escala[destino]  = m_escala[origen];
  m_visible[destino] = m_visible[origen];
  m_sucio[destino]   = 1;
}

// Un solo bucle lineal, sin recursión: el padre siempre está antes que el hijo
void Tabla_nodo::actualizar_matrices()
{
  const std::uint32_t n = static_cast<std::uint32_t>(m_padre.size());

  for (std::uint32_t i = 0; i < n; i++)
  {
    const std::uint32_t p = m_padre[i];

    // Si el padre se recalculó en esta pasada, el hijo también
    if (p != ID_INVALIDO && m_sucio[p]) m_sucio[i] = 1;
    if (!m_sucio[i]) continue;

    const Mate::Trio& t = m_pos[i];
    const Mate::Trio& e = m_escala[i];

    const Matriz4 local = Mate::x_m_m(Mate::obtener_m_traslacion(t.x, t.y, t.z),
                          Mate::x_m_m(Mate::obtener_m_rotacion(m_giro[i]),
                                      Mate::obtener_m_escala(e.x, e.y, e.z)));

    m_matriz[i] = (p == ID_INVALIDO) ? local : Mate::x_m_m(m_matriz[p], local);
  }

  // Se limpia al final: los hijos miran el 'sucio' del padre durante la pasada
  for (std::uint32_t i = 0; i < n; i++) m_sucio[i] = 0;
}

// ===============================================================
// Tabla_dibujo
// ===============================================================
void Tabla_dibujo::agregar(std::uint32_t n, Malla m, Material mat, Mate::Color c)
{
  m_nodo.push_back(n);
  m_malla.push_back(m);
  m_material.push_back(mat);
  m_tinte.push_back(c);

  // Si añades una columna nueva y olvidas rellenarla aquí, esto avisa
  assert(m_malla.size() == m_nodo.size() && m_material.size() == m_nodo.size() &&
         m_tinte.size() == m_nodo.size());
}

std::uint32_t Tabla_dibujo::nodo(std::size_t k) const
{
  assert(k < m_nodo.size());
  return m_nodo[k];
}

Malla Tabla_dibujo::malla(std::size_t k) const
{
  assert(k < m_nodo.size());
  return m_malla[k];
}

Material Tabla_dibujo::material(std::size_t k) const
{
  assert(k < m_nodo.size());
  return m_material[k];
}

const Mate::Color& Tabla_dibujo::tinte(std::size_t k) const
{
  assert(k < m_nodo.size());
  return m_tinte[k];
}

void Tabla_dibujo::tintar_nodo(std::uint32_t nodo_id, const Mate::Color& c)
{
  for (std::size_t k = 0; k < m_nodo.size(); k++)
  {
    if (m_nodo[k] == nodo_id) m_tinte[k] = c;
  }
}

void Tabla_dibujo::copiar_nodo(std::uint32_t origen, std::uint32_t destino)
{
  const std::size_t cantidad_inicial = m_nodo.size();   // las entradas nuevas no se vuelven a visitar

  for (std::size_t k = 0; k < cantidad_inicial; k++)
  {
    // Los argumentos se copian antes de entrar a agregar, así que el push_back no los invalida
    if (m_nodo[k] == origen)
      agregar(destino, m_malla[k], m_material[k], m_tinte[k]);
  }
}

// ===============================================================
// Escena: creación
// ===============================================================
Modelo Escena::crear_nodo(Modelo padre)
{
  return Modelo{ nodos.agregar(padre.valor) };   // padre.valor ya es ID_INVALIDO si no hay padre
}

Modelo Escena::crear_modelo(Malla malla, Modelo padre, Material material)
{
  const Modelo id = crear_nodo(padre);
  m_mallas.agregar(id.valor, malla, material);
  return id;
}

Modelo Escena::crear_texto(Malla malla, Material material, Modelo padre)
{
  const Modelo id = crear_nodo(padre);
  m_textos.agregar(id.valor, malla, material);
  return id;
}

Modelo Escena::crear_texto_hud(Malla malla, Material material, Modelo padre)
{
  const Modelo id = crear_nodo(padre);
  m_textos_hud.agregar(id.valor, malla, material);
  return id;
}

void Escena::agregar_malla(Modelo nodo, Malla malla, Material material)
{
  assert(nodo.valor < nodos.cantidad());   // el nodo debe existir
  m_mallas.agregar(nodo.valor, malla, material);
}

void Escena::tinturar(Modelo id, const Mate::Color& c)
{
  m_mallas.tintar_nodo(id.valor, c);
  m_textos.tintar_nodo(id.valor, c);
  m_textos_hud.tintar_nodo(id.valor, c);
}

// ===============================================================
// Clonar: el padre se deduce de la columna 'padre' (costo único, al clonar)
// ===============================================================
Modelo Escena::clonar(Modelo origen, Modelo padre)
{
  const std::uint32_t o = origen.valor;
  const std::uint32_t cantidad_inicial = static_cast<std::uint32_t>(nodos.cantidad());

  const Modelo copia = crear_nodo(padre);
  const std::uint32_t c = copia.valor;

  nodos.copiar_transformacion(c, o);

  m_mallas.copiar_nodo(o, c);
  m_textos.copiar_nodo(o, c);
  m_textos_hud.copiar_nodo(o, c);

  // Los hijos del origen siempre tienen id mayor y existían antes de clonar
  for (std::uint32_t i = o + 1; i < cantidad_inicial; i++)
  {
    if (nodos.padre(i) == o) clonar(Modelo{ i }, copia);
  }
  return copia;
}

// ===============================================================
// Pasada de matrices
// ===============================================================
void Escena::actualizar_matrices()
{
  nodos.actualizar_matrices();
}

// ===============================================================
// Azúcar: delegan en Tabla_nodo, sin lógica propia
// ===============================================================
void Escena::posicionar(Modelo id, const Mate::Trio& t)  { nodos.posicionar(id.valor, t); }
void Escena::escalar(Modelo id, const Mate::Trio& t)     { nodos.escalar(id.valor, t); }
void Escena::escalar(Modelo id, float s)                 { nodos.escalar(id.valor, { s, s, s }); }
void Escena::orientar(Modelo id, const Mate::Cuate& q)   { nodos.orientar(id.valor, q); }
void Escena::rotar(Modelo id, const std::array<float, 3>& eje, float angulo) { nodos.rotar(id.valor, eje, angulo); }
void Escena::mostrar(Modelo id, bool valor)              { nodos.mostrar(id.valor, valor); }

const Matriz4& Escena::matriz(Modelo id) const { return nodos.matriz(id.valor); }
bool Escena::visible(Modelo id) const          { return nodos.visible(id.valor); }