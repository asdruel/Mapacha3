#include <Importador.h>

#include <Archivo.h>
#include <Escena.h>
#include <Gestor.h>
#include <Datos_material.h>
#include <Animacion.h>
#include <Matematica.h>
#include <Id.h>

// El #define CGLTF_IMPLEMENTATION vive en otro .cpp; aquí solo se usa la interfaz.
#include <lib/cgltf.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <map>
#include <memory>
#include <numeric>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>

// ---------------------------------------------------------------
// Formato de cada vértice que espera Malla_openGL (8 floats):
// [px py pz  nx ny nz  u v]
// ---------------------------------------------------------------

namespace
{
  constexpr int MAX_DETALLES_POR_AVISO = 6;     // cuántos ejemplos se imprimen por categoría
  constexpr int MAX_PROFUNDIDAD_NODOS  = 512;   // protección contra jerarquías absurdas

  // ===============================================================
  // Utilidades de texto
  // ===============================================================

  std::string nombre_de(const char* nombre)
  {
    if (nombre && nombre[0] != '\0') return std::string("'") + nombre + "'";
    return "<sin nombre>";
  }

  std::string a_texto(std::size_t n) { return std::to_string(n); }

  // Traduce las constantes de wrap de glTF a nuestro Formulario_textura
  Formulario_textura::Envoltura traducir_wrap(int wrap)
  {
    switch (wrap)
    {
      case 33071: return Formulario_textura::Envoltura::BORDE;
      case 33648: return Formulario_textura::Envoltura::ESPEJO;
      default:    return Formulario_textura::Envoltura::REPETIR;   // 10497 o sin especificar
    }
  }

  // Traduce un filtro de glTF a CERCANO o LINEAL (los modos *_MIPMAP_* se reducen a su filtro base)
  Formulario_textura::Filtro traducir_filtro(int filtro)
  {
    switch (filtro)
    {
      case 9728:   // NEAREST
      case 9984:   // NEAREST_MIPMAP_NEAREST
      case 9986:   // NEAREST_MIPMAP_LINEAR
        return Formulario_textura::Filtro::CERCANO;
      default:     // 9729, 9985, 9987 o sin especificar
        return Formulario_textura::Filtro::LINEAL;
    }
  }

  // Windows usa '\', pero cgltf y Android prefieren '/'
  std::string normalizar_ruta(std::string ruta)
  {
    std::replace(ruta.begin(), ruta.end(), '\\', '/');
    return ruta;
  }

  // "modelos/casa/casa.gltf" -> "modelos/casa/"   (incluye la barra final)
  std::string carpeta_de(const std::string& ruta)
  {
    const std::size_t pos = ruta.find_last_of('/');
    return (pos == std::string::npos) ? std::string() : ruta.substr(0, pos + 1);
  }

  const char* texto_resultado(cgltf_result r)
  {
    switch (r)
    {
      case cgltf_result_success:         return "exito";
      case cgltf_result_data_too_short:  return "datos incompletos (archivo cortado o buffer mas pequeno de lo declarado)";
      case cgltf_result_unknown_format:  return "formato desconocido (no parece un .gltf ni un .glb)";
      case cgltf_result_invalid_json:    return "JSON invalido";
      case cgltf_result_invalid_gltf:    return "glTF invalido (rompe la especificacion)";
      case cgltf_result_invalid_options: return "opciones de cgltf invalidas";
      case cgltf_result_file_not_found:  return "archivo no encontrado";
      case cgltf_result_io_error:        return "error de lectura";
      case cgltf_result_out_of_memory:   return "sin memoria";
      case cgltf_result_legacy_gltf:     return "glTF 1.0 (antiguo): solo se soporta glTF 2.0";
      default:                           return "error desconocido de cgltf";
    }
  }

  // Decodifica base64 (para imágenes incrustadas como "data:image/png;base64,...")
  bool decodificar_base64(const char* texto, std::vector<unsigned char>& salida)
  {
    auto valor = [](char c) -> int
    {
      if (c >= 'A' && c <= 'Z') return c - 'A';
      if (c >= 'a' && c <= 'z') return c - 'a' + 26;
      if (c >= '0' && c <= '9') return c - '0' + 52;
      if (c == '+' || c == '-') return 62;   // '-' = variante URL-safe
      if (c == '/' || c == '_') return 63;
      return -1;
    };

    unsigned int acumulador = 0;
    int bits = 0;

    for (const char* p = texto; *p != '\0' && *p != '='; p++)
    {
      if (*p == ' ' || *p == '\n' || *p == '\r' || *p == '\t') continue;

      const int v = valor(*p);
      if (v < 0) return false;

      acumulador = (acumulador << 6) | static_cast<unsigned int>(v);
      bits += 6;

      if (bits >= 8)
      {
        bits -= 8;
        salida.push_back(static_cast<unsigned char>((acumulador >> bits) & 0xFF));
      }
    }
    return true;
  }

  // ===============================================================
  // Avisos: se acumulan por categoría y se imprimen todos al final
  // (también cuando el import falla), listos para copiar y pegar.
  // ===============================================================
  struct Avisos
  {
    std::map<std::string, std::vector<std::string>> por_categoria;

    void agregar(const std::string& categoria, const std::string& detalle)
    {
      por_categoria[categoria].push_back(detalle);
    }

    std::size_t total() const
    {
      std::size_t n = 0;
      for (const auto& par : por_categoria) n += par.second.size();
      return n;
    }

    void imprimir_resumen(const std::string& ruta) const
    {
      if (por_categoria.empty())
      {
        std::cerr << "[Importador] '" << ruta << "': sin avisos.\n";
        return;
      }

      std::cerr << "[Importador] '" << ruta << "': " << total() << " aviso(s):\n";
      for (const auto& par : por_categoria)
      {
        std::cerr << "  [AVISO] " << par.first << " (" << par.second.size() << "):\n";

        int mostrados = 0;
        for (const std::string& detalle : par.second)
        {
          if (mostrados == MAX_DETALLES_POR_AVISO)
          {
            std::cerr << "      ... y " << (par.second.size() - MAX_DETALLES_POR_AVISO) << " mas\n";
            break;
          }
          std::cerr << "      - " << detalle << "\n";
          mostrados++;
        }
      }
    }
  };

  // ===============================================================
  // Lectura de archivos para cgltf (buffers .bin externos)
  // Todo pasa por Archivo::, así Android solo cambia Archivo.cpp.
  // ===============================================================
  struct DatosArchivo
  {
    std::string ultimo_error;   // qué archivo falló y por qué
  };

  cgltf_result leer_archivo_cgltf(const cgltf_memory_options*, const cgltf_file_options* opciones_archivo,
                                  const char* ruta, cgltf_size* tamano, void** datos)
  {
    DatosArchivo* info = static_cast<DatosArchivo*>(opciones_archivo->user_data);

    try
    {
      if (!Archivo::existe(ruta))
      {
        info->ultimo_error = std::string("no existe el archivo '") + ruta + "' (revisa nombre y mayusculas/minusculas)";
        return cgltf_result_file_not_found;
      }

      const std::vector<unsigned char> bytes = Archivo::leer_binario(ruta);
      if (bytes.empty())
      {
        info->ultimo_error = std::string("el archivo '") + ruta + "' esta vacio";
        return cgltf_result_io_error;
      }

      // cgltf libera con free() por defecto (nuestras 'memory options' van en cero)
      void* memoria = std::malloc(bytes.size());
      if (!memoria) return cgltf_result_out_of_memory;
      std::memcpy(memoria, bytes.data(), bytes.size());

      if (tamano) *tamano = bytes.size();
      *datos = memoria;
      return cgltf_result_success;
    }
    catch (const std::exception& e)
    {
      info->ultimo_error = std::string("error leyendo '") + ruta + "': " + e.what();
      return cgltf_result_io_error;
    }
  }

  void liberar_archivo_cgltf(const cgltf_memory_options*, const cgltf_file_options*, void* datos, cgltf_size)
  {
    std::free(datos);
  }

  // ===============================================================
  // Datos que el importador guarda por cada material glTF
  // ===============================================================
  struct InfoMaterial
  {
    Material id;
    bool  tiene_textura = false;        // true si el material trae textura de color
    int   texcoord = 0;                 // qué conjunto TEXCOORD_n usa la textura de color
    bool  tiene_transform = false;      // KHR_texture_transform
    float offset[2] = { 0.0f, 0.0f };
    float rotacion  = 0.0f;
    float escala[2] = { 1.0f, 1.0f };
  };

  // ===============================================================
  // Trabajo: todo el estado temporal de UN import.
  // Vive solo durante cargar_gltf_completo y se destruye al terminar.
  // ===============================================================
  struct Trabajo
  {
    const cgltf_data* datos;
    Gestor&  gestor;
    Escena&  escena;
    Avisos&  avisos;
    std::string ruta;
    std::string carpeta;

    std::vector<InfoMaterial> materiales;                          // indexado como data->materials
    std::unordered_map<std::uint64_t, Textura> cache_texturas;     // (imagen, es_color) -> Textura
    std::unordered_map<const cgltf_primitive*, Malla> cache_mallas;
    std::vector<bool> visitado;                                    // por nodo, para detectar ciclos


    // Malla con skin que espera a que el mapeo de nodos esté completo para registrarse
    struct Dibujo_pendiente
    {
      Nodo      nodo;
      Malla       malla;
      Material    material;
      std::size_t skin;   // índice del cgltf_skin
    };
    std::vector<Dibujo_pendiente> dibujos_con_skin;

    std::vector<Nodo>    nodos_modelo;          // nodo glTF -> Modelo creado (inválido si no se creó)
    std::vector<Animacion> animaciones_creadas;   // una por cada cgltf_animation
    std::vector<Esqueleto> esqueletos_creados;    // uno por cada cgltf_skin

    // Estadísticas para el resumen final
    std::size_t n_modelos = 0;
    std::size_t n_partes = 0;
    std::size_t n_triangulos = 0;
    std::size_t n_texturas = 0;

    Trabajo(const cgltf_data* d, Gestor& g, Escena& e, Avisos& a, const std::string& r)
      : datos(d), gestor(g), escena(e), avisos(a), ruta(r), carpeta(carpeta_de(r))
    {
    }

    // -----------------------------------------------------------
    // Error fatal con todo el contexto
    // -----------------------------------------------------------
    [[noreturn]] void fallar(const std::string& donde, const std::string& detalle) const
    {
      throw std::runtime_error("[Importador] '" + ruta + "' > " + donde + ": " + detalle);
    }

    // -----------------------------------------------------------
    // IMÁGENES -> bytes
    // -----------------------------------------------------------
    std::vector<unsigned char> leer_bytes_imagen(const cgltf_image& img, const std::string& donde) const
    {
      // Formatos que stb_image no sabe decodificar
      if (img.mime_type)
      {
        const std::string mime = img.mime_type;
        if (mime.find("ktx") != std::string::npos || mime.find("webp") != std::string::npos ||
            mime.find("basis") != std::string::npos)
        {
          fallar(donde, "imagen de tipo '" + mime + "': stb_image no la puede decodificar "
                        "(re-exporta el modelo con texturas PNG o JPG)");
        }
      }

      // Caso 1: imagen dentro del .glb (o de un buffer) vía bufferView
      if (img.buffer_view)
      {
        const cgltf_buffer_view* vista = img.buffer_view;
        const cgltf_buffer* buffer = vista->buffer;

        if (!buffer || !buffer->data)
          fallar(donde, "la imagen incrustada apunta a un buffer que no se cargo");
        if (vista->offset + vista->size > buffer->size)
          fallar(donde, "la imagen incrustada se sale del buffer (offset " + a_texto(vista->offset) +
                        " + tamano " + a_texto(vista->size) + " > " + a_texto(buffer->size) + ")");

        const unsigned char* inicio = static_cast<const unsigned char*>(buffer->data) + vista->offset;
        return std::vector<unsigned char>(inicio, inicio + vista->size);
      }

      if (!img.uri)
        fallar(donde, "la imagen no tiene ni 'uri' ni 'bufferView'");

      std::string uri = img.uri;

      // Caso 2: data URI (base64 incrustado en el .gltf)
      if (uri.rfind("data:", 0) == 0)
      {
        const std::size_t coma = uri.find(',');
        if (coma == std::string::npos || uri.substr(0, coma).find(";base64") == std::string::npos)
          fallar(donde, "data URI de imagen sin ';base64' o sin ','");

        std::vector<unsigned char> bytes;
        if (!decodificar_base64(uri.c_str() + coma + 1, bytes))
          fallar(donde, "base64 de la imagen con caracteres invalidos");
        if (bytes.empty())
          fallar(donde, "la imagen base64 esta vacia");
        return bytes;
      }

      // Caso 3: archivo externo
      if (uri.find("://") != std::string::npos)
        fallar(donde, "URI remota no soportada: " + uri);

      cgltf_decode_uri(&uri[0]);                       // %20 -> espacio, etc. (en sitio)
      uri.resize(std::strlen(uri.c_str()));

      const std::string ruta_imagen = carpeta + normalizar_ruta(uri);

      if (!Archivo::existe(ruta_imagen))
        fallar(donde, "no existe la imagen '" + ruta_imagen + "' (revisa nombre y mayusculas/minusculas)");

      std::vector<unsigned char> bytes;
      try
      {
        bytes = Archivo::leer_binario(ruta_imagen);
      }
      catch (const std::exception& e)
      {
        fallar(donde, "no se pudo leer la imagen '" + ruta_imagen + "': " + e.what());
      }

      if (bytes.empty())
        fallar(donde, "la imagen '" + ruta_imagen + "' esta vacia");
      return bytes;
    }

    // -----------------------------------------------------------
    // TEXTURAS (con caché: una imagen se sube a la GPU una sola vez)
    // -----------------------------------------------------------
    Textura obtener_textura(const cgltf_texture* tex, bool es_color, const std::string& donde)
    {
      if (!tex->image)
        fallar(donde, "la textura " + nombre_de(tex->name) +
                      " no tiene imagen (¿usa KHR_texture_basisu o EXT_texture_webp?)");

      const std::size_t indice_imagen = cgltf_image_index(datos, tex->image);

      // Sampler: índice 0 = "sin sampler" (valores por defecto); k+1 = datos->samplers[k]
      const std::size_t indice_sampler = tex->sampler ? cgltf_sampler_index(datos, tex->sampler) + 1 : 0;

      const std::uint64_t clave = (static_cast<std::uint64_t>(indice_imagen) * 1024 + indice_sampler) * 2
                                  + (es_color ? 1 : 0);



      auto it = cache_texturas.find(clave);
      if (it != cache_texturas.end()) return it->second;

      const std::string donde_imagen = donde + " > imagen[" + a_texto(indice_imagen) + "] " +
                                       nombre_de(tex->image->name);

      const std::vector<unsigned char> bytes = leer_bytes_imagen(*tex->image, donde_imagen);

      Textura resultado;
      try
      {
        Formulario_textura opciones;
        opciones.es_color = es_color;

        if (tex->sampler)
        {
          opciones.envoltura_s    = traducir_wrap(tex->sampler->wrap_s);
          opciones.envoltura_t    = traducir_wrap(tex->sampler->wrap_t);
          opciones.filtro_ampliar = traducir_filtro(tex->sampler->mag_filter);
          opciones.filtro_reducir = traducir_filtro(tex->sampler->min_filter);
        }

        resultado = gestor.crear_textura(bytes, opciones);
      }
      catch (const std::exception& e)
      {
        fallar(donde_imagen, std::string("no se pudo decodificar/subir la imagen (") +
                             a_texto(bytes.size()) + " bytes): " + e.what());
      }

      n_texturas++;
      cache_texturas[clave] = resultado;
      return resultado;
    }

    // -----------------------------------------------------------
    // MATERIALES: color base + textura de color (lo que soporta el motor hoy)
    // -----------------------------------------------------------
    void crear_materiales()
    {
      materiales.assign(datos->materials_count, InfoMaterial{});

      for (std::size_t i = 0; i < datos->materials_count; i++)
      {
        const cgltf_material& m = datos->materials[i];
        InfoMaterial& info = materiales[i];
        Datos_material material;
        const std::string donde = "material[" + a_texto(i) + "] " + nombre_de(m.name);

        Mate::Color color;
        const cgltf_texture_view* vista_color = nullptr;

        if (m.has_pbr_metallic_roughness)
        {
          const auto& pbr = m.pbr_metallic_roughness;

          color = { pbr.base_color_factor[0], pbr.base_color_factor[1],
                    pbr.base_color_factor[2], pbr.base_color_factor[3] };

          vista_color = &pbr.base_color_texture;

          if (pbr.metallic_roughness_texture.texture)
            avisos.agregar("Textura metallic/roughness ignorada", donde);
        }
        else if (m.has_pbr_specular_glossiness)
        {
          const auto& sg = m.pbr_specular_glossiness;

          color = { sg.diffuse_factor[0], sg.diffuse_factor[1],
                    sg.diffuse_factor[2], sg.diffuse_factor[3] };

          vista_color = &sg.diffuse_texture;
          avisos.agregar("Material specular-glossiness (se usa solo el color difuso)", donde);
        }
        else
        {
          avisos.agregar("Material sin modelo PBR (se usa color blanco)", donde);
        }

        material.colorear(color);

        if (vista_color && vista_color->texture)
        {
          material.agregar_textura_color(obtener_textura(vista_color->texture, true, donde));
          info.tiene_textura = true;
          info.texcoord = vista_color->texcoord;

          // KHR_texture_transform: lo aplicamos directo a las UV al construir la malla
          if (vista_color->has_transform)
          {
            const auto& t = vista_color->transform;
            info.tiene_transform = true;
            info.offset[0] = t.offset[0];  info.offset[1] = t.offset[1];
            info.rotacion  = t.rotation;
            info.escala[0] = t.scale[0];   info.escala[1] = t.scale[1];
            if (t.has_texcoord) info.texcoord = t.texcoord;
          }
        }

        // Cosas del material que el motor todavía no usa
        if (m.normal_texture.texture)    avisos.agregar("Normal map ignorado", donde);
        if (m.occlusion_texture.texture) avisos.agregar("Mapa de oclusion ignorado", donde);

        // --- Emisivo ---
        float emisivo[3] = { m.emissive_factor[0], m.emissive_factor[1], m.emissive_factor[2] };

        if (m.has_emissive_strength)   // KHR_materials_emissive_strength: multiplica el emisivo
        {
          for (int k = 0; k < 3; k++) emisivo[k] *= m.emissive_strength.emissive_strength;
        }
        material.emitir(emisivo[0], emisivo[1], emisivo[2]);

        if (m.emissive_texture.texture)
        {
          material.agregar_textura_emisiva(obtener_textura(m.emissive_texture.texture, true, donde));

          // El vértice solo guarda UN juego de UV: el de la textura de color.
          // Si no hay textura de color, se usa el de la emisiva.
          if (!info.tiene_textura)
          {
            info.tiene_textura = true;
            info.texcoord = m.emissive_texture.texcoord;
          }
          else if (m.emissive_texture.texcoord != info.texcoord)
          {
            avisos.agregar("Textura emisiva con otro juego de UV que la de color (se usa el de la de color)", donde);
          }

          if (m.emissive_texture.has_transform)
            avisos.agregar("KHR_texture_transform en textura emisiva ignorado", donde);
        }

        // --- Transparencia y caras ---
        if (m.alpha_mode == cgltf_alpha_mode_mask)
          material.def_alfa(Modo_alfa::MASCARA, m.alpha_cutoff);
        else if (m.alpha_mode == cgltf_alpha_mode_blend)
          material.def_alfa(Modo_alfa::MEZCLA);
        // opaque: ya es el valor por defecto del Material

        material.def_doble_cara(m.double_sided);

        info.id = gestor.crear_material(material);
      }
    }

    const InfoMaterial* info_de(const cgltf_primitive& prim) const
    {
      if (!prim.material) return nullptr;
      return &materiales[cgltf_material_index(datos, prim.material)];
    }

    // -----------------------------------------------------------
    // Lee un accessor completo como floats ya desempaquetados
    // (cgltf resuelve stride, normalizados, sparse, etc.)
    // -----------------------------------------------------------
    void leer_floats(const cgltf_accessor* acc, std::size_t componentes, const char* que,
                     const std::string& donde, std::vector<float>& salida) const
    {
      salida.assign(acc->count * componentes, 0.0f);
      const std::size_t leidos = cgltf_accessor_unpack_floats(acc, salida.data(), salida.size());
      if (leidos != salida.size())
        fallar(donde, std::string("no se pudo leer el accessor de ") + que + " (esperaba " +
                      a_texto(salida.size()) + " floats, cgltf devolvio " + a_texto(leidos) + ")");
    }

    // -----------------------------------------------------------
    // MALLAS: una primitiva glTF = una Malla del Gestor
    // Devuelve Malla inválida si la primitiva se omite (con aviso).
    // -----------------------------------------------------------
    Malla obtener_malla(const cgltf_primitive& prim, const std::string& donde)
    {
      auto it = cache_mallas.find(&prim);
      if (it != cache_mallas.end()) return it->second;

      Malla vacia;   // inválida
      cache_mallas[&prim] = vacia;   // si algo se omite, queda registrado como omitido

      // --- Tipo de primitiva ---
      if (prim.type == cgltf_primitive_type_points || prim.type == cgltf_primitive_type_lines ||
          prim.type == cgltf_primitive_type_line_loop || prim.type == cgltf_primitive_type_line_strip)
      {
        avisos.agregar("Primitiva de puntos/lineas omitida (solo se soportan triangulos)", donde);
        return vacia;
      }

      const InfoMaterial* info = info_de(prim);

      // --- Localizar atributos ---
      const cgltf_accessor* a_pos = nullptr;
      const cgltf_accessor* a_nor = nullptr;
      const cgltf_accessor* a_uv = nullptr;          // el TEXCOORD que pide el material
      const cgltf_accessor* a_uv_cero = nullptr;     // TEXCOORD_0 por si el pedido no existe
      const cgltf_accessor* a_joints = nullptr;
      const cgltf_accessor* a_pesos  = nullptr;
      const int uv_pedido = info ? info->texcoord : 0;

      for (std::size_t i = 0; i < prim.attributes_count; i++)
      {
        const cgltf_attribute& at = prim.attributes[i];

        if (at.type == cgltf_attribute_type_position)
        {
          if (!a_pos) a_pos = at.data;
        }
        else if (at.type == cgltf_attribute_type_normal)
        {
          if (!a_nor) a_nor = at.data;
        }
        else if (at.type == cgltf_attribute_type_texcoord)
        {
          if (at.index == uv_pedido) a_uv = at.data;
          if (at.index == 0)         a_uv_cero = at.data;
          if (at.index > 0 && at.index != uv_pedido)
            avisos.agregar("Conjunto de UV extra ignorado (TEXCOORD_1 en adelante)", donde);
        }
        else if (at.type == cgltf_attribute_type_tangent)
          avisos.agregar("Tangentes ignoradas", donde);
        else if (at.type == cgltf_attribute_type_color)
          avisos.agregar("Colores de vertice ignorados", donde);

        else if (at.type == cgltf_attribute_type_joints)
        {
          if (at.index == 0) a_joints = at.data;
          else avisos.agregar("JOINTS_1 en adelante ignorados (solo 4 huesos por vertice)", donde);
        }
        else if (at.type == cgltf_attribute_type_weights)
        {
          if (at.index == 0) a_pesos = at.data;
          else avisos.agregar("WEIGHTS_1 en adelante ignorados (solo 4 huesos por vertice)", donde);
        }

        else
          avisos.agregar("Atributo desconocido ignorado",
                         donde + " atributo " + (at.name ? at.name : "?"));
      }

      if (prim.targets_count > 0)
        avisos.agregar("Morph targets ignorados", donde);

      if (!a_pos)
        fallar(donde, "la primitiva no tiene atributo POSITION");

      if (!a_uv) a_uv = a_uv_cero;
      if (!a_uv && info && info->tiene_textura)
        avisos.agregar("El material tiene textura pero la primitiva no tiene UV (se usa 0,0)", donde);

      // --- Validar accessors ---
      const std::size_t cantidad_vertices = a_pos->count;

      if (cantidad_vertices == 0)
      {
        avisos.agregar("Primitiva sin vertices omitida", donde);
        return vacia;
      }
      if (a_pos->type != cgltf_type_vec3)
        fallar(donde, "POSITION no es vec3");
      if (a_nor && a_nor->type != cgltf_type_vec3)
        fallar(donde, "NORMAL no es vec3");
      if (a_uv && a_uv->type != cgltf_type_vec2)
        fallar(donde, "TEXCOORD no es vec2");

      if (a_nor && a_nor->count != cantidad_vertices)
        fallar(donde, "NORMAL tiene " + a_texto(a_nor->count) + " elementos y POSITION " + a_texto(cantidad_vertices));
      if (a_uv && a_uv->count != cantidad_vertices)
        fallar(donde, "TEXCOORD tiene " + a_texto(a_uv->count) + " elementos y POSITION " + a_texto(cantidad_vertices));


      // El skin solo se usa si están los dos atributos
      if ((a_joints != nullptr) != (a_pesos != nullptr))
      {
        avisos.agregar("Primitiva con JOINTS_0 o WEIGHTS_0 pero no ambos (se ignora el skin)", donde);
        a_joints = nullptr;
        a_pesos  = nullptr;
      }
      const bool con_skin = (a_joints != nullptr);

      if (con_skin)
      {
        if (a_joints->type != cgltf_type_vec4) fallar(donde, "JOINTS_0 no es vec4");
        if (a_pesos->type  != cgltf_type_vec4) fallar(donde, "WEIGHTS_0 no es vec4");
        if (a_joints->count != cantidad_vertices || a_pesos->count != cantidad_vertices)
          fallar(donde, "JOINTS_0/WEIGHTS_0 no tienen el mismo conteo que POSITION");
      }



      // --- Leer datos ---
      std::vector<float> pos, nor, uv;
      leer_floats(a_pos, 3, "POSITION", donde, pos);
      if (a_nor) leer_floats(a_nor, 3, "NORMAL", donde, nor);
      if (a_uv)  leer_floats(a_uv, 2, "TEXCOORD", donde, uv);

      std::vector<float> joints, pesos;
      if (con_skin)
      {
        leer_floats(a_joints, 4, "JOINTS_0", donde, joints);   // cgltf entrega los índices como float
        leer_floats(a_pesos,  4, "WEIGHTS_0", donde, pesos);

        // Los pesos deben sumar 1; si no, se normalizan
        std::size_t pesos_corregidos = 0;
        for (std::size_t v = 0; v < cantidad_vertices; v++)
        {
          float* p = &pesos[v * 4];
          const float suma = p[0] + p[1] + p[2] + p[3];

          if (suma > 1e-6f && std::isfinite(suma))
          {
            if (std::fabs(suma - 1.0f) > 1e-3f)
            {
              for (int k = 0; k < 4; k++) p[k] /= suma;
              pesos_corregidos++;
            }
          }
          else
          {
            p[0] = 1.0f; p[1] = p[2] = p[3] = 0.0f;   // sin pesos: se pega al primer hueso
            pesos_corregidos++;
          }
        }
        if (pesos_corregidos > 0)
          avisos.agregar("Pesos de skinning que no sumaban 1 (se normalizaron)",
                         donde + ": " + a_texto(pesos_corregidos) + " vertices");
      }

      for (std::size_t i = 0; i < pos.size(); i++)
      {
        if (!std::isfinite(pos[i]))
          fallar(donde, "POSITION tiene un valor NaN/infinito en el vertice " + a_texto(i / 3));
      }

      // --- Índices crudos ---
      std::vector<unsigned int> crudos;
      if (prim.indices)
      {
        crudos.resize(prim.indices->count);
        for (std::size_t i = 0; i < crudos.size(); i++)
          crudos[i] = static_cast<unsigned int>(cgltf_accessor_read_index(prim.indices, i));
      }
      else
      {
        // Sin índices: los vértices se leen en orden
        crudos.resize(cantidad_vertices);
        std::iota(crudos.begin(), crudos.end(), 0u);
        avisos.agregar("Primitiva sin indices (se generaron 0..n-1)", donde);
      }

      for (std::size_t i = 0; i < crudos.size(); i++)
      {
        if (crudos[i] >= cantidad_vertices)
          fallar(donde, "el indice[" + a_texto(i) + "] vale " + a_texto(crudos[i]) +
                        " pero la primitiva solo tiene " + a_texto(cantidad_vertices) + " vertices");
      }

      // --- Convertir a lista de triángulos ---
      std::vector<unsigned int> tri;
      tri.reserve(crudos.size());

      if (prim.type == cgltf_primitive_type_triangles)
      {
        if (crudos.size() % 3 != 0)
          avisos.agregar("Cantidad de indices no multiplo de 3 (se descartan los sobrantes)", donde);
        tri.assign(crudos.begin(), crudos.begin() + (crudos.size() / 3) * 3);
      }
      else if (prim.type == cgltf_primitive_type_triangle_strip)
      {
        // Cada índice nuevo forma un triángulo con los 2 anteriores; se alterna el giro
        for (std::size_t i = 2; i < crudos.size(); i++)
        {
          const unsigned int a = crudos[i - 2], b = crudos[i - 1], c = crudos[i];
          if (a == b || b == c || a == c) continue;   // degenerado (se usa para "saltar")
          if (i % 2 == 0) { tri.push_back(a); tri.push_back(b); tri.push_back(c); }
          else            { tri.push_back(b); tri.push_back(a); tri.push_back(c); }
        }
      }
      else if (prim.type == cgltf_primitive_type_triangle_fan)
      {
        for (std::size_t i = 2; i < crudos.size(); i++)
        {
          const unsigned int a = crudos[0], b = crudos[i - 1], c = crudos[i];
          if (a == b || b == c || a == c) continue;
          tri.push_back(a); tri.push_back(b); tri.push_back(c);
        }
      }
      else
      {
        avisos.agregar("Tipo de primitiva desconocido omitido", donde);
        return vacia;
      }

      if (tri.empty())
      {
        avisos.agregar("Primitiva sin triangulos validos omitida", donde);
        return vacia;
      }

      const std::size_t floats_por_vertice = con_skin ? 16 : 8;
      // --- Construir los vértices finales [pos normal uv] ---
      std::vector<float> vertices;
      std::vector<unsigned int> indices;

      // Añade un vértice; aplica KHR_texture_transform a la UV si el material lo pide
      auto agregar_vertice = [&](unsigned int v, float nx, float ny, float nz)
      {
        vertices.push_back(pos[v * 3]);
        vertices.push_back(pos[v * 3 + 1]);
        vertices.push_back(pos[v * 3 + 2]);

        vertices.push_back(nx);
        vertices.push_back(ny);
        vertices.push_back(nz);

        float u = 0.0f, w = 0.0f;
        if (!uv.empty()) { u = uv[v * 2]; w = uv[v * 2 + 1]; }

        if (info && info->tiene_transform)
        {
          // uv' = T * R * S * uv  (orden de la especificación)
          const float c = std::cos(info->rotacion);
          const float s = std::sin(info->rotacion);
          const float su = info->escala[0] * u;
          const float sw = info->escala[1] * w;
          u = info->offset[0] + c * su + s * sw;
          w = info->offset[1] - s * su + c * sw;
        }

        vertices.push_back(u);
        vertices.push_back(w);
        if (con_skin)
        {
          for (int k = 0; k < 4; k++) vertices.push_back(joints[v * 4 + k]);
          for (int k = 0; k < 4; k++) vertices.push_back(pesos[v * 4 + k]);
        }
      };

      if (a_nor)
      {
        // Con normales: vértices compartidos tal cual vienen en el archivo
        vertices.reserve(cantidad_vertices * floats_por_vertice);
        std::size_t normales_malas = 0;

        for (unsigned int v = 0; v < cantidad_vertices; v++)
        {
          float nx = nor[v * 3], ny = nor[v * 3 + 1], nz = nor[v * 3 + 2];
          const float largo = std::sqrt(nx * nx + ny * ny + nz * nz);

          if (largo > 1e-8f && std::isfinite(largo)) { nx /= largo; ny /= largo; nz /= largo; }
          else { nx = 0.0f; ny = 1.0f; nz = 0.0f; normales_malas++; }

          agregar_vertice(v, nx, ny, nz);
        }

        if (normales_malas > 0)
          avisos.agregar("Normales nulas o invalidas reemplazadas por (0,1,0)",
                         donde + ": " + a_texto(normales_malas) + " vertices");

        indices = tri;
      }
      else
      {
        // Sin normales: la especificación manda normales planas.
        // Cada triángulo recibe sus 3 vértices propios con la normal de su cara.
        avisos.agregar("Primitiva sin normales (se generaron normales planas)", donde);

        vertices.reserve(tri.size() * floats_por_vertice);
        indices.reserve(tri.size());

        for (std::size_t t = 0; t < tri.size(); t += 3)
        {
          const unsigned int a = tri[t], b = tri[t + 1], c = tri[t + 2];

          const std::array<float, 3> e1 = { pos[b*3] - pos[a*3], pos[b*3+1] - pos[a*3+1], pos[b*3+2] - pos[a*3+2] };
          const std::array<float, 3> e2 = { pos[c*3] - pos[a*3], pos[c*3+1] - pos[a*3+1], pos[c*3+2] - pos[a*3+2] };

          std::array<float, 3> n = Mate::x_cruz(e1, e2);
          const float largo = std::sqrt(Mate::x_punto(n, n));
          if (largo > 1e-12f) n = { n[0] / largo, n[1] / largo, n[2] / largo };
          else                n = { 0.0f, 1.0f, 0.0f };   // triángulo degenerado

          for (unsigned int v : { a, b, c })
          {
            indices.push_back(static_cast<unsigned int>(vertices.size() / floats_por_vertice));
            agregar_vertice(v, n[0], n[1], n[2]);
          }
        }
      }

      // --- Subir a la GPU ---
            Malla resultado;
      try
      {
        Formulario_malla formulario;
        if (con_skin) formulario.atributos = { 3, 3, 2, 4, 4 };   // pos, normal, uv, joints, pesos
        resultado = gestor.crear_malla(vertices, indices, formulario);
      }
      catch (const std::exception& e)
      {
        fallar(donde, std::string("no se pudo crear la malla en la GPU: ") + e.what());
      }

      n_triangulos += indices.size() / 3;
      cache_mallas[&prim] = resultado;
      return resultado;
    }

    // -----------------------------------------------------------
    // TRANSFORMACIÓN de un nodo -> posición, cuaternión, escala
    // -----------------------------------------------------------
    void leer_transformacion(const cgltf_node& n, const std::string& donde,
                             Mate::Trio& pos, Mate::Cuate& rot, Mate::Trio& esc) const
    {
      if (n.has_matrix)
      {
        // La matriz glTF es column-major: elemento (fila f, columna c) = m[c*4 + f]
        const float* m = n.matrix;

        pos = { m[12], m[13], m[14] };

        // Las columnas 0,1,2 son los ejes X,Y,Z ya multiplicados por la escala
        std::array<float, 3> cx = { m[0], m[1], m[2] };
        std::array<float, 3> cy = { m[4], m[5], m[6] };
        std::array<float, 3> cz = { m[8], m[9], m[10] };

        float sx = std::sqrt(Mate::x_punto(cx, cx));
        float sy = std::sqrt(Mate::x_punto(cy, cy));
        float sz = std::sqrt(Mate::x_punto(cz, cz));

        if (sx < 1e-8f || sy < 1e-8f || sz < 1e-8f)
        {
          avisos.agregar("Nodo con matriz de escala 0 (se usa rotacion identidad)", donde);
          esc = { sx, sy, sz };
          rot = Mate::Cuate{};
          return;
        }

        // Determinante negativo = el modelo está reflejado (espejo): se pasa el signo a la escala
        if (Mate::x_punto(cx, Mate::x_cruz(cy, cz)) < 0.0f) sx = -sx;

        // Normaliza los ejes para quedarnos solo con la rotación
        const float asx = std::fabs(sx);
        cx = { cx[0] / asx, cx[1] / asx, cx[2] / asx };
        cy = { cy[0] / sy,  cy[1] / sy,  cy[2] / sy };
        cz = { cz[0] / sz,  cz[1] / sz,  cz[2] / sz };

        if (std::fabs(Mate::x_punto(cx, cy)) > 1e-3f || std::fabs(Mate::x_punto(cx, cz)) > 1e-3f ||
            std::fabs(Mate::x_punto(cy, cz)) > 1e-3f)
          avisos.agregar("Nodo con matriz con sesgo/shear (no representable en T,R,S; resultado aproximado)", donde);

        // Si hay espejo, la rotación se calcula con el eje X invertido para que quede propia
        if (sx < 0.0f) cx = { -cx[0], -cx[1], -cx[2] };

        // Matriz de rotación r[fila][columna]
        const float r00 = cx[0], r10 = cx[1], r20 = cx[2];
        const float r01 = cy[0], r11 = cy[1], r21 = cy[2];
        const float r02 = cz[0], r12 = cz[1], r22 = cz[2];

        // Matriz de rotación -> cuaternión
        const float traza = r00 + r11 + r22;
        Mate::Cuate q;
        if (traza > 0.0f)
        {
          const float s = 0.5f / std::sqrt(traza + 1.0f);
          q = { (r21 - r12) * s, (r02 - r20) * s, (r10 - r01) * s, 0.25f / s };
        }
        else if (r00 > r11 && r00 > r22)
        {
          const float s = 2.0f * std::sqrt(1.0f + r00 - r11 - r22);
          q = { 0.25f * s, (r01 + r10) / s, (r02 + r20) / s, (r21 - r12) / s };
        }
        else if (r11 > r22)
        {
          const float s = 2.0f * std::sqrt(1.0f + r11 - r00 - r22);
          q = { (r01 + r10) / s, 0.25f * s, (r12 + r21) / s, (r02 - r20) / s };
        }
        else
        {
          const float s = 2.0f * std::sqrt(1.0f + r22 - r00 - r11);
          q = { (r02 + r20) / s, (r12 + r21) / s, 0.25f * s, (r10 - r01) / s };
        }

        rot = Mate::normalizar_q(q);
        esc = { asx, sy, sz };

        // Con espejo, el signo negativo se aplica a la escala en X y se compensa en la rotación
        if (sx < 0.0f) esc.x = -asx;
        return;
      }

      // TRS directo (solo se leen los campos que el nodo declara; el resto son ceros de cgltf)
      if (n.has_translation) pos = { n.translation[0], n.translation[1], n.translation[2] };
      if (n.has_scale)       esc = { n.scale[0], n.scale[1], n.scale[2] };

      if (n.has_rotation)
      {
        const float largo = std::sqrt(n.rotation[0] * n.rotation[0] + n.rotation[1] * n.rotation[1] +
                                      n.rotation[2] * n.rotation[2] + n.rotation[3] * n.rotation[3]);
        if (largo < 1e-6f || !std::isfinite(largo))
          avisos.agregar("Nodo con cuaternion nulo o invalido (se usa rotacion identidad)", donde);
        else
          rot = Mate::normalizar_q({ n.rotation[0], n.rotation[1], n.rotation[2], n.rotation[3] });
      }

      if (n.has_scale && (esc.x == 0.0f || esc.y == 0.0f || esc.z == 0.0f))
        avisos.agregar("Nodo con escala 0 en algun eje (queda invisible o aplastado)", donde);
    }

    // -----------------------------------------------------------
    // NODOS: crea el nodo y baja recursivamente por sus hijos
    // -----------------------------------------------------------
    void crear_nodo(const cgltf_node* nodo, Nodo padre, int profundidad)
    {
      const std::size_t indice = cgltf_node_index(datos, nodo);
      const std::string donde = "node[" + a_texto(indice) + "] " + nombre_de(nodo->name);

      if (profundidad > MAX_PROFUNDIDAD_NODOS)
        fallar(donde, "jerarquia demasiado profunda (> " + a_texto(MAX_PROFUNDIDAD_NODOS) + " niveles)");
      if (visitado[indice])
        fallar(donde, "el nodo aparece mas de una vez en la jerarquia (ciclo o varios padres)");
      visitado[indice] = true;

      if (nodo->camera) avisos.agregar("Camara del modelo ignorada", donde);
      if (nodo->light)  avisos.agregar("Luz del modelo ignorada", donde);

      // Transformación local
      Mate::Trio pos;
      Mate::Cuate rot;
      Mate::Trio esc = { 1.0f, 1.0f, 1.0f };
      leer_transformacion(*nodo, donde, pos, rot, esc);

      // El nodo nace con su transformación (el padre ya existe: id menor que el hijo)
      const Nodo este = escena.crear_nodo(padre);
      escena.posicionar(este, pos);
      escena.orientar(este, rot);
      escena.escalar(este, esc);
      n_modelos++;

      nodos_modelo[indice] = este;

      const cgltf_mesh* malla = nodo->mesh;

      const bool tiene_skin = (nodo->skin != nullptr);
      const std::size_t indice_skin = tiene_skin ? cgltf_skin_index(datos, nodo->skin) : 0;

      if (malla && malla->primitives_count == 0)
        avisos.agregar("Malla sin primitivas", donde + " mesh " + nombre_de(malla->name));

      // Una sola primitiva: vive en el propio nodo
      if (malla && malla->primitives_count == 1)
      {
        const cgltf_primitive& prim = malla->primitives[0];
        const std::string donde_prim = donde + " > mesh[" + a_texto(cgltf_mesh_index(datos, malla)) + "] " +
                                       nombre_de(malla->name) + " primitiva[0]";

        const Malla id_malla = obtener_malla(prim, donde_prim);
        if (id_malla.valido())
        {
          const InfoMaterial* info = info_de(prim);
          const Material material = info ? info->id : Material{};
          if (tiene_skin) dibujos_con_skin.push_back({ este, id_malla, material, indice_skin });
          else            escena.agregar_malla(este, id_malla, material);
          n_partes++;
        }
      }

      // Varias primitivas: cada una es un nodo hijo (sin transformación propia)
      if (malla && malla->primitives_count > 1)
      {
        for (std::size_t p = 0; p < malla->primitives_count; p++)
        {
          const cgltf_primitive& prim = malla->primitives[p];
          const std::string donde_prim = donde + " > mesh[" + a_texto(cgltf_mesh_index(datos, malla)) + "] " +
                                         nombre_de(malla->name) + " primitiva[" + a_texto(p) + "]";

          const Malla id_malla = obtener_malla(prim, donde_prim);
          if (!id_malla.valido()) continue;

          const InfoMaterial* info = info_de(prim);
          const Nodo hijo = escena.crear_nodo(este);

          const Material material = info ? info->id : Material{};
          if (tiene_skin) dibujos_con_skin.push_back({ hijo, id_malla, material, indice_skin });
          else            escena.agregar_malla(hijo, id_malla, material);
          n_modelos++;
          n_partes++;
        }
      }

      for (std::size_t h = 0; h < nodo->children_count; h++)
        crear_nodo(nodo->children[h], este, profundidad + 1);
    }

    // -----------------------------------------------------------
    // ANIMACIONES: cada cgltf_animation = un Clip_animacion en el Gestor.
    // Se llama después de crear los nodos: necesita 'nodos_modelo' completo.
    // El clip i del archivo queda en animaciones_creadas[i], aunque esté vacío.
    // -----------------------------------------------------------
    void crear_animaciones()
    {
      animaciones_creadas.clear();

      for (std::size_t i = 0; i < datos->animations_count; i++)
      {
        const cgltf_animation& anim = datos->animations[i];
        const std::string donde = "animation[" + a_texto(i) + "] " + nombre_de(anim.name);

        Clip_animacion clip;
        if (anim.name) clip.nombre = anim.name;

        for (std::size_t c = 0; c < anim.channels_count; c++)
        {
          const cgltf_animation_channel& canal_gltf = anim.channels[c];
          const std::string donde_canal = donde + " > channel[" + a_texto(c) + "]";

          if (!canal_gltf.target_node || !canal_gltf.sampler)
          {
            avisos.agregar("Canal de animacion sin nodo o sin sampler (omitido)", donde_canal);
            continue;
          }

          // Propiedad
          Propiedad_canal propiedad;
          switch (canal_gltf.target_path)
          {
            case cgltf_animation_path_type_translation: propiedad = Propiedad_canal::TRASLACION; break;
            case cgltf_animation_path_type_rotation:    propiedad = Propiedad_canal::ROTACION;   break;
            case cgltf_animation_path_type_scale:       propiedad = Propiedad_canal::ESCALA;     break;
            default:
              avisos.agregar("Canal de animacion omitido (solo traslacion, rotacion y escala; los morph weights no)",
                             donde_canal);
              continue;
          }

          // Nodo destino
          const std::size_t indice_nodo = cgltf_node_index(datos, canal_gltf.target_node);
          if (!nodos_modelo[indice_nodo].valido())
          {
            avisos.agregar("Canal de animacion apunta a un nodo que no se importo (omitido)", donde_canal);
            continue;
          }

          // Interpolación
          Interpolacion modo;
          switch (canal_gltf.sampler->interpolation)
          {
            case cgltf_interpolation_type_step:
              modo = Interpolacion::ESCALON;
              break;
            case cgltf_interpolation_type_cubic_spline:
              modo = Interpolacion::SPLINE_CUBICA;
              break;
            default:
              modo = Interpolacion::LINEAL;
              break;
          }

          const cgltf_accessor* entrada = canal_gltf.sampler->input;    // tiempos
          const cgltf_accessor* salida  = canal_gltf.sampler->output;   // valores

          const std::size_t componentes  = (propiedad == Propiedad_canal::ROTACION) ? 4 : 3;
          const std::size_t por_keyframe = (modo == Interpolacion::SPLINE_CUBICA) ? 3 : 1;

          if (entrada->count == 0)
          {
            avisos.agregar("Canal de animacion sin keyframes (omitido)", donde_canal);
            continue;
          }
          if (salida->count != entrada->count * por_keyframe)
            fallar(donde_canal, "el sampler tiene " + a_texto(entrada->count) + " tiempos pero " +
                                a_texto(salida->count) + " valores (se esperaban " +
                                a_texto(entrada->count * por_keyframe) + ")");

          Canal_animacion canal;
          canal.nodo_local = static_cast<std::uint32_t>(indice_nodo);
          canal.propiedad  = propiedad;
          canal.modo       = modo;

          leer_floats(entrada, 1, "tiempos de animacion", donde_canal, canal.tiempos);
          leer_floats(salida, componentes, "valores de animacion", donde_canal, canal.valores);

          for (std::size_t k = 0; k < canal.tiempos.size(); k++)
          {
            if (!std::isfinite(canal.tiempos[k]))
              fallar(donde_canal, "el tiempo del keyframe " + a_texto(k) + " es NaN/infinito");
            if (k > 0 && canal.tiempos[k] < canal.tiempos[k - 1])
              fallar(donde_canal, "los tiempos no son ascendentes en el keyframe " + a_texto(k));
          }

          if (canal.tiempos.back() > clip.duracion) clip.duracion = canal.tiempos.back();

          clip.canales.push_back(std::move(canal));
        }

        if (clip.canales.empty())
          avisos.agregar("Animacion sin canales utilizables", donde);

        animaciones_creadas.push_back(gestor.crear_animacion(std::move(clip)));
      }
    }

        // -----------------------------------------------------------
    // ESQUELETOS: cada cgltf_skin = un Datos_esqueleto en el Gestor.
    // Se llama después de crear los nodos (necesita 'nodos_modelo').
    // El skin i del archivo queda en esqueletos_creados[i].
    // -----------------------------------------------------------
    void crear_esqueletos()
    {
      esqueletos_creados.clear();

      for (std::size_t i = 0; i < datos->skins_count; i++)
      {
        const cgltf_skin& skin = datos->skins[i];
        const std::string donde = "skin[" + a_texto(i) + "] " + nombre_de(skin.name);

        Datos_esqueleto esqueleto;

        if (skin.joints_count == 0)
          avisos.agregar("Skin sin huesos", donde);

        if (skin.joints_count > MAX_HUESOS)
          avisos.agregar("Skin con mas huesos que MAX_HUESOS (se dibuja sin skinning)",
                         donde + ": " + a_texto(skin.joints_count) + " huesos");

        // Huesos, en el orden de skin.joints
        esqueleto.huesos.reserve(skin.joints_count);
        for (std::size_t j = 0; j < skin.joints_count; j++)
        {
          const std::size_t indice_nodo = cgltf_node_index(datos, skin.joints[j]);

          esqueleto.huesos.push_back(static_cast<std::uint32_t>(indice_nodo));
        }

        // Inverse bind matrices
        if (skin.inverse_bind_matrices)
        {
          const cgltf_accessor* acc = skin.inverse_bind_matrices;

          if (acc->type != cgltf_type_mat4)
            fallar(donde, "inverseBindMatrices no es mat4");
          if (acc->count != skin.joints_count)
            fallar(donde, "hay " + a_texto(skin.joints_count) + " huesos pero " +
                          a_texto(acc->count) + " inverse bind matrices");

          std::vector<float> planas;
          leer_floats(acc, 16, "inverseBindMatrices", donde, planas);

          for (std::size_t k = 0; k < skin.joints_count; k++)
          {
            // glTF es column-major: elemento (fila f, columna c) = m[c*4 + f]
            const float* m = &planas[k * 16];
            std::array<std::array<float, 4>, 4> ibm;
            for (int f = 0; f < 4; f++)
              for (int c = 0; c < 4; c++)
                ibm[f][c] = m[c * 4 + f];

            esqueleto.ibm.push_back(ibm);
          }
        }
        else
        {
          // La spec dice que, si faltan, son identidades
          esqueleto.ibm.assign(skin.joints_count, Mate::matriz_identidad);
        }

        esqueletos_creados.push_back(gestor.crear_esqueleto(std::move(esqueleto)));
      }
    }

    // -----------------------------------------------------------
    // SKINS: registra las mallas con esqueleto. Va al final, cuando
    // 'nodos_modelo' está completo. Una fila de Tabla_skin por cada
    // skin glTF usado (las mallas que comparten skin comparten fila).
    // -----------------------------------------------------------
    void registrar_skins()
    {
      std::vector<Piel> piel_de_skin(esqueletos_creados.size());   // Piel{} nace inválida

      for (const Dibujo_pendiente& d : dibujos_con_skin)
      {
        if (!piel_de_skin[d.skin].valido())
          piel_de_skin[d.skin] = escena.crear_piel(esqueletos_creados[d.skin], nodos_modelo);

        escena.agregar_malla(d.nodo, d.malla, d.material, piel_de_skin[d.skin]);
      }
    }

    // -----------------------------------------------------------
    // Punto de entrada del trabajo
    // -----------------------------------------------------------
    Nodo ejecutar(Nodo padre)
    {
      if (datos->meshes_count == 0) avisos.agregar("El archivo no contiene mallas", ruta);
      if (datos->nodes_count == 0)  avisos.agregar("El archivo no contiene nodos", ruta);

      crear_materiales();
      crear_esqueletos();

      // Escena a importar: la que marca el archivo, o la primera
      const cgltf_scene* escena_gltf = datos->scene;
      if (!escena_gltf && datos->scenes_count > 0) escena_gltf = &datos->scenes[0];
      if (datos->scenes_count > 1)
        avisos.agregar("El archivo tiene varias escenas (solo se importa una)",
                       "se importa la escena " + nombre_de(escena_gltf ? escena_gltf->name : nullptr) +
                       " de " + a_texto(datos->scenes_count));

      // Nodo raíz vacío: el "manubrio" de todo el objeto importado
      const Nodo raiz = escena.crear_nodo(padre);
      n_modelos++;

      visitado.assign(datos->nodes_count, false);
      nodos_modelo.assign(datos->nodes_count, Nodo{});

      if (escena_gltf)
      {
        for (std::size_t i = 0; i < escena_gltf->nodes_count; i++)
          crear_nodo(escena_gltf->nodes[i], raiz, 0);
      }
      else
      {
        // Sin escenas declaradas: se toman todos los nodos sin padre
        avisos.agregar("El archivo no declara escenas (se importan los nodos sin padre)", ruta);
        for (std::size_t i = 0; i < datos->nodes_count; i++)
        {
          if (!datos->nodes[i].parent) crear_nodo(&datos->nodes[i], raiz, 0);
        }
      }

      crear_animaciones();
      registrar_skins();

      if (n_partes == 0)
        avisos.agregar("No se creo ninguna parte dibujable", ruta);

      return raiz;
    }
  };

  // Extensiones obligatorias sin las cuales la geometría saldría mal o vacía
  bool extension_fatal(const std::string& ext)
  {
    return ext == "KHR_draco_mesh_compression" || ext == "EXT_meshopt_compression" ||
           ext == "KHR_texture_basisu";
  }

  // Extensiones que el importador sí entiende
  bool extension_soportada(const std::string& ext)
  {
    return ext == "KHR_mesh_quantization" || ext == "KHR_texture_transform" ||
       ext == "KHR_materials_emissive_strength";
  }
}

// ===============================================================
// API pública
// ===============================================================
Modelo_importado Importador::cargar_gltf_completo(const std::string& ruta_original, Gestor& gestor, Escena& escena, Nodo padre)
{
  const std::string ruta = normalizar_ruta(ruta_original);
  const std::string prefijo = "[Importador] '" + ruta + "': ";

  Avisos avisos;
  DatosArchivo datos_archivo;

  // 1. Leer el archivo principal (.gltf o .glb) a memoria, a través de Archivo
  std::vector<unsigned char> bytes;
  try
  {
    bytes = Archivo::leer_binario(ruta);
  }
  catch (const std::exception& e)
  {
    throw std::runtime_error(prefijo + "no se pudo leer el archivo principal: " + e.what());
  }
  if (bytes.empty())
    throw std::runtime_error(prefijo + "el archivo esta vacio");

  // 2. Parsear desde memoria. cgltf detecta solo si es .gltf (JSON) o .glb (binario).
  //    OJO: en un .glb, data->bin apunta DENTRO de 'bytes', que debe seguir vivo
  //    mientras se use 'datos'.
  cgltf_options opciones = {};
  opciones.file.read = leer_archivo_cgltf;       // los .bin externos también pasan por Archivo
  opciones.file.release = liberar_archivo_cgltf;
  opciones.file.user_data = &datos_archivo;

  cgltf_data* crudo = nullptr;
  cgltf_result resultado = cgltf_parse(&opciones, bytes.data(), bytes.size(), &crudo);
  if (resultado != cgltf_result_success)
    throw std::runtime_error(prefijo + "fallo el parseo: " + texto_resultado(resultado));

  std::unique_ptr<cgltf_data, decltype(&cgltf_free)> datos(crudo, cgltf_free);

  try
  {
    // 3. Información general y extensiones
    std::cout << "[Importador] '" << ruta << "': "
              << (datos->file_type == cgltf_file_type_glb ? "GLB" : "glTF")
              << ", generador: " << (datos->asset.generator ? datos->asset.generator : "desconocido")
              << ", " << datos->meshes_count << " mallas, "
              << datos->materials_count << " materiales, "
              << datos->nodes_count << " nodos\n";

    if (datos->asset.version && datos->asset.version[0] != '2')
      throw std::runtime_error(prefijo + "version glTF '" + datos->asset.version + "' no soportada (solo 2.x)");

    for (std::size_t i = 0; i < datos->extensions_required_count; i++)
    {
      const std::string ext = datos->extensions_required[i];

      if (extension_fatal(ext))
        throw std::runtime_error(prefijo + "el modelo REQUIERE la extension '" + ext +
                                 "', que no esta soportada. Re-exportalo sin esa compresion.");

      if (!extension_soportada(ext))
        avisos.agregar("Extension OBLIGATORIA no soportada (el resultado puede verse mal)", ext);
    }

    for (std::size_t i = 0; i < datos->extensions_used_count; i++)
    {
      const std::string ext = datos->extensions_used[i];
      if (!extension_soportada(ext))
        avisos.agregar("Extension usada e ignorada", ext);
    }

    // 4. Cargar buffers (.bin externos, data URIs o el bloque binario del .glb)
    resultado = cgltf_load_buffers(&opciones, datos.get(), ruta.c_str());
    if (resultado != cgltf_result_success)
    {
      std::string detalle = prefijo + "fallo la carga de buffers: " + texto_resultado(resultado);
      if (!datos_archivo.ultimo_error.empty())
        detalle += "\n  causa: " + datos_archivo.ultimo_error;

      for (std::size_t i = 0; i < datos->buffers_count; i++)
      {
        const cgltf_buffer& b = datos->buffers[i];
        if (!b.data)
          detalle += "\n  buffer[" + a_texto(i) + "] sin cargar: uri='" + (b.uri ? b.uri : "<ninguna: bloque binario del GLB>") +
                     "', tamano declarado " + a_texto(b.size) + " bytes";
      }
      throw std::runtime_error(detalle);
    }

    for (std::size_t i = 0; i < datos->buffers_count; i++)
    {
      if (!datos->buffers[i].data)
        throw std::runtime_error(prefijo + "buffer[" + a_texto(i) + "] quedo sin datos tras la carga");
    }

    // 5. Validar la estructura (accessors dentro de rango, índices coherentes, etc.)
    resultado = cgltf_validate(datos.get());
    if (resultado != cgltf_result_success)
      throw std::runtime_error(prefijo + "el modelo no pasa la validacion glTF: " + texto_resultado(resultado) +
                               " (accessor/bufferView fuera de rango o referencia rota)");

    // 6. Crear materiales, mallas, nodos y animaciones
    Trabajo trabajo(datos.get(), gestor, escena, avisos, ruta);
    const Nodo raiz = trabajo.ejecutar(padre);

    avisos.imprimir_resumen(ruta);
    std::cout << "[Importador] '" << ruta << "': OK -> "
              << trabajo.n_modelos << " modelos, "
              << trabajo.n_partes << " partes dibujables, "
              << trabajo.n_triangulos << " triangulos, "
              << trabajo.n_texturas << " texturas\n";

    Modelo_importado importado;
    importado.raiz        = raiz;
    importado.nodos       = std::move(trabajo.nodos_modelo);
    importado.animaciones = std::move(trabajo.animaciones_creadas);
    importado.esqueletos  = std::move(trabajo.esqueletos_creados);
    return importado;
  }
  catch (const std::exception& e)
  {
    // Siempre se imprime el resumen, incluso si el import falla, para tener todo el contexto
    avisos.imprimir_resumen(ruta);

    const std::string mensaje = e.what();
    if (mensaje.rfind("[Importador]", 0) == 0) throw;   // ya trae contexto
    throw std::runtime_error(prefijo + mensaje);
  }
}

// Envoltura de siempre: solo devuelve la raíz
Nodo Importador::cargar_gltf(const std::string& ruta, Gestor& gestor, Escena& escena, Nodo padre)
{
  return cargar_gltf_completo(ruta, gestor, escena, padre).raiz;
}

Modelo_importado Importador::clonar_modelo(const Modelo_importado& origen, Escena& escena, Nodo padre)
{
  Mapa_nodos mapa;

  Modelo_importado copia;
  copia.raiz        = escena.clonar(origen.raiz, padre, mapa);
  copia.animaciones = origen.animaciones;   // datos compartidos
  copia.esqueletos  = origen.esqueletos;    // datos compartidos

  // nodo glTF i -> nodo de la copia (inválido si ese nodo no se importó)
  copia.nodos.reserve(origen.nodos.size());
  for (const Nodo& m : origen.nodos)
  {
    auto it = mapa.find(m.valor);
    copia.nodos.push_back(it != mapa.end() ? Nodo{ it->second } : Nodo{});
  }

  return copia;
}