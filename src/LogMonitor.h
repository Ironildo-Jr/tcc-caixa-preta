#ifndef LOG_MONITOR_H
#define LOG_MONITOR_H

#include "Arduino.h"
#include "DadosTelemetria.h"

class LogMonitor
{
private:
  const char *NOME_ARQUIVO = "/CAIXA.CSV";

public:
  void imprimirCabecalhoCSV()
  {
    Serial.println("Data_Hora,Milissegundos,Acel_X,Acel_Y,Acel_Z,Gyro_X,Gyro_Y,Gyro_Z,G_Total,Giro_Total,Angulo_Lateral,Angulo_Frontal,Movimento_Frontal,Lateral,Frontal,Latitude,Longitude,Velocidade_KMH,GPS_Valido,Estado");
  }

  void imprimirLinhaCSV(DadosTelemetria d, const char *estado)
  {
    Serial.print(d.dataHora);
    Serial.print(",");
    Serial.print(d.milissegundos);
    Serial.print(",");
    Serial.print(d.ax);
    Serial.print(",");
    Serial.print(d.ay);
    Serial.print(",");
    Serial.print(d.az);
    Serial.print(",");
    Serial.print(d.gx);
    Serial.print(",");
    Serial.print(d.gy);
    Serial.print(",");
    Serial.print(d.gz);
    Serial.print(",");
    Serial.print(d.gTotal);
    Serial.print(",");
    Serial.print(d.giroTotal);
    Serial.print(",");
    Serial.print(d.anguloLateral);
    Serial.print(",");
    Serial.print(d.anguloFrontal);
    Serial.print(",");
    Serial.print(d.movimentoFrontal);
    Serial.print(",");
    Serial.print(d.lateralTexto);
    Serial.print(",");
    Serial.print(d.frontalTexto);
    Serial.print(",");
    Serial.print(d.latitude, 6);
    Serial.print(",");
    Serial.print(d.longitude, 6);
    Serial.print(",");
    Serial.print(d.velocidadeKmh, 1);
    Serial.print(",");
    Serial.print(d.gpsValido ? "SIM" : "NAO");
    Serial.print(",");
    Serial.println(estado);
  }
  void imprimirBuffer(BufferCircular buffer){
    Serial.println("--- BUFFER DO SINISTRO ---");
    for (int i = 0; i < buffer.getTamanho(); i++)
    {
      logMonitor.imprimirLinhaCSV(buffer.obterAmostra(i), textoEstado(ACIDENTE_CONFIRMADO));
    }
    Serial.println("--- FIM DO BUFFER ---");
  }
};

#endif