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
  void ajustarParaHoraDaCompilacao()
  {
    rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
  }
};

#endif