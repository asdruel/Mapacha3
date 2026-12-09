#include <Escena.h>
#include <cassert>
#include <Gestor.h>

Nodo Escena::crear_nodo(Nodo padre)
{
  return m_nodos.agregar(padre);   // padre.valor ya es ID_INVALIDO si no hay padre
}

/*
Nodo Escena::crear_modelo(Malla malla, Nodo padre, Material material)
{
  const Nodo id = crear_nodo(padre);
  m_mallas.agregar(id.valor, malla, material);
  return id;
}
*/
Modelo Escena::crear_modelo(Malla malla, Nodo padre, Material material)
{
  const Nodo nodo = crear_nodo(padre);
  return m_modelos.agregar(nodo, malla, material);
}

Texto Escena::crear_texto(Malla malla, Material material, Nodo padre)
{
  const Nodo nodo = crear_nodo(padre);
  return Texto{ m_textos.agregar(nodo, malla, material).valor };
}

Texto_hud Escena::crear_texto_hud(Malla malla, Material material, Nodo padre)
{
  const Nodo nodo = crear_nodo(padre);
  return Texto_hud{ m_textos_hud.agregar(nodo, malla, material).valor };
}

Forma_hud Escena::crear_forma_hud(Malla malla, Material material, Nodo padre)
{
  const Nodo nodo = crear_nodo(padre);
  return Forma_hud{ m_formas_hud.agregar(nodo, malla, material).valor };
}

Modelo Escena::agregar_malla(Nodo nodo, Malla malla, Material material, Piel piel)
{
  assert(nodo.valor < m_nodos.obt_cantidad());   // el nodo debe existir
  return m_modelos.agregar(nodo, malla, material, Mate::Color{}, piel);
}

Piel Escena::crear_piel(Esqueleto esqueleto, std::vector<Nodo> nodos_instancia)
{
  return m_skins.agregar(esqueleto, std::move(nodos_instancia));
}

void Escena::actualizar_paletas(const Gestor& gestor)
{
  m_skins.actualizar_paletas(*this, gestor);
}

/*
void Escena::tinturar(Nodo id, const Mate::Color& c)
{
  m_mallas.tintar_nodo(id.valor, c);
  m_textos.tintar_nodo(id.valor, c);
  m_textos_hud.tintar_nodo(id.valor, c);
  m_formas_hud.tintar_nodo(id.valor, c);
}
  */

void Escena::tinturar(Modelo id, const Mate::Color& c)
{
  m_modelos.tintar(id, c);
}

void Escena::tinturar(Texto id, const Mate::Color& c)
{
  m_textos.tintar(Modelo{ id.valor }, c);
}

void Escena::tinturar(Texto_hud id, const Mate::Color& c)
{
  m_textos_hud.tintar(Modelo{ id.valor }, c);
}

void Escena::tinturar(Forma_hud id, const Mate::Color& c)
{
  m_formas_hud.tintar(Modelo{ id.valor }, c);
}

Nodo Escena::clonar_estructura(Nodo origen, Nodo padre, std::uint32_t cantidad_inicial, Mapa_nodos& mapa)
{
  const Nodo copia = crear_nodo(padre);
  m_nodos.copiar_transformacion(copia, origen);
  mapa[origen.valor] = copia.valor;

  // Se recorre la cadena de hijos del origen. Los nodos con id >= cantidad_inicial
  // son copias recién creadas y no se visitan.
  for (Nodo h = m_nodos.obt_primer_hijo(origen);
       h.valido() && h.valor < cantidad_inicial;
       h = m_nodos.obt_siguiente_hermano(h))
  {
    clonar_estructura(h, copia, cantidad_inicial, mapa);
  }
  return copia;
}

Nodo Escena::clonar(Nodo origen, Nodo padre, Mapa_nodos& mapa)
{
  assert(origen.valido() && origen.valor < m_nodos.obt_cantidad());

  mapa.clear();
  const Nodo copia = clonar_estructura(origen, padre, static_cast<std::uint32_t>(m_nodos.obt_cantidad()), mapa);

  // Una piel nueva por cada piel usada por los modelos copiados.
  // Los nodos que no se clonaron (por ejemplo, huesos fuera del subárbol) se quedan como estaban.
  std::map<std::uint32_t, Piel> pieles_nuevas;   // piel original -> piel de la copia

  auto piel_para_copia = [&](Piel original) -> Piel
  {
    if (!original.valido()) return Piel{};

    auto it = pieles_nuevas.find(original.valor);
    if (it != pieles_nuevas.end()) return it->second;

    std::vector<Nodo> nodos_copia = m_skins.obt_nodos(original);   // copia del mapeo original
    for (Nodo& m : nodos_copia)
    {
      auto p = mapa.find(m.valor);
      if (p != mapa.end()) m = Nodo{ p->second };
    }

    const Piel nueva = m_skins.agregar(m_skins.obt_esqueleto(original), std::move(nodos_copia));
    pieles_nuevas[original.valor] = nueva;
    return nueva;
  };

  // El mapa está ordenado por id original, así que los modelos conservan su orden relativo
  for (const auto& par : mapa)
  {
    const Nodo nodo_origen{ par.first };
    const Nodo nodo_destino{ par.second };

    m_modelos.copiar_nodo(nodo_origen, nodo_destino, piel_para_copia);
    m_textos.copiar_nodo(nodo_origen, nodo_destino, piel_para_copia);
    m_textos_hud.copiar_nodo(nodo_origen, nodo_destino, piel_para_copia);
    m_formas_hud.copiar_nodo(nodo_origen, nodo_destino, piel_para_copia);
  }

  return copia;
}

Nodo Escena::clonar(Nodo origen, Nodo padre)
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
void Escena::posicionar(Nodo id, const Mate::Trio& t)  
{ 
  m_nodos.posicionar(id, t); 
}

void Escena::posicionar(Modelo id, const Mate::Trio& t)  
{ 
  posicionar( obt_nodo(id), t);
}

void Escena::posicionar(Texto id, const Mate::Trio& t)  
{ 
  posicionar( obt_nodo(id), t);
}

void Escena::posicionar(Texto_hud id, const Mate::Trio& t)  
{ 
  posicionar( obt_nodo(id), t);
}

void Escena::posicionar(Forma_hud id, const Mate::Trio& t)  
{ 
  posicionar( obt_nodo(id), t);
}

Nodo Escena::obt_nodo(Modelo id) const    { return Nodo{ m_modelos.obt_nodo(id.valor) }; }
Nodo Escena::obt_nodo(Texto id) const     { return Nodo{ m_textos.obt_nodo(id.valor) }; }
Nodo Escena::obt_nodo(Texto_hud id) const { return Nodo{ m_textos_hud.obt_nodo(id.valor) }; }
Nodo Escena::obt_nodo(Forma_hud id) const { return Nodo{ m_formas_hud.obt_nodo(id.valor) }; }

void Escena::trasladar(Nodo id, const Mate::Trio& t) { m_nodos.trasladar(id, t); }
void Escena::escalar(Nodo id, const Mate::Trio& t)     { m_nodos.escalar(id, t); }

void Escena::escalar(Nodo id, float s)                 
{ 
  m_nodos.escalar(id, { s, s, s }); 
}

void Escena::escalar(Modelo id, float s)                 
{ 
  escalar(obt_nodo(id), s); 
}
void Escena::orientar(Nodo id, const Mate::Cuate& q)   { m_nodos.orientar(id, q); }

void Escena::rotar(Nodo id, const std::array<float, 3>& eje, float angulo) 
{ 
  m_nodos.rotar(id, eje, angulo); 
}

void Escena::rotar(Modelo id, const std::array<float, 3>& eje, float angulo) 
{ 
  rotar(obt_nodo(id), eje, angulo); 
}


void Escena::mostrar(Nodo id, bool valor)              { m_nodos.mostrar(id, valor); }

const std::array<std::array<float, 4>, 4>& Escena::obt_matriz(Nodo id) const { return m_nodos.obt_matriz(id); }
bool Escena::obt_visibilidad(Nodo id) const          { return m_nodos.obt_visibilidad(id); }