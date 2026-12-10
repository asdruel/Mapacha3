#pragma once

#include <array>
#include <string>
#include <unordered_map>

class Shader_openGL
{
public:
    unsigned int ID = 0;   // 0 = shader vacío / inválido
    std::string ruta = "-No se asignó ruta-";

    // Lee el archivo (con '#shader vertex' y '#shader fragment'), compila y enlaza.
    // Lanza std::runtime_error si algo falla.
    explicit Shader_openGL(const std::string& ruta_archivo);
    ~Shader_openGL();

    // Prohibido copiar: dos objetos no pueden ser dueños del mismo programa.
    Shader_openGL(const Shader_openGL&) = delete;
    Shader_openGL& operator=(const Shader_openGL&) = delete;

    // Permitido mover: se transfiere la propiedad.
    Shader_openGL(Shader_openGL&& otro) noexcept;
    Shader_openGL& operator=(Shader_openGL&& otro) noexcept;

    // Activar el shader (hay que hacerlo antes de enviar uniforms)
    void activar() const;

    void enviar_m4(const std::string& nombre, const std::array<std::array<float, 4>, 4>& matriz) const;
    void enviar_m3(const std::string& nombre, const std::array<std::array<float, 3>, 3>& matriz) const;

    // Envía un arreglo de 'cantidad' matrices 4x4 consecutivas (uniform mat4 nombre[N])
    void enviar_m4_arreglo(const std::string& nombre, const std::array<std::array<float, 4>, 4>* matrices,
                           std::size_t cantidad) const;
                           
    void enviar_v4(const std::string& nombre, const std::array<float, 4>& valor) const;
    void enviar_v3(const std::string& nombre, const std::array<float, 3>& valor) const;
    void enviar_float(const std::string& nombre, float valor) const;
    void enviar_int(const std::string& nombre, int valor) const;
    void enviar_m3_arreglo(const std::string& nombre, 
                             const std::array<std::array<float, 3>, 3>* matrices, std::size_t cantidad) const;
private:
    void liberar();
    int  ubicacion(const std::string& nombre) const;

    // Caché nombre -> ubicación del uniform. Es mutable porque cachear
    // no cambia el estado "visible" del shader (los enviar_* son const).
    mutable std::unordered_map<std::string, int> m_ubicaciones;
};