#pragma once

#include <string>
#include <vector>
#include "Id.h"

class Gestor;   // el include real va en Importador.cpp
class Escena;

// Resultado de importar un glTF con todo lo que hace falta para animarlo.
struct Modelo_importado
{
  Modelo raiz;                         // el mismo Modelo que devuelve cargar_gltf
  std::vector<Modelo>    nodos;        // indexado por nodo glTF; Modelo{} (inválido) si no se creó
  std::vector<Animacion> animaciones;  // una por cada animación del archivo, en el mismo orden
  std::vector<Esqueleto> esqueletos;   // uno por cada skin del archivo, en el mismo orden
};

// Importador de modelos glTF 2.0 (.gltf y .glb).
// No guarda estado entre llamadas: por eso es un namespace y no una clase.
namespace Importador
{
  // Carga un modelo y lo deja dentro de 'escena'.
  //
  //  - Crea un Modelo raíz vacío (hijo de 'padre' si se indica) y devuelve su id.
  //    Mover, rotar o escalar ese Modelo mueve el objeto completo.
  //  - Cada nodo glTF pasa a ser un Modelo con su transformación (T, R, S).
  //  - Una malla con 1 primitiva vive en el propio nodo.
  //    Una malla con varias primitivas crea un Modelo hijo por cada primitiva.
  //  - Las texturas, mallas, materiales y animaciones se registran en el Gestor
  //    (sin duplicar: una imagen o una primitiva compartida se crea una sola vez).
  //
  // Política de errores:
  //  - Fallo de un recurso (archivo, buffer, imagen, índice fuera de rango,
  //    extensión obligatoria no soportada...) => lanza std::runtime_error
  //    con ruta, elemento e índice. Antes de lanzar imprime el resumen de avisos.
  //  - Cosas que se ignoran sin romper el resultado (skins, morph targets,
  //    tangentes, mapas normal/metálico, alpha...) => aviso por std::cerr y sigue.
  //
  // Nota: si falla a la mitad, lo ya creado en 'gestor' y 'escena' no se deshace.
  Modelo cargar_gltf(const std::string& ruta, Gestor& gestor, Escena& escena, Modelo padre = Modelo{});

  // Igual que cargar_gltf, pero además devuelve el mapeo de nodos glTF -> Modelo
  // y los clips de animación. cargar_gltf es solo una envoltura de esta función.
  Modelo_importado cargar_gltf_completo(const std::string& ruta, Gestor& gestor, Escena& escena, Modelo padre = Modelo{});

  // Copia un modelo ya importado (nodos, mallas, skins) y devuelve el Modelo_importado de la copia,
  // con su propio mapeo de nodos, listo para crearle un Reproductor propio.
  // Comparte con el original las mallas, materiales, animaciones y esqueletos (datos).
  Modelo_importado clonar_modelo(const Modelo_importado& origen, Escena& escena, Modelo padre = Modelo{});


}