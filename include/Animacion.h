#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>
#include <array>
#include <Matematica.h>
#include <Id.h>

class Gestor;
class Escena;


// Qué propiedad del nodo modifica un canal
enum class Propiedad_canal { TRASLACION, ROTACION, ESCALA };

// Cómo se calcula el valor entre dos keyframes
enum class Interpolacion { LINEAL, ESCALON, SPLINE_CUBICA };

// Un canal: "esta propiedad de este nodo cambia así a lo largo del tiempo".
struct Canal_animacion
{
  // Índice del nodo glTF al que apunta. El Reproductor lo traduce al Modelo
  // concreto de cada instancia.
  std::uint32_t   nodo_local = 0;
  Propiedad_canal propiedad  = Propiedad_canal::TRASLACION;
  Interpolacion   modo       = Interpolacion::LINEAL;

  // N tiempos en segundos, ascendentes.
  std::vector<float> tiempos;

  // Valores, N elementos de 3 floats (traslación, escala) o 4 (rotación x,y,z,w).
  // Con SPLINE_CUBICA hay 3 elementos por keyframe, en este orden:
  // tangente de entrada, valor, tangente de salida.
  std::vector<float> valores;
};

// Una animación completa: varios canales que avanzan juntos.
struct Clip_animacion
{
  std::string nombre;
  float duracion = 0.0f;   // el mayor de los tiempos de todos los canales
  std::vector<Canal_animacion> canales;
};

// Funciones puras: reciben un canal y un tiempo y devuelven el valor.
// No conocen la escena ni OpenGL, así que se pueden probar sin GPU.
namespace Muestreo
{
  // Devuelve k tal que tiempos[k] <= t < tiempos[k+1].
  // Si t está antes del primer tiempo devuelve 0; si está en o después del último,
  // devuelve el penúltimo índice (N-2), de modo que k+1 siempre es válido.
  // Requiere al menos 2 tiempos.
  std::size_t buscar_intervalo(const std::vector<float>& tiempos, float t);

  // Valor de un canal de traslación o escala en el tiempo t.
  // Fuera del rango de tiempos, se queda en el primer o último valor.
  Mate::Trio muestrear_trio(const Canal_animacion& canal, float t);

  // Valor de un canal de rotación en el tiempo t (usa slerp en modo lineal).
  Mate::Cuate muestrear_cuate(const Canal_animacion& canal, float t);
}

// Estado de reproducción de UNA instancia animada.
// El clip (datos) vive en el Gestor y se comparte; aquí solo está lo propio
// de cada instancia: qué nodos mueve, en qué tiempo va y a qué velocidad.
class Reproductor
{
  public:
    // 'nodos' traduce el índice de nodo glTF (nodo_local de cada canal)
    // al Modelo concreto de esta instancia (Modelo_importado::nodos).
    Reproductor(Animacion clip, std::vector<Nodo> nodos);

    void reproducir();    // reanuda (no cambia el tiempo)
    void pausar();        // congela en el tiempo actual
    void detener();       // pausa y vuelve al tiempo 0

    void def_bucle(bool valor)  { bucle = valor; }
    void def_velocidad(float v) { velocidad = v; }
    void def_tiempo(float t)    { tiempo = t; }

    float obt_tiempo() const { return tiempo; }
    bool  es_activo() const    { return activo; }

    // Avanza 'dt' segundos, muestrea el clip y escribe posición, giro y escala
    // en los nodos de la escena. Llamar ANTES de escena.actualizar_matrices().
    void actualizar(float dt, Escena& escena, const Gestor& gestor);

  private:
    Animacion clip;
    std::vector<Nodo> nodos;
    float tiempo    = 0.0f;
    float velocidad = 1.0f;
    bool  bucle     = true;
    bool  activo    = true;
};

// Máximo de huesos que el shader acepta por esqueleto.
// DEBE coincidir con el tamaño del arreglo u_huesos en principal.glsl.
inline constexpr std::size_t MAX_HUESOS = 128;

// Datos de un skin glTF. Son compartidos por todas las instancias del modelo.
struct Datos_esqueleto
{
  // Índice del nodo glTF de cada hueso, en el orden de skin.joints.
  // El joint k de un vértice (JOINTS_0) es huesos[k], no un índice de nodo.
  std::vector<std::uint32_t> huesos;

  // Inverse bind matrix de cada hueso (mismo orden que 'huesos'), en row-major
  // como el resto de Mate. Lleva un punto del espacio de la malla al del hueso
  // en la pose original. Si el archivo no las trae, son identidades.
  std::vector<std::array<std::array<float, 4>, 4>> ibm;
};

// Calcula la paleta de huesos de UNA instancia: una matriz por hueso, en espacio mundo.
//   paleta[k] = matriz mundo del hueso k * ibm[k]
//
//  - 'nodos_instancia' traduce índice de nodo glTF -> Modelo de esta instancia
//    (es Modelo_importado::nodos, el mismo que usa el Reproductor).
//  - Hay que llamarla DESPUÉS de escena.actualizar_matrices().
//  - Si un hueso no existe en la instancia, su matriz queda como identidad.
//  - 'paleta' se redimensiona; se puede reutilizar el mismo vector cada frame.
void calcular_paleta(const Escena& escena, const Datos_esqueleto& esqueleto,
                     const std::vector<Nodo>& nodos_instancia,
                     std::vector<std::array<std::array<float, 4>, 4>>& paleta,
                     std::vector<std::array<std::array<float, 3>, 3>>& paleta_normal);