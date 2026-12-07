#pragma once

#include <lib/miniaudio.h>

#include <string>
#include <vector>

// Dueño del dispositivo de audio.
class Motor_audio
{
  public:
    // Abre el dispositivo de salida. Lanza std::runtime_error si falla.
    Motor_audio();
    ~Motor_audio();

    // Prohibido copiar y mover: el dispositivo guarda un puntero a este objeto.
    Motor_audio(const Motor_audio&) = delete;
    Motor_audio& operator=(const Motor_audio&) = delete;
    Motor_audio(Motor_audio&&) = delete;
    Motor_audio& operator=(Motor_audio&&) = delete;

    // PROVISIONAL (paso 2): carga un archivo y lo reproduce una vez.
    // Se reemplazará por Sonido y Voz en el paso 3.
    void reproducir_archivo(const std::string& ruta);

  private:
    // Corre en el HILO DE AUDIO: no reservar memoria ni usar nada del motor aquí.
    static void al_pedir_audio(ma_device* dispositivo, void* salida, const void* entrada, ma_uint32 cuadros);

    ma_device  m_dispositivo = {};
    bool       m_dispositivo_listo = false;

    std::vector<unsigned char> m_bytes;   // deben seguir vivos mientras el decodificador los use
    ma_decoder m_decodificador = {};
    bool       m_decodificador_listo = false;
};