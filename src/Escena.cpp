#include <Escena.h>
#include <cassert>
#include <Gestor.h>

Modelo Escena::crear_nodo(Modelo padre)
{
  return Modelo{ m_nodos.agregar(padre.valor) };   // padre.valor ya es ID_INVALIDO si no hay padre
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
  assert(nodo.valor < m_nodos.obt_cantidad());   // el nodo debe existir
  m_mallas.agregar(nodo.valor, malla, material, Mate::Color{}, skin);
}

std::uint32_t Escena::crear_piel(Esqueleto esqueleto, std::vector<Modelo> nodos_instancia)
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
  m_nodos.copiar_transformacion(copia.valor, origen.valor);
  mapa[origen.valor] = copia.valor;

  // Se recorre la cadena de hijos del origen. Los nodos con id >= cantidad_inicial
  // son copias recién creadas y no se visitan.
  for (std::uint32_t h = m_nodos.obt_primer_hijo(origen.valor);
       h != ID_INVALIDO && h < cantidad_inicial;
       h = m_nodos.obt_siguiente_hermano(h))
  {
    clonar_estructura(Modelo{ h }, copia, cantidad_inicial, mapa);
  }
  return copia;
}

Modelo Escena::clonar(Modelo origen, Modelo padre, Mapa_nodos& mapa)
{
  assert(origen.valido() && origen.valor < m_nodos.obt_cantidad());

  mapa.clear();
  const Modelo copia = clonar_estructura(origen, padre, static_cast<std::uint32_t>(m_nodos.obt_cantidad()), mapa);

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
  m_nodos.actualizar_matrices();
}

// ===============================================================
// Azúcar: delegan en Tabla_nodo, sin lógica propia
// ===============================================================
void Escena::posicionar(Modelo id, const Mate::Trio& t)  { m_nodos.posicionar(id.valor, t); }
void Escena::trasladar(Modelo id, const Mate::Trio& t) { m_nodos.trasladar(id.valor, t); }
void Escena::escalar(Modelo id, const Mate::Trio& t)     { m_nodos.escalar(id.valor, t); }
void Escena::escalar(Modelo id, float s)                 { m_nodos.escalar(id.valor, { s, s, s }); }
void Escena::orientar(Modelo id, const Mate::Cuate& q)   { m_nodos.orientar(id.valor, q); }
void Escena::rotar(Modelo id, const std::array<float, 3>& eje, float angulo) { m_nodos.rotar(id.valor, eje, angulo); }
void Escena::mostrar(Modelo id, bool valor)              { m_nodos.mostrar(id.valor, valor); }

const std::array<std::array<float, 4>, 4>& Escena::obt_matriz(Modelo id) const { return m_nodos.obt_matriz(id.valor); }
bool Escena::obt_visibilidad(Modelo id) const          { return m_nodos.obt_visibilidad(id.valor); }