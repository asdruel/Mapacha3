#pragma once

#include <array>
#include <cstdint>
#include <vector>
#include <Id.h>
#include <Matematica.h>

using Matriz4 = std::array<std::array<float, 4>, 4>;

// ---------------------------------------------------------------
// Tabla de nodos: el índice ES el id. Todo nodo tiene una fila aquí.
// Reglas: todas las columnas tienen siempre el mismo largo,
//         y padre[i] < i (o ID_INVALIDO). Solo 'agregar' crea filas.
// ---------------------------------------------------------------
struct Tabla_nodo
{
  std::vector<std::uint32_t> padre;
  std::vector<Mate::Trio>    pos;
  std::vector<Mate::Cuate>   giro;     // identidad = (0,0,0,1)
  std::vector<Mate::Trio>    escala;   // por defecto (1,1,1)
  std::vector<Matriz4>       matriz;   // matriz mundo (la calcula actualizar_matrices)
  std::vector<std::uint8_t>  sucio;
  std::vector<std::uint8_t>  visible;

  std::uint32_t agregar(std::uint32_t p);

  void posicionar(std::uint32_t id, float x, float y, float z);
  void escalar(std::uint32_t id, float sx, float sy, float sz);
  void orientar(std::uint32_t id, const Mate::Cuate& q);
  void rotar(std::uint32_t id, const std::array<float, 3>& eje, float angulo);
};

// ---------------------------------------------------------------
// Tabla de dibujo: el índice es solo número de entrada.
// 'nodo' dice a qué nodo pertenece cada entrada.
// Se usa para tres tablas: mallas, textos del mundo y textos del HUD.
// ---------------------------------------------------------------
struct Tabla_dibujo
{
  std::vector<std::uint32_t>        nodo;
  std::vector<Malla>                malla;
  std::vector<Material>             material;
  std::vector<std::array<float, 4>> tinte;

  // Todo por valor: clonar llama a agregar con datos de la propia tabla,
  // y el push_back podría reubicarla.
  void agregar(std::uint32_t n, Malla m, Material mat, std::array<float, 4> t = Mate::color_identidad);
};

class Escena
{
  public:
    Tabla_nodo   nodos;
    Tabla_dibujo mallas;       // se dibujan con el shader principal
    Tabla_dibujo textos;       // texto en el mundo (cámara)
    Tabla_dibujo textos_hud;   // texto de pantalla (ortográfica)

    // Crea un nodo vacío (solo transformación). El padre debe existir ya.
    Modelo crear_nodo(Modelo padre = Modelo{});

    // Atajos: nodo + una entrada en la tabla correspondiente
    Modelo crear_modelo(Malla malla, Modelo padre = Modelo{}, Material material = Material{});
    Modelo crear_texto(Malla malla, Material material, Modelo padre = Modelo{});
    Modelo crear_texto_hud(Malla malla, Material material, Modelo padre = Modelo{});

    // Cambia el tinte de todas las entradas de dibujo del nodo (recorre las tablas: no usar cada frame)
    void tinturar(Modelo id, float r, float g, float b, float a = 1.0f);

    // Copia el nodo, sus entradas y todo su subárbol
    Modelo clonar(Modelo origen, Modelo padre = Modelo{});

    // Pasada: calcula la matriz mundo de los nodos sucios
    void actualizar_matrices();

  private:
    void copiar_entradas(Tabla_dibujo& tabla, std::uint32_t origen, std::uint32_t destino);
};