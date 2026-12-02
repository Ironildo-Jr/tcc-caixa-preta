#ifndef SENSOR_RTC_H
#define SENSOR_RTC_H

#include <RTClib.h>
#include <Arduino.h>
#include <sys/time.h>
#include "DadosTelemetria.h"

class SensorRTC
{
private:
  RTC_DS3231 rtc;

public:
  bool iniciar()
  {
    return rtc.begin();
  }

  bool sincronizarRelogioSistema()
  {
    const DateTime agora = rtc.now();
    timeval instante;
    instante.tv_sec = static_cast<time_t>(agora.unixtime());
    instante.tv_usec = 0;
    return settimeofday(&instante, nullptr) == 0;
  }

  void atualizarDados(DadosTelemetria &d)
  {
    DateTime agora = rtc.now();

    snprintf(
        d.dataHora,
        sizeof(d.dataHora),
        "%04d-%02d-%02d %02d:%02d:%02d",
        agora.year(), agora.month(), agora.day(),
        agora.hour(), agora.minute(), agora.second());

    d.milissegundos = millis();
  }
  bool ajustarHora(int ano, int mes, int dia, int hora, int minuto, int segundo)
  {
    if (ano < 2000 || ano > 2099 ||
        mes < 1 || mes > 12 ||
        dia < 1 || dia > 31 ||
        hora < 0 || hora > 23 ||
        minuto < 0 || minuto > 59 ||
        segundo < 0 || segundo > 59)
      return false;

    const DateTime dataHora(
        static_cast<uint16_t>(ano),
        static_cast<uint8_t>(mes),
        static_cast<uint8_t>(dia),
        static_cast<uint8_t>(hora),
        static_cast<uint8_t>(minuto),
        static_cast<uint8_t>(segundo));
    if (!dataHora.isValid())
      return false;

    rtc.adjust(dataHora);
    return sincronizarRelogioSistema();
  }
};

#endif