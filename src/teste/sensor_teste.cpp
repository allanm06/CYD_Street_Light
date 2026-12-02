/*
 * Teste dos sensores: mostra a tensao nos pinos em tempo real.
 * Firmware separado (sem Wi-Fi/DDS), ambiente "teste_sensor":
 *
 *   pio run -e teste_sensor -t upload --upload-port /dev/ttyUSB0
 *   pio device monitor
 *
 * Comandos no monitor serial (digite a letra e Enter):
 *   s = modo resumo (padrao): ~2x por segundo, media/min/max/RMS de cada pino
 *   r = modo bruto: "corrente,tensao" em mV por linha, ~1 kHz (Serial Plotter)
 *
 * Use o modo resumo para ajustar o trimpot do ZMPT101B: max abaixo de ~3000 mV
 * e min acima de ~200 mV (senao o ADC satura e a leitura e descartada).
 */
#include <Arduino.h>

#include "../adc_rms.h"
#include "../sensor_corrente.h"   /* CORRENTE_PINO */
#include "../sensor_tensao.h"     /* TENSAO_PINO */

static bool modo_bruto = false;

static void cabecalho(void)
{
    Serial.println("          media   min   max   RMS(mV)");
}

void setup()
{
    Serial.begin(115200);
    delay(200);
    adc_rms_iniciar(CORRENTE_PINO);
    adc_rms_iniciar(TENSAO_PINO);
    Serial.printf("\nTeste: corrente GPIO%d, tensao GPIO%d. 'r' = bruto, 's' = resumo\n",
                  CORRENTE_PINO, TENSAO_PINO);
    cabecalho();
}

static void comandos(void)
{
    while (Serial.available()) {
        char c = Serial.read();
        if (c == 'r') modo_bruto = true;
        if (c == 's') { modo_bruto = false; cabecalho(); }
    }
}

static void linha(const char *nome, uint8_t pino)
{
    adc_rms_t r;
    adc_rms_medir(pino, &r);
    Serial.printf("%-8s %6.0f %5lu %5lu %8.1f  %s%s\n", nome, r.media_mv,
                  (unsigned long)r.min_mv, (unsigned long)r.max_mv, r.rms_mv,
                  r.com_bias ? "bias" : "sem bias", r.saturado ? "  SATURADO" : "");
}

/* Valores convertidos com a calibracao (nova amostragem de cada sensor) */
static void convertidos(void)
{
    float v = 0, i = 0;
    bool ok_v = sensor_tensao_ler(&v);
    bool ok_i = sensor_corrente_ler(&i);
    Serial.printf("  => %s V   %s A\n", ok_v ? String(v, 1).c_str() : "SATURADO",
                  ok_i ? String(i, 3).c_str() : "SATURADO");
}

void loop()
{
    comandos();

    if (modo_bruto) {
        Serial.printf("%lu,%lu\n", (unsigned long)analogReadMilliVolts(CORRENTE_PINO),
                      (unsigned long)analogReadMilliVolts(TENSAO_PINO));
        delayMicroseconds(1000);
        return;
    }

    linha("corrente", CORRENTE_PINO);
    linha("tensao", TENSAO_PINO);
    convertidos();
}
