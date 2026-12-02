/*
 * Corrente RMS do modulo ZMCT103C (ver sensor_corrente.h para a ligacao).
 * Amostragem e calculo do RMS em adc_rms.cpp.
 */
#include <Arduino.h>

#include "adc_rms.h"
#include "sensor_corrente.h"

/* ---- Ajustes ---------------------------------------------------------------
 * Fator A por V RMS no pino (depois do divisor 10k/10k). Calibrado na placa
 * soldada com ferro de solda 25 W / 127 V (~0,197 A <-> 209,7 mV RMS no pino).
 * Para recalibrar: com uma carga conhecida (ou alicate amperimetro) multiplique
 * este valor por (I_real / I_lido).                                           */
#define CORRENTE_FATOR_A_POR_V  0.939f

#define CORRENTE_MINIMA_A  0.02f   /* abaixo disso reporta 0 */

#define SENSOR_CORRENTE_DEBUG 0
/* ------------------------------------------------------------------------- */

void sensor_corrente_iniciar(void)
{
    adc_rms_iniciar(CORRENTE_PINO);
}

bool sensor_corrente_ler(float *corrente_a)
{
    adc_rms_t r;
    adc_rms_medir(CORRENTE_PINO, &r);

#if SENSOR_CORRENTE_DEBUG
    Serial.printf("[corrente] media=%.0f min=%lu max=%lu rms=%.1f mV %s\n", r.media_mv,
                  (unsigned long)r.min_mv, (unsigned long)r.max_mv, r.rms_mv,
                  r.com_bias ? "(bias)" : "(sem bias)");
#endif

    if (r.saturado) return false;

    float i = r.rms_mv / 1000.0f * CORRENTE_FATOR_A_POR_V;
    *corrente_a = i < CORRENTE_MINIMA_A ? 0.0f : i;
    return true;
}
