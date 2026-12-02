#include <Arduino.h>
#include <Wire.h>
#include <esp_sleep.h>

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
bool sinistroGravado = false;

bool ajustarHoraRTC(int ano, int mes, int dia, int hora, int minuto, int segundo)
{
  return rtc.ajustarHora(ano, mes, dia, hora, minuto, segundo);
}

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
  logRemoto.setAjustadorHora(ajustarHoraRTC);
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

  logRemoto.println("Inicializando Acelerometro...");
  if (!imu.iniciar())
    falhaCritica("MPU6050 nao encontrado no endereco 0x69.");

  logRemoto.println("Calibrando Acelerometro...");
  while (!imu.calibrar())
  {
    logRemoto.println("AVISO: Calibracao da IMU nao concluida. Mantenha a moto parada; nova tentativa em 1 segundo.");
    const uint32_t inicioEspera = millis();
    while (millis() - inicioEspera < 1000)
    {
      logRemoto.handleClient();
      delay(10);
    }
  }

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

  if (sinistroGravado)
  {
    Serial.flush();
    esp_deep_sleep_start();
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

  if (analisador.getEstadoAtual() == GRAVANDO_SINISTRO)
  {
    logMonitor.imprimirLinhaCSV(dados, textoEstado(GRAVANDO_SINISTRO), "POS_EVENTO");
    if (!cartaoSD.salvarAmostra(dados, GRAVANDO_SINISTRO, "POS_EVENTO"))
      falhaCritica("Falha ao gravar amostra pos-sinistro no cartao SD.");

    if (static_cast<int32_t>(agora - fimJanelaPosSinistro) >= 0)
    {
      if (!cartaoSD.finalizar())
        falhaCritica("Falha ao finalizar o arquivo de sinistro no cartao SD.");

      if (!analisador.marcarSinistroGravado())
        falhaCritica("Transicao invalida para o estado SINISTRO_GRAVADO.");

      sinistroGravado = true;
      logRemoto.println("Buffer pre-evento e janela pos-evento gravados.");
      logRemoto.println("Entrando em Deep Sleep; reinicie ou desligue e ligue para rearmar.");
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
    const uint32_t inicioTransferencia = micros();
    const bool bufferSalvo = cartaoSD.salvarBuffer(buffer);
    const uint32_t duracaoTransferenciaUs = micros() - inicioTransferencia;

    if (!bufferSalvo)
    {
      logRemoto.printf("Transferencia RAM->SD falhou apos %lu us (%.3f ms)\n",
                       static_cast<unsigned long>(duracaoTransferenciaUs),
                       duracaoTransferenciaUs / 1000.0f);
      falhaCritica("Falha ao gravar o buffer do sinistro no cartao SD.");
    }

    if (!analisador.iniciarGravacao())
      falhaCritica("Transicao invalida para o estado GRAVANDO_SINISTRO.");

    logMonitor.imprimirBuffer(buffer);
    logRemoto.printf("Transferencia RAM->SD: %lu us (%.3f ms)\n",
                     static_cast<unsigned long>(duracaoTransferenciaUs),
                     duracaoTransferenciaUs / 1000.0f);
    fimJanelaPosSinistro = millis() + Configuracao::JANELA_POS_SINISTRO_MS;
  }
}