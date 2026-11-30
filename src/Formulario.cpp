#include <Formulario.h>
#include <lib/stb_image.h>

#include <memory>
#include <stdexcept>
#include <string>

Formulario_textura Formulario_textura::atlas()
{
    Formulario_textura o;
    o.es_color    = false;
    o.envoltura_s = Envoltura::BORDE;
    o.envoltura_t = Envoltura::BORDE;
    o.mipmaps     = false;
    return o;
}

Formulario_imagen Formulario_imagen::decodificar(const std::vector<unsigned char>& bytes)
{
  int ancho = 0, alto = 0, canales = 0;

  // Se fuerza a 4 canales (RGBA)
  std::unique_ptr<unsigned char, decltype(&stbi_image_free)> datos(
    stbi_load_from_memory(bytes.data(), static_cast<int>(bytes.size()), &ancho, &alto, &canales, 4),
    stbi_image_free);

  if (!datos)
    throw std::runtime_error(std::string("No se pudo decodificar la imagen: ") + stbi_failure_reason());

  Formulario_imagen imagen;
  imagen.ancho = ancho;
  imagen.alto  = alto;
  imagen.pixeles.assign(datos.get(), datos.get() + static_cast<size_t>(ancho) * alto * 4);
  return imagen;
}