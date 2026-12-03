/*
 * Tensao RMS da rede com o modulo ZMPT101B (ver sensor_tensao.h para a ligacao).
 * Amostragem e calculo do RMS em adc_rms.cpp.
 */
#include <Arduino.h>

#include "adc_rms.h"
#include "sensor_tensao.h"

/* ---- Ajustes ---------------------------------------------------------------
 * Fator V da rede por V RMS no pino. Calibrado com multimetro na tomada:
 * 125,5 V <-> 174,5 mV RMS no pino (VCC 5 V, OUT --10k-- GPIO35). Depende do
 * trimpot: se mexer nele, recalibre multiplicando por (V_multimetro / V_lido). */
/* Recalibrado na placa soldada, medidor com Wi-Fi ligado: lia 130 V com o
 * multimetro em 125 V -> 719,2 x 125 / 130. */
#define TENSAO_FATOR_V_POR_V  691.5f

#define TENSAO_MINIMA_V  30.0f   /* abaixo disso reporta 0 (sem rede); ruido sem rede ~9 V */

#define SENSOR_TENSAO_DEBUG 0
/* ------------------------------------------------------------------------- */

void sensor_tensao_iniciar(void)
{
    adc_rms_iniciar(TENSAO_PINO);
}

bool sensor_tensao_ler(float *tensao_v)
{
    adc_rms_t r;
    adc_rms_medir(TENSAO_PINO, &r);

#if SENSOR_TENSAO_DEBUG
    Serial.printf("[tensao] media=%.0f min=%lu max=%lu rms=%.1f mV %s\n", r.media_mv,
                  (unsigned long)r.min_mv, (unsigned long)r.max_mv, r.rms_mv,
                  r.com_bias ? "(bias)" : "(sem bias)");
#endif

    if (r.saturado) return false;

    float v = r.rms_mv / 1000.0f * TENSAO_FATOR_V_POR_V;
    *tensao_v = v < TENSAO_MINIMA_V ? 0.0f : v;
    return true;
}
