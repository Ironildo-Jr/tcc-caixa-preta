#include <Arduino.h>
#include <Wire.h>

#include "LogRemoto.h"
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
LogRemoto logRemoto;

uint32_t proximaAmostra = 0;
uint32_t fimJanelaPosSinistro = 0;
bool sinistroConfirmado = false;
bool registroFinalizado = false;

void falhaCritica(const char *mensagem)
{
  logRemoto.print("ERRO CRITICO: ");
  logRemoto.println(mensagem);
  while (true)
  {
    logRemoto.handleClient();
    delay(10);
  }
}

void setup()
{
  if (!logRemoto.begin())
    logRemoto.println("ERRO: Nao foi possivel iniciar o ponto de acesso Wi-Fi para os logs.");

  logRemoto.println("\n=================================");
  logRemoto.println("--- CAIXA PRETA: INICIANDO ---");
  logRemoto.println("=================================");

  Wire.begin(21, 22);
  logRemoto.println("Inicializando RTC...");
  if (!rtc.iniciar())
    falhaCritica("RTC nao encontrado.");

  if (!rtc.sincronizarRelogioSistema())
    falhaCritica("Nao foi possivel sincronizar o relogio do ESP32 com o RTC.");

  // rtc.ajustarParaHoraDaCompilacao(); // ajuste inicial

  logRemoto.println("Inicializando Acelerometro...");
  if (!imu.iniciar())
    falhaCritica("MPU6050 nao encontrado no endereco 0x69.");

  logRemoto.println("Calibrando Acelerometro...");
  if (!imu.calibrar())
    falhaCritica("Calibracao da IMU falhou ou excedeu as tentativas.");

  logRemoto.println("Inicializando GPS...");
  if (!gps.iniciar(16, 17, 9600))
    logRemoto.println("AVISO: GPS indisponivel; coordenadas serao marcadas como invalidas.");

  logRemoto.println("Inicializando Cartão SD...");
  if (!cartaoSD.iniciar(5))
    falhaCritica("Nao foi possivel inicializar o cartao SD.");

  logMonitor.imprimirCabecalhoCSV();
  proximaAmostra = millis();
}

void loop()
{
  logRemoto.handleClient();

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
      logRemoto.println("Buffer pre-evento e janela pos-evento gravados.");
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
    logRemoto.println("ACIDENTE CONFIRMADO. Gravando buffer e iniciando janela pos-evento.");
    if (!cartaoSD.salvarBuffer(buffer))
      falhaCritica("Falha ao gravar o buffer do sinistro no cartao SD.");
    sinistroConfirmado = true;
    fimJanelaPosSinistro = agora + Configuracao::JANELA_POS_SINISTRO_MS;
    logMonitor.imprimirBuffer(buffer);
  }
}