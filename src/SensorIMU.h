#ifndef SENSOR_IMU_H
#define SENSOR_IMU_H

#include <Adafruit_MPU6050.h>
#include <Wire.h>
#include "DadosTelemetria.h"
#include <RTClib.h>

// ---------------------------------------------------------------------------
// MONTAGEM DA PLACA
//
// Informe qual eixo do sensor MPU6050 aponta para a FRENTE da moto.
// Os eixos X e Y estao desenhados no modulo; o Z sai da face dos componentes.
//
//   {0, 0, 1}  -> frente = +Z   (padrao)
//   {0, 0,-1}  -> frente = -Z
//   {0, 1, 0}  -> frente = +Y
//   {1, 0, 0}  -> frente = +X   (e assim por diante)
//
// Se, depois de calibrar, inclinar para a ESQUERDA aparecer como "Direita"
// (ou o contrario), inverta o sinal do eixo (ex.: {0,0,1} -> {0,0,-1}).
// ---------------------------------------------------------------------------
const float EIXO_FRENTE[3] = {0.0f, 0.0f, 1.0f};

class SensorIMU {
  private:
    Adafruit_MPU6050 mpu;
    RTC_DS3231 rtc;

    // Referencia da calibracao, em vetores unitarios nos eixos da PLACA:
    //   cima0    = oposto da gravidade quando calibrou ("Reto")
    //   frente0  = frente da moto, perpendicular a cima0
    //   direita0 = direita da moto  (frente0 x cima0)
    float cima0[3]    = {0.0f, 0.0f, 1.0f};
    float frente0[3]  = {0.0f, 1.0f, 0.0f};
    float direita0[3] = {1.0f, 0.0f, 0.0f};

    float axFiltrado = 0, ayFiltrado = 0, azFiltrado = 0;
    float gxFiltrado = 0, gyFiltrado = 0, gzFiltrado = 0;
    bool filtroInicializado = false;

    const float ALPHA_ACEL = 0.20f, ALPHA_GIRO = 0.20f;
    const float RAD_PARA_GRAUS = 57.2957795f, GRAVIDADE = 9.80665f;
    const float LIMITE_MOV_CALIB = 0.8f;
    const int MAX_TENTATIVAS_CALIB = 5;

    static float dot(const float a[3], const float b[3]) { return a[0]*b[0] + a[1]*b[1] + a[2]*b[2]; }
    
    static void cross(const float a[3], const float b[3], float out[3]) {
      out[0] = a[1]*b[2] - a[2]*b[1];
      out[1] = a[2]*b[0] - a[0]*b[2];
      out[2] = a[0]*b[1] - a[1]*b[0];
    }

    static bool normalizar(float v[3]) {
      float n = sqrtf(dot(v, v));
      if (n < 1e-6f) return false;
      v[0] /= n; v[1] /= n; v[2] /= n;
      return true;
    }

    bool montarFrente(const float eixo[3]) {
      float p = dot(eixo, cima0);
      float f[3] = {eixo[0] - p * cima0[0], eixo[1] - p * cima0[1], eixo[2] - p * cima0[2]};
      if (sqrtf(dot(f, f)) < 0.3f) return false;
      normalizar(f);
      frente0[0] = f[0]; frente0[1] = f[1]; frente0[2] = f[2];
      return true;
    }

  public:
    bool iniciar(uint8_t endereco) {
      if (!mpu.begin(endereco) && !rtc.begin(endereco)) return false;
      mpu.setAccelerometerRange(MPU6050_RANGE_8_G);
      mpu.setGyroRange(MPU6050_RANGE_500_DEG);
      mpu.setFilterBandwidth(MPU6050_BAND_21_HZ);
      return true;
    }

    void calibrar() {
      const int AMOSTRAS = 200;
      sensors_event_t a, g, temp;
      float soma[3], minV[3], maxV[3];
      bool estavel = false;

      for (int t = 1; t <= MAX_TENTATIVAS_CALIB && !estavel; t++) {
        for (int k = 0; k < 3; k++) { soma[k] = 0; minV[k] = 1e9f; maxV[k] = -1e9f; }

        for (int i = 0; i < AMOSTRAS; i++) {
          mpu.getEvent(&a, &g, &temp);
          float v[3] = {a.acceleration.x, a.acceleration.y, a.acceleration.z};
          for (int k = 0; k < 3; k++) {
            soma[k] += v[k];
            if (v[k] < minV[k]) minV[k] = v[k];
            if (v[k] > maxV[k]) maxV[k] = v[k];
          }
          delay(10);
        }

        float varMax = 0;
        for (int k = 0; k < 3; k++) varMax = max(varMax, maxV[k] - minV[k]);
        estavel = (varMax <= LIMITE_MOV_CALIB);

        if (!estavel) {
          Serial.printf("Placa em movimento (var %.2f m/s²). Mantenha parada! [%d/%d]\n", varMax, t, MAX_TENTATIVAS_CALIB);
          delay(500);
        }
      }

      float base[3] = {soma[0]/AMOSTRAS, soma[1]/AMOSTRAS, soma[2]/AMOSTRAS};
      cima0[0] = base[0]; cima0[1] = base[1]; cima0[2] = base[2];
      if (!normalizar(cima0)) return;

      const float cand[3][3] = {{0,1,0}, {0,0,1}, {1,0,0}};
      if (!montarFrente(EIXO_FRENTE)) {
        for (int c = 0; c < 3; c++) if (montarFrente(cand[c])) break;
      }
      cross(frente0, cima0, direita0);

      Serial.printf("IMU Calibrado | G=%.2f m/s² | Cima:(%.2f,%.2f,%.2f) Frente:(%.2f,%.2f,%.2f)\n",
                    sqrtf(dot(base, base)), cima0[0], cima0[1], cima0[2], frente0[0], frente0[1], frente0[2]);

      axFiltrado = base[0];
      ayFiltrado = base[1];
      azFiltrado = base[2];
      filtroInicializado = true;
    }

    DadosTelemetria lerDados() {
      sensors_event_t a, g, temp;
      mpu.getEvent(&a, &g, &temp);

      if (!filtroInicializado) {
        axFiltrado = a.acceleration.x; ayFiltrado = a.acceleration.y; azFiltrado = a.acceleration.z;
        gxFiltrado = g.gyro.x; gyFiltrado = g.gyro.y; gzFiltrado = g.gyro.z;
        filtroInicializado = true;
      } else {
        axFiltrado = ALPHA_ACEL * a.acceleration.x + (1.0f - ALPHA_ACEL) * axFiltrado;
        ayFiltrado = ALPHA_ACEL * a.acceleration.y + (1.0f - ALPHA_ACEL) * ayFiltrado;
        azFiltrado = ALPHA_ACEL * a.acceleration.z + (1.0f - ALPHA_ACEL) * azFiltrado;
        gxFiltrado = ALPHA_GIRO * g.gyro.x + (1.0f - ALPHA_GIRO) * gxFiltrado;
        gyFiltrado = ALPHA_GIRO * g.gyro.y + (1.0f - ALPHA_GIRO) * gyFiltrado;
        gzFiltrado = ALPHA_GIRO * g.gyro.z + (1.0f - ALPHA_GIRO) * gzFiltrado;
      }

      DadosTelemetria d;
      d.ax = a.acceleration.x; d.ay = a.acceleration.y; d.az = a.acceleration.z;
      d.gx = g.gyro.x; d.gy = g.gyro.y; d.gz = g.gyro.z;

      d.gTotal = sqrtf(d.ax*d.ax + d.ay*d.ay + d.az*d.az) / GRAVIDADE;
      d.giroTotal = sqrtf(gxFiltrado*gxFiltrado + gyFiltrado*gyFiltrado + gzFiltrado*gzFiltrado);

      // Angulos em relacao a posicao calibrada ("Reto"), em graus.
      //   anguloLateral: positivo = inclinando para a ESQUERDA, negativo = DIREITA
      //   anguloFrontal: positivo = frente para cima, negativo = frente para baixo
      // Usa os tres eixos e a referencia 3D: o lateral nao satura em 90 graus
      // (moto deitada = ~90) e a inclinacao de um lado nao "vaza" para o outro.
      float v[3] = {axFiltrado, ayFiltrado, azFiltrado};
      float n = sqrtf(dot(v, v));
      
      if (n >= 0.01f) {
        float xCima = dot(v, cima0) / n;
        float xDireita = dot(v, direita0) / n;
        float xFrente = dot(v, frente0) / n;
        d.anguloLateral = atan2f(xDireita, xCima) * RAD_PARA_GRAUS;
        d.anguloFrontal = atan2f(xFrente, sqrtf(xDireita*xDireita + xCima*xCima)) * RAD_PARA_GRAUS;
      } else {
        d.anguloLateral = d.anguloFrontal = 0;
      }
      
      d.movimentoFrontal = dot(v, frente0);

      // Classificação textual rápida
      if (d.anguloLateral > 25.0f) d.lateralTexto = "Esquerda forte";
      else if (d.anguloLateral > 10.0f) d.lateralTexto = "Esquerda";
      else if (d.anguloLateral < -25.0f) d.lateralTexto = "Direita forte";
      else if (d.anguloLateral < -10.0f) d.lateralTexto = "Direita";
      else d.lateralTexto = "Reto";

      if (d.movimentoFrontal > 1.2f) d.frontalTexto = "Acelerando";
      else if (d.movimentoFrontal < -1.2f) d.frontalTexto = "Freando";
      else d.frontalTexto = "Estavel";

      DateTime agora = rtc.now();

snprintf(
  d.dataHora,
  sizeof(d.dataHora),
  "%04d-%02d-%02d %02d:%02d:%02d",
  agora.year(), agora.month(), agora.day(),
  agora.hour(), agora.minute(), agora.second()
);

d.milissegundos = millis();

      return d;
    }
};

#endif
