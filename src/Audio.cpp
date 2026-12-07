#include <Audio.h>

#include <Archivo.h>

#include <stdexcept>

void Motor_audio::al_pedir_audio(ma_device* dispositivo, void* salida, const void*, ma_uint32 cuadros)
{
  Motor_audio* yo = static_cast<Motor_audio*>(dispositivo->pUserData);

  if (!yo->m_decodificador_listo)
  {
    ma_silence_pcm_frames(salida, cuadros, dispositivo->playback.format, dispositivo->playback.channels);
    return;
  }

  ma_uint64 leidos = 0;
  ma_decoder_read_pcm_frames(&yo->m_decodificador, salida, cuadros, &leidos);

  // Si el archivo terminó, el resto del bloque se rellena con silencio
  if (leidos < cuadros)
  {
    const ma_uint32 bytes_por_cuadro = ma_get_bytes_per_frame(dispositivo->playback.format, dispositivo->playback.channels);
    ma_silence_pcm_frames(static_cast<unsigned char*>(salida) + leidos * bytes_por_cuadro,
                          cuadros - leidos, dispositivo->playback.format, dispositivo->playback.channels);
  }
}

Motor_audio::Motor_audio()
{
  ma_device_config config = ma_device_config_init(ma_device_type_playback);
  config.playback.format   = ma_format_f32;
  config.playback.channels = 2;
  config.sampleRate        = 48000;
  config.dataCallback      = al_pedir_audio;
  config.pUserData         = this;

  if (ma_device_init(nullptr, &config, &m_dispositivo) != MA_SUCCESS)
    throw std::runtime_error("Audio: no se pudo abrir el dispositivo de salida");
  m_dispositivo_listo = true;

  if (ma_device_start(&m_dispositivo) != MA_SUCCESS)
  {
    ma_device_uninit(&m_dispositivo);
    m_dispositivo_listo = false;
    throw std::runtime_error("Audio: no se pudo iniciar el dispositivo de salida");
  }
}

Motor_audio::~Motor_audio()
{
  // Primero el dispositivo (el hilo de audio deja de leer) y después el decodificador
  if (m_dispositivo_listo) ma_device_uninit(&m_dispositivo);
  if (m_decodificador_listo) ma_decoder_uninit(&m_decodificador);
}

void Motor_audio::reproducir_archivo(const std::string& ruta)
{
  // Provisional: se detiene el dispositivo para no cambiar el decodificador mientras el hilo de audio lo lee
  ma_device_stop(&m_dispositivo);

  if (m_decodificador_listo)
  {
    ma_decoder_uninit(&m_decodificador);
    m_decodificador_listo = false;
  }

  m_bytes = Archivo::leer_binario(ruta);

  // El decodificador convierte todo al formato del dispositivo: f32, 2 canales, 48 kHz
  ma_decoder_config config = ma_decoder_config_init(ma_format_f32, 2, 48000);
  if (ma_decoder_init_memory(m_bytes.data(), m_bytes.size(), &config, &m_decodificador) != MA_SUCCESS)
    throw std::runtime_error("Audio: no se pudo decodificar '" + ruta + "'");
  m_decodificador_listo = true;

  ma_device_start(&m_dispositivo);
}