/*
 * Medicao RMS de um sinal AC da rede num pino ADC1 da ESP32.
 * Usado pelos sensores de corrente (ZMCT103C) e tensao (ZMPT101B).
 *
 * Detecta sozinho o tipo de saida do modulo:
 *  - com bias (OUT em volta de ~VCC/2): RMS da parte AC (tira a media);
 *  - sem bias (OUT em volta de 0 V): a ESP32 so ve o semiciclo positivo, entao
 *    RMS = sqrt(2 * media(v^2)), assumindo onda simetrica.
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#define REDE_HZ  60   /* rede eletrica no Brasil */

typedef struct {
    float    rms_mv;     /* RMS da onda inteira no pino (mV) */
    float    media_mv;   /* nivel DC medio (mV) */
    uint32_t min_mv, max_mv;
    bool     com_bias;   /* true = OUT em volta de VCC/2 */
    bool     saturado;   /* sinal encostou nos limites do ADC: leitura invalida */
} adc_rms_t;

void adc_rms_iniciar(uint8_t pino);

/* Amostra 10 ciclos da rede (~167 ms, bloqueante) a ~5 kHz. */
void adc_rms_medir(uint8_t pino, adc_rms_t *r);
