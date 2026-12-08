#include <Escena.h>
#include <cassert>

#include <Gestor.h>
#include <utility>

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

  m_primer_hijo.push_back(ID_INVALIDO);
  m_ultimo_hijo.push_back(ID_INVALIDO);
  m_siguiente_hermano.push_back(ID_INVALIDO);

  const std::uint32_t id = static_cast<std::uint32_t>(m_padre.size() - 1);

  // Enlaza el nodo nuevo al final de la lista de hijos de su padre
  if (p != ID_INVALIDO)
  {
    if (m_ultimo_hijo[p] == ID_INVALIDO) m_primer_hijo[p] = id;                  // es su primer hijo
    else                                 m_siguiente_hermano[m_ultimo_hijo[p]] = id;   // cuelga del último hijo
    m_ultimo_hijo[p] = id;
  }

  // Si añades una columna nueva y olvidas rellenarla aquí, esto avisa
  assert(m_pos.size() == m_padre.size() && m_giro.size() == m_padre.size() &&
         m_escala.size() == m_padre.size() && m_matriz.size() == m_padre.size() &&
         m_sucio.size() == m_padre.size() && m_visible.size() == m_padre.size() &&
         m_primer_hijo.size() == m_padre.size() && m_ultimo_hijo.size() == m_padre.size() &&
         m_siguiente_hermano.size() == m_padre.size());

  return id;
}

std::uint32_t Tabla_nodo::padre(std::uint32_t id) const
{
  assert(id < m_padre.size());
  return m_padre[id];
}

std::uint32_t Tabla_nodo::primer_hijo(std::uint32_t id) const
{
  assert(id < m_padre.size());
  return m_primer_hijo[id];
}

std::uint32_t Tabla_nodo::siguiente_hermano(std::uint32_t id) const
{
  assert(id < m_padre.size());
  return m_siguiente_hermano[id];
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

void Tabla_nodo::trasladar(std::uint32_t id, const Mate::Trio& delta)
{
  assert(id < m_padre.size());
  
  m_pos[id].x += delta.x;
  m_pos[id].y += delta.y;
  m_pos[id].z += delta.z;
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

void Tabla_dibujo::agregar(std::uint32_t n, Malla m, Material mat, Mate::Color c, std::uint32_t skin)
{
  const std::uint32_t k = static_cast<std::uint32_t>(m_nodo.size());   // número de la entrada nueva

  m_nodo.push_back(n);
  m_malla.push_back(m);
  m_material.push_back(mat);
  m_tinte.push_back(c);
  m_skin.push_back(skin);
  m_siguiente_entrada.push_back(ID_INVALIDO);   // la entrada nace sin "siguiente"

  // Las columnas por nodo crecen cuando hace falta
  if (n >= m_primera_entrada.size())
  {
    m_primera_entrada.resize(n + 1, ID_INVALIDO);
    m_ultima_entrada.resize(n + 1, ID_INVALIDO);
  }

  // Enlaza la entrada nueva al final de la lista de entradas de su nodo
  if (m_ultima_entrada[n] == ID_INVALIDO) m_primera_entrada[n] = k;               // primera entrada del nodo
  else                                    m_siguiente_entrada[m_ultima_entrada[n]] = k;   // cuelga de la última
  m_ultima_entrada[n] = k;

  // Si añades una columna nueva y olvidas rellenarla aquí, esto avisa
  assert(m_malla.size() == m_nodo.size() && m_material.size() == m_nodo.size() &&
         m_tinte.size() == m_nodo.size() && m_skin.size() == m_nodo.size() &&
         m_siguiente_entrada.size() == m_nodo.size());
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

std::uint32_t Tabla_dibujo::skin(std::size_t k) const
{
  assert(k < m_nodo.size());
  return m_skin[k];
}

void Tabla_dibujo::tintar_nodo(std::uint32_t nodo_id, const Mate::Color& c)
{
  if (nodo_id >= m_primera_entrada.size()) return;   // este nodo nunca tuvo dibujos

  for (std::uint32_t k = m_primera_entrada[nodo_id]; k != ID_INVALIDO; k = m_siguiente_entrada[k])
  {
    m_tinte[k] = c;
  }
}

void Tabla_dibujo::copiar_nodo(std::uint32_t origen, std::uint32_t destino,
                               const std::function<std::uint32_t(std::uint32_t)>& traducir_skin)
{
  if (origen >= m_primera_entrada.size()) return;   // el origen nunca tuvo dibujos

  // Protección: si origen == destino, las entradas nuevas se añadirían a esta misma cadena
  const std::uint32_t tope = m_ultima_entrada[origen];
  if (tope == ID_INVALIDO) return;   // el origen no tiene entradas

  for (std::uint32_t k = m_primera_entrada[origen]; ; k = m_siguiente_entrada[k])
  {
    // Los argumentos se copian antes de entrar a agregar, así que el push_back no los invalida
    agregar(destino, m_malla[k], m_material[k], m_tinte[k], traducir_skin(m_skin[k]));
    if (k == tope) break;
  }
}

// ===============================================================
// Tabla_skin
// ===============================================================
std::uint32_t Tabla_skin::agregar(Esqueleto esqueleto, std::vector<Modelo> nodos)
{
  m_esqueleto.push_back(esqueleto);
  m_nodos.push_back(std::move(nodos));
  m_paleta.emplace_back();

  assert(m_nodos.size() == m_esqueleto.size() && m_paleta.size() == m_esqueleto.size());

  return static_cast<std::uint32_t>(m_esqueleto.size() - 1);
}

Esqueleto Tabla_skin::esqueleto(std::uint32_t i) const
{
  assert(i < m_esqueleto.size());
  return m_esqueleto[i];
}

const std::vector<Modelo>& Tabla_skin::nodos(std::uint32_t i) const
{
  assert(i < m_esqueleto.size());
  return m_nodos[i];
}

const std::vector<Matriz4>& Tabla_skin::paleta(std::uint32_t i) const
{
  assert(i < m_esqueleto.size());
  return m_paleta[i];
}

void Tabla_skin::actualizar_paletas(const Escena& escena, const Gestor& gestor)
{
  for (std::size_t i = 0; i < m_esqueleto.size(); i++)
  {
    calcular_paleta(escena, gestor.obtener_esqueleto(m_esqueleto[i]), m_nodos[i], m_paleta[i]);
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

Modelo Escena::crear_forma_hud(Malla malla, Material material, Modelo padre)
{
  const Modelo id = crear_nodo(padre);
  m_formas_hud.agregar(id.valor, malla, material);
  return id;
}

void Escena::agregar_malla(Modelo nodo, Malla malla, Material material, std::uint32_t skin)
{
  assert(nodo.valor < nodos.cantidad());   // el nodo debe existir
  m_mallas.agregar(nodo.valor, malla, material, Mate::Color{}, skin);
}

std::uint32_t Escena::crear_skin(Esqueleto esqueleto, std::vector<Modelo> nodos_instancia)
{
  return m_skins.agregar(esqueleto, std::move(nodos_instancia));
}

void Escena::actualizar_paletas(const Gestor& gestor)
{
  m_skins.actualizar_paletas(*this, gestor);
}

void Escena::tinturar(Modelo id, const Mate::Color& c)
{
  m_mallas.tintar_nodo(id.valor, c);
  m_textos.tintar_nodo(id.valor, c);
  m_textos_hud.tintar_nodo(id.valor, c);
  m_formas_hud.tintar_nodo(id.valor, c);
}

Modelo Escena::clonar_estructura(Modelo origen, Modelo padre, std::uint32_t cantidad_inicial, Mapa_nodos& mapa)
{
  const Modelo copia = crear_nodo(padre);
  nodos.copiar_transformacion(copia.valor, origen.valor);
  mapa[origen.valor] = copia.valor;

  // Se recorre la cadena de hijos del origen. Los nodos con id >= cantidad_inicial
  // son copias recién creadas y no se visitan.
  for (std::uint32_t h = nodos.primer_hijo(origen.valor);
       h != ID_INVALIDO && h < cantidad_inicial;
       h = nodos.siguiente_hermano(h))
  {
    clonar_estructura(Modelo{ h }, copia, cantidad_inicial, mapa);
  }
  return copia;
}

Modelo Escena::clonar(Modelo origen, Modelo padre, Mapa_nodos& mapa)
{
  assert(origen.valido() && origen.valor < nodos.cantidad());

  mapa.clear();
  const Modelo copia = clonar_estructura(origen, padre, static_cast<std::uint32_t>(nodos.cantidad()), mapa);

  // Una fila de skin nueva por cada fila usada por las entradas copiadas.
  // Los nodos que no se clonaron (por ejemplo, huesos fuera del subárbol) se quedan como estaban.
  std::map<std::uint32_t, std::uint32_t> filas_nuevas;   // fila original -> fila de la copia

  auto fila_para_copia = [&](std::uint32_t fila_original) -> std::uint32_t
  {
    if (fila_original == ID_INVALIDO) return ID_INVALIDO;

    auto it = filas_nuevas.find(fila_original);
    if (it != filas_nuevas.end()) return it->second;

    std::vector<Modelo> nodos_copia = m_skins.nodos(fila_original);   // copia del mapeo original
    for (Modelo& m : nodos_copia)
    {
      auto p = mapa.find(m.valor);
      if (p != mapa.end()) m = Modelo{ p->second };
    }

    const std::uint32_t nueva = m_skins.agregar(m_skins.esqueleto(fila_original), std::move(nodos_copia));
    filas_nuevas[fila_original] = nueva;
    return nueva;
  };

  // El mapa está ordenado por id original, así que las entradas conservan su orden relativo
  for (const auto& par : mapa)
  {
    m_mallas.copiar_nodo(par.first, par.second, fila_para_copia);
    m_textos.copiar_nodo(par.first, par.second, fila_para_copia);
    m_textos_hud.copiar_nodo(par.first, par.second, fila_para_copia);
    m_formas_hud.copiar_nodo(par.first, par.second, fila_para_copia);
  }

  return copia;
}

Modelo Escena::clonar(Modelo origen, Modelo padre)
{
  Mapa_nodos mapa;
  return clonar(origen, padre, mapa);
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
void Escena::trasladar(Modelo id, const Mate::Trio& t) { nodos.trasladar(id.valor, t); }
void Escena::escalar(Modelo id, const Mate::Trio& t)     { nodos.escalar(id.valor, t); }
void Escena::escalar(Modelo id, float s)                 { nodos.escalar(id.valor, { s, s, s }); }
void Escena::orientar(Modelo id, const Mate::Cuate& q)   { nodos.orientar(id.valor, q); }
void Escena::rotar(Modelo id, const std::array<float, 3>& eje, float angulo) { nodos.rotar(id.valor, eje, angulo); }
void Escena::mostrar(Modelo id, bool valor)              { nodos.mostrar(id.valor, valor); }

const Matriz4& Escena::matriz(Modelo id) const { return nodos.matriz(id.valor); }
bool Escena::visible(Modelo id) const          { return nodos.visible(id.valor); }