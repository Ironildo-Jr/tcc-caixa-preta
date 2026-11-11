#include <Arduino.h>
#include <Wire.h>

#include "DadosTelemetria.h"
#include "SensorIMU.h"
#include "SensorGPS.h"
#include "SensorRTC.h"
#include "AnalisadorSinistro.h"
#include "BufferCircular.h"
#include "ArmazenamentoSD.h"
#include "LogMonitor.h"

SensorIMU imu;
SensorGPS gps;
SensorRTC rtc;
AnalisadorSinistro analisador;
BufferCircular buffer;
ArmazenamentoSD cartaoSD;
LogMonitor logMonitor;

// Flag para garantir que o SD só será gravado UMA vez após o acidente
bool sinistroGravado = false;

void setup()
{
  Serial.begin(115200);

  Serial.println("\n=================================");
  Serial.println("--- CAIXA PRETA: INICIANDO ---");
  Serial.println("=================================");

  Wire.begin(21, 22);
  Serial.println("Inicializando RTC...");
  rtc.iniciar();
  Serial.println("Inicializando Acelerometro...");
  imu.iniciar();
  Serial.println("Calibrando Acelerometro...");
  imu.calibrar();
  Serial.println("Inicializando GPS...");
  gps.iniciar(16, 17, 9600); // Inicializa UART2 (RX2=16, TX2=17)
  Serial.println("Inicializando Cartão SD...");
  cartaoSD.iniciar(5);
  logMonitor.imprimirCabecalhoCSV();
}

void loop()
{
  // 1. Se o acidente JÁ FOI GRAVADO, não atualiza o buffer e nem grava mais nada
  if (sinistroGravado)
  {
    delay(1000);
    return; // Sai do loop sem alterar a memória
  }

  // 2. Lê a IMU
  DadosTelemetria dados = imu.lerDados();

  // 3. Atualiza e injeta os dados de GPS
  gps.atualizarDados(dados);

  // 4. Atualiza e injeta os dados de RTC
  rtc.atualizarDados(dados);

  // 5. Se ainda não houve acidente gravado, atualiza o buffer circular na RAM
  buffer.adicionar(dados);

  // 7. Avalia a física do veículo
  EstadoMoto estado = analisador.verificar(dados, millis());

  logMonitor.imprimirLinhaCSV(dados, textoEstado(estado));

  // 6. Se o acidente for confirmado AGORA, realiza a gravação do buffer
  if (estado == ACIDENTE_CONFIRMADO)
  {
    Serial.println("ACIDENTE CONFIRMADO! Gravando histórico no Cartão SD...");

    // Grava as 50 amostras dos 10 segundos anteriores
    cartaoSD.salvarLogSinistro(buffer);

    // Marca a flag para bloquear gravações posteriores
    sinistroGravado = true;

    Serial.println("Logs protegidos contra sobrescrita.");
    logMonitor.imprimirBuffer(buffer);
  }

  delay(100); // Taxa de amostragem (5 Hz)
}