#pragma once

#include <string>
#include <vector>

#include "Id.h"
#include "Datos_material.h"
#include "Textura_openGL.h"
#include <Malla_openGL.h>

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

    const Datos_material& obtener_material(Material id) const;
    const Textura_openGL& obtener_textura(Textura id) const;
    const Malla_openGL& obtener_malla(Malla id) const;

private:
    std::vector<Textura_openGL> m_texturas;
    std::vector<Malla_openGL> m_mallas;
    std::vector<Datos_material> m_materiales;
};