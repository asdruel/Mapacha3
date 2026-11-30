#pragma once

#include <string>
#include <vector>

// Única puerta de entrada a los archivos del motor.
// Hoy lee del disco; en Android la implementación leerá del APK (AAssetManager)
// sin que cambie ni una línea de quien la usa.
namespace Archivo
{
  // true si el recurso se puede abrir
  bool existe(const std::string& ruta);

  // Contenido completo como texto (shaders, configuraciones...)
  // Lanza std::runtime_error si no se puede leer.
  std::string leer_texto(const std::string& ruta);

  // Contenido completo en bytes (.glb, imágenes, .bin...)
  // Lanza std::runtime_error si no se puede leer.
  std::vector<unsigned char> leer_binario(const std::string& ruta);
}