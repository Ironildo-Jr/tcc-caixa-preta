#ifndef SENSOR_GPS_H
#define SENSOR_GPS_H

#include <Arduino.h>
#include <TinyGPS++.h>
#include "Configuracao.h"
#include "DadosTelemetria.h"

class SensorGPS
{
private:
  TinyGPSPlus gps;
  HardwareSerial serialGPS;

public:
  SensorGPS() : serialGPS(2) {} // Utiliza a HardwareSerial 2 (UART2)

  bool iniciar(uint8_t pinoRX = 16, uint8_t pinoTX = 17, uint32_t baudRate = 9600)
  {
    serialGPS.begin(baudRate, SERIAL_8N1, pinoRX, pinoTX);
    return true;
  }

  // Deve ser chamada constantemente para alimentar a biblioteca
  void processar()
  {
    while (serialGPS.available() > 0)
    {
      gps.encode(serialGPS.read());
    }
  }

  void atualizarDados(DadosTelemetria &d)
  {
    processar();

    const bool localizacaoAtual = gps.location.isValid() &&
                                  gps.location.age() <= Configuracao::GPS_IDADE_MAXIMA_MS;
    Serial.print("GPS valido: ");
    Serial.print(gps.location.isValid());
    Serial.print(" Idade: ");
    Serial.println(gps.location.age());
    if (localizacaoAtual)
    {
      d.latitude = gps.location.lat();
      d.longitude = gps.location.lng();
      d.gpsValido = true;
    }
    else
    {
      d.latitude = 0.0;
      d.longitude = 0.0;
      d.gpsValido = false;
    }

    if (gps.speed.isValid() && gps.speed.age() <= Configuracao::GPS_IDADE_MAXIMA_MS)
    {
      d.velocidadeKmh = gps.speed.kmph();
    }
    else
    {
      d.velocidadeKmh = 0.0;
    }
  }
};

#endif