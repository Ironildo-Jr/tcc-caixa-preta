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
#include "Configuracao.h"

SensorIMU imu;
SensorGPS gps;
SensorRTC rtc;
AnalisadorSinistro analisador;
BufferCircular buffer;
ArmazenamentoSD cartaoSD;
LogMonitor logMonitor;

uint32_t proximaAmostra = 0;
uint32_t fimJanelaPosSinistro = 0;
bool sinistroConfirmado = false;
bool registroFinalizado = false;

void falhaCritica(const char *mensagem)
{
  Serial.print("ERRO CRITICO: ");
  Serial.println(mensagem);
  while (true)
    delay(1000);
}

void setup()
{
  Serial.begin(115200);

  Serial.println("\n=================================");
  Serial.println("--- CAIXA PRETA: INICIANDO ---");
  Serial.println("=================================");

  Wire.begin(21, 22);
  Serial.println("Inicializando RTC...");
  if (!rtc.iniciar())
    falhaCritica("RTC nao encontrado.");

  if (!rtc.sincronizarRelogioSistema())
    falhaCritica("Nao foi possivel sincronizar o relogio do ESP32 com o RTC.");

  // rtc.ajustarParaHoraDaCompilacao(); // ajuste inicial

  Serial.println("Inicializando Acelerometro...");
  if (!imu.iniciar())
    falhaCritica("MPU6050 nao encontrado no endereco 0x69.");

  Serial.println("Calibrando Acelerometro...");
  if (!imu.calibrar())
    falhaCritica("Calibracao da IMU falhou ou excedeu as tentativas.");

  Serial.println("Inicializando GPS...");
  if (!gps.iniciar(16, 17, 9600))
    Serial.println("AVISO: GPS indisponivel; coordenadas serao marcadas como invalidas.");

  Serial.println("Inicializando Cartão SD...");
  if (!cartaoSD.iniciar(5))
    falhaCritica("Nao foi possivel inicializar o cartao SD.");

  logMonitor.imprimirCabecalhoCSV();
  proximaAmostra = millis();
}

void loop()
{
  if (registroFinalizado)
  {
    delay(100);
    return;
  }

  const uint32_t agora = millis();
  if (static_cast<int32_t>(agora - proximaAmostra) < 0)
  {
    delay(1);
    return;
  }

  proximaAmostra += Configuracao::INTERVALO_AMOSTRAGEM_MS;
  if (static_cast<int32_t>(agora - proximaAmostra) >= 0)
    proximaAmostra = agora + Configuracao::INTERVALO_AMOSTRAGEM_MS;

  DadosTelemetria dados = imu.lerDados();
  gps.atualizarDados(dados);
  rtc.atualizarDados(dados);

  if (sinistroConfirmado)
  {
    logMonitor.imprimirLinhaCSV(dados, textoEstado(ACIDENTE_CONFIRMADO), "POS_EVENTO");
    if (!cartaoSD.salvarAmostra(dados, ACIDENTE_CONFIRMADO, "POS_EVENTO"))
      falhaCritica("Falha ao gravar amostra pos-sinistro no cartao SD.");

    if (static_cast<int32_t>(agora - fimJanelaPosSinistro) >= 0)
    {
      if (!cartaoSD.finalizar())
        falhaCritica("Falha ao finalizar o arquivo de sinistro no cartao SD.");

      registroFinalizado = true;
      Serial.println("Buffer pre-evento e janela pos-evento gravados.");
    }
    return;
  }

  const EstadoMoto estado = analisador.verificar(dados, agora);
  buffer.adicionar(dados, estado);
  logMonitor.imprimirLinhaCSV(
      dados,
      textoEstado(estado),
      estado == ACIDENTE_CONFIRMADO ? "CONFIRMACAO" : "MONITORAMENTO");

  if (estado == ACIDENTE_CONFIRMADO)
  {
    Serial.println("ACIDENTE CONFIRMADO. Gravando buffer e iniciando janela pos-evento.");
    if (!cartaoSD.salvarBuffer(buffer))
      falhaCritica("Falha ao gravar o buffer do sinistro no cartao SD.");
    sinistroConfirmado = true;
    fimJanelaPosSinistro = agora + Configuracao::JANELA_POS_SINISTRO_MS;
    logMonitor.imprimirBuffer(buffer);
  }
}