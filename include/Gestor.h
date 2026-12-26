#pragma once

#include <string>
#include <vector>

#include "Id.h"
#include "Datos_material.h"
#include "Textura_openGL.h"
#include <Malla_openGL.h>
#include "Animacion.h"
#include "Datos_fuente.h"

struct Geometria
{
  std::vector<float> vertices;
  std::vector<unsigned int> indices;
  Formulario_malla formulario;
};

class Gestor
{
public:
    Gestor(); 

    Gestor(const Gestor&) = delete;
    Gestor& operator=(const Gestor&) = delete;

    Textura crear_textura(const std::string& ruta, const Formulario_textura& opciones = {});
    Textura crear_textura(const std::vector<unsigned char>& bytes_imagen, const Formulario_textura& opciones = {});
    
    Malla crear_malla(const std::vector<float>& vertices, const std::vector<unsigned int>& indices,
                  const Formulario_malla& formulario = {});

    void actualizar_malla(Malla id, const std::vector<float>& v, const std::vector<unsigned int>& i);

    Material crear_material(Datos_material material = Datos_material());

    // Registra un clip de animación y devuelve su id.
    Animacion crear_animacion(Clip_animacion clip);

    // Registra un esqueleto (huesos + inverse bind matrices) y devuelve su id.
    Esqueleto crear_esqueleto(Datos_esqueleto esqueleto);

    const Datos_material& obt_material(Material id) const;
    const Textura_openGL& obt_textura(Textura id) const;
    const Malla_openGL& obt_malla(Malla id) const;

    // Lanza std::runtime_error si el id no es válido.
    const Clip_animacion& obt_animacion(Animacion id) const;

    // Lanza std::runtime_error si el id no es válido.
    const Datos_esqueleto& obt_esqueleto(Esqueleto id) const;

    Fuente crear_fuente(const std::string& ruta_json, const std::string& ruta_png);
    const Datos_fuente& obt_fuente(Fuente id) const;

    const Geometria& obt_geometria(Malla id) const { return m_geometrias.at(id.valor); }
    

private:
    std::vector<Textura_openGL> m_texturas;
    std::vector<Malla_openGL> m_mallas;
    std::vector<Datos_material> m_materiales;
    std::vector<Clip_animacion> m_animaciones;
    std::vector<Datos_esqueleto> m_esqueletos;
    std::vector<Datos_fuente> m_fuentes;

    std::vector<Geometria> m_geometrias;

};