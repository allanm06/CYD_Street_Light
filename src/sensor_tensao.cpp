/*
 * Tensao RMS da rede com o modulo ZMPT101B (ver sensor_tensao.h para a ligacao).
 * Amostragem e calculo do RMS em adc_rms.cpp.
 */
#include <Arduino.h>

#include "adc_rms.h"
#include "sensor_tensao.h"

/* ---- Ajustes ---------------------------------------------------------------
 * Fator V da rede por V RMS no pino. PROVISORIO, ainda NAO calibrado: depende
 * do trimpot. Para calibrar: meca a tomada com o multimetro e multiplique
 * este valor por (V_multimetro / V_lido). Recalibre sempre que mexer no trimpot. */
#define TENSAO_FATOR_V_POR_V  250.0f

#define TENSAO_MINIMA_V  10.0f   /* abaixo disso reporta 0 (sem rede) */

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
