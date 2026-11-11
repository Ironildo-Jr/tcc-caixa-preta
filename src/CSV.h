#ifndef CSV_H
#define CSV_H

#include <Arduino.h>
#include "DadosTelemetria.h"

namespace CSV
{
  inline void imprimirCabecalho(Print &destino)
  {
    destino.println("Data_Hora,Milissegundos,Acel_X,Acel_Y,Acel_Z,Gyro_X,Gyro_Y,Gyro_Z,G_Total,Giro_Total,Angulo_Lateral,Angulo_Frontal,Movimento_Frontal,Lateral,Frontal,Latitude,Longitude,Velocidade_KMH,GPS_Valido,Estado");
  }

  inline bool imprimirLinha(Print &destino, const DadosTelemetria &d, const char *estado)
  {
    destino.clearWriteError();
    destino.print(d.dataHora);
    destino.print(",");
    destino.print(d.milissegundos);
    destino.print(",");
    destino.print(d.ax);
    destino.print(",");
    destino.print(d.ay);
    destino.print(",");
    destino.print(d.az);
    destino.print(",");
    destino.print(d.gx);
    destino.print(",");
    destino.print(d.gy);
    destino.print(",");
    destino.print(d.gz);
    destino.print(",");
    destino.print(d.gTotal);
    destino.print(",");
    destino.print(d.giroTotal);
    destino.print(",");
    destino.print(d.anguloLateral);
    destino.print(",");
    destino.print(d.anguloFrontal);
    destino.print(",");
    destino.print(d.movimentoFrontal);
    destino.print(",");
    destino.print(d.lateralTexto);
    destino.print(",");
    destino.print(d.frontalTexto);
    destino.print(",");
    destino.print(d.latitude, 6);
    destino.print(",");
    destino.print(d.longitude, 6);
    destino.print(",");
    destino.print(d.velocidadeKmh, 1);
    destino.print(",");
    destino.print(d.gpsValido ? "SIM" : "NAO");
    destino.print(",");
    destino.println(estado);
    return destino.getWriteError() == 0;
  }
}

#endif
