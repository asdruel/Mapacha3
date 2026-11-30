#include <Archivo.h>

#include <fstream>
#include <stdexcept>

namespace Archivo
{
  bool existe(const std::string& ruta)
  {
    std::ifstream archivo(ruta, std::ios::binary);
    return archivo.is_open();
  }

  std::vector<unsigned char> leer_binario(const std::string& ruta)
  {
    // ate: abre posicionado al final, así tellg() nos da el tamaño
    std::ifstream archivo(ruta, std::ios::binary | std::ios::ate);
    if (!archivo.is_open())
      throw std::runtime_error("No se pudo abrir el archivo: " + ruta);

    const std::streamsize tamano = archivo.tellg();
    if (tamano < 0)
      throw std::runtime_error("No se pudo medir el archivo: " + ruta);

    archivo.seekg(0, std::ios::beg);

    std::vector<unsigned char> datos(static_cast<size_t>(tamano));
    if (tamano > 0 && !archivo.read(reinterpret_cast<char*>(datos.data()), tamano))
      throw std::runtime_error("Error leyendo el archivo: " + ruta);

    return datos;
  }

  std::string leer_texto(const std::string& ruta)
  {
    // Reutiliza leer_binario: una sola ruta de lectura que mantener y,
    // más tarde, una sola que reemplazar para Android.
    const std::vector<unsigned char> datos = leer_binario(ruta);
    return std::string(datos.begin(), datos.end());
  }
}