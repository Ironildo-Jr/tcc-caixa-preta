#ifndef SENSOR_IMU_H
#define SENSOR_IMU_H

#include <Adafruit_MPU6050.h>
#include <Arduino.h>
#include <Wire.h>
#include "DadosTelemetria.h"
#include "ProcessadorIMU.h"
#include "LogRemoto.h"

// Configure o eixo da placa que aponta para a frente do veiculo.
static const float EIXO_FRENTE[3] = {0.0f, 0.0f, 1.0f};

class SensorIMU
{
private:
  Adafruit_MPU6050 mpu;
  ProcessadorIMU processador;

  static const int AMOSTRAS_CALIBRACAO = 200;
  static const int MAX_TENTATIVAS_CALIBRACAO = 5;

public:
  bool iniciar()
  {
    if (!mpu.begin(0x69))
      return false;

    mpu.setAccelerometerRange(MPU6050_RANGE_8_G);
    mpu.setGyroRange(MPU6050_RANGE_500_DEG);
    mpu.setFilterBandwidth(MPU6050_BAND_21_HZ);
    return true;
  }

  bool calibrar()
  {
    const float limiteMovimento = 0.8f;
    sensors_event_t aceleracao, giro, temperatura;
    float soma[3] = {0.0f, 0.0f, 0.0f};
    bool estavel = false;

    for (int tentativa = 1; tentativa <= MAX_TENTATIVAS_CALIBRACAO && !estavel; ++tentativa)
    {
      float minimo[3] = {1e9f, 1e9f, 1e9f};
      float maximo[3] = {-1e9f, -1e9f, -1e9f};
      soma[0] = soma[1] = soma[2] = 0.0f;

      for (int amostra = 0; amostra < AMOSTRAS_CALIBRACAO; ++amostra)
      {
        mpu.getEvent(&aceleracao, &giro, &temperatura);
        logRemoto.handleClient();
        const float valores[3] = {
            aceleracao.acceleration.x,
            aceleracao.acceleration.y,
            aceleracao.acceleration.z};

        for (int eixo = 0; eixo < 3; ++eixo)
        {
          soma[eixo] += valores[eixo];
          if (valores[eixo] < minimo[eixo])
            minimo[eixo] = valores[eixo];
          if (valores[eixo] > maximo[eixo])
            maximo[eixo] = valores[eixo];
        }
        delay(10);
      }

      float variacaoMaxima = 0.0f;
      for (int eixo = 0; eixo < 3; ++eixo)
      {
        const float variacao = maximo[eixo] - minimo[eixo];
        if (variacao > variacaoMaxima)
          variacaoMaxima = variacao;
      }
      estavel = variacaoMaxima <= limiteMovimento;

      if (!estavel)
      {
        logRemoto.printf("IMU instavel (variacao %.2f m/s²). Mantenha parada [%d/%d].\n",
                         variacaoMaxima, tentativa, MAX_TENTATIVAS_CALIBRACAO);
        delay(500);
      }
    }

    if (!estavel)
      return false;

    float media[3];
    for (int eixo = 0; eixo < 3; ++eixo)
      media[eixo] = soma[eixo] / AMOSTRAS_CALIBRACAO;

    if (!processador.calibrar(media, EIXO_FRENTE))
      return false;

    logRemoto.printf("IMU calibrada | aceleracao: %.2f m/s²\n",
                     sqrtf(media[0] * media[0] + media[1] * media[1] + media[2] * media[2]));
    return true;
  }

  DadosTelemetria lerDados()
  {
    sensors_event_t aceleracao, giro, temperatura;
    mpu.getEvent(&aceleracao, &giro, &temperatura);

    DadosTelemetria dados = {};
    dados.ax = aceleracao.acceleration.x;
    dados.ay = aceleracao.acceleration.y;
    dados.az = aceleracao.acceleration.z;
    dados.gx = giro.gyro.x;
    dados.gy = giro.gyro.y;
    dados.gz = giro.gyro.z;
    return processador.processar(dados);
  }
};

#endif
