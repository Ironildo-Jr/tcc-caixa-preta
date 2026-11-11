#include <Arduino.h>

HardwareSerial gpsSerial(2);
uint32_t totalBytes = 0;
uint32_t ultimoRelatorio = 0;

void setup()
{
  Serial.begin(115200);
  pinMode(17, INPUT); // Evita dirigir o fio RX do GPS durante o teste
  gpsSerial.begin(9600, SERIAL_8N1, 16, -1); // Recebe pelo GPIO16; sem TX
  Serial.println("Teste RX2: aguardando bytes do GPS");
}

void loop()
{
  while (gpsSerial.available() > 0)
  {
    const uint8_t b = gpsSerial.read();
    ++totalBytes;

    if (b >= 32 && b <= 126)
      Serial.write(b);
    else
      Serial.printf("<%02X>", b);
  }

  if (millis() - ultimoRelatorio >= 1000)
  {
    ultimoRelatorio = millis();
    Serial.printf("\nBytes recebidos: %lu\n", (unsigned long)totalBytes);
  }
}