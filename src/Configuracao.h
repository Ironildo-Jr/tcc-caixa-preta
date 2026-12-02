#ifndef CONFIGURACAO_H
#define CONFIGURACAO_H

#include <stdint.h>

namespace Configuracao
{
  static const char *WIFI_LOG_SSID = "CaixaPreta-ESP32";
  static const char *WIFI_LOG_SENHA = "caixapretatcc";

  static const uint32_t INTERVALO_AMOSTRAGEM_MS = 100;
  static const uint32_t INTERVALO_FLUSH_SD_MS = 1000;
  static const uint32_t JANELA_POS_SINISTRO_MS = 5000;
  static const uint32_t GPS_IDADE_MAXIMA_MS = 5000;
  static const int AMOSTRAS_PRE_SINISTRO = 100;

  static const float LIMITE_ANGULO_QUEDA_ALERTA = 45.0f;
  static const float LIMITE_ANGULO_QUEDA_CONFIRMAR = 65.0f;
  static const float LIMITE_ANGULO_RECUPERAR = 25.0f;
  static const float LIMITE_IMPACTO_G = 2.5f;
  static const float LIMITE_GIRO_PARADO = 0.7f;
  static const uint32_t TEMPO_CONFIRMAR_QUEDA_MS = 3000;
  static const uint32_t TEMPO_CONFIRMAR_MAXIMO_MS = 6000;
  static const uint32_t TEMPO_RECUPERACAO_MS = 800;
}

#endif
