#include <Arduino.h>
#include <math.h>

#include "adc_rms.h"

#define CICLOS      10
#define AMOSTRA_US  200    /* 5 kHz = ~83 amostras por ciclo */

#define ZERO_MV     150    /* ate aqui o ADC (11 dB) nao distingue de 0 V */
#define SATURA_MV   3100   /* acima disso o ADC satura */
#define BIAS_MV     800    /* media acima disso = modulo com bias */

void adc_rms_iniciar(uint8_t pino)
{
    analogReadResolution(12);
    analogSetPinAttenuation(pino, ADC_11db);  /* faixa ~0,15-3,1 V */
}

void adc_rms_medir(uint8_t pino, adc_rms_t *r)
{
    const uint32_t janela_us = CICLOS * 1000000UL / REDE_HZ;
    int64_t soma = 0, soma_q = 0, soma_q_pos = 0;
    uint32_t n = 0, mn = UINT32_MAX, mx = 0;

    uint32_t t0 = micros(), proxima = t0;
    while ((uint32_t)(micros() - t0) < janela_us) {
        while ((int32_t)(micros() - proxima) < 0) { }
        proxima += AMOSTRA_US;

        uint32_t mv = analogReadMilliVolts(pino);  /* ja calibrado (eFuse) */
        soma += mv;
        soma_q += (int64_t)mv * mv;
        if (mv > ZERO_MV) soma_q_pos += (int64_t)mv * mv;
        if (mv < mn) mn = mv;
        if (mv > mx) mx = mv;
        n++;
    }

    double media = (double)soma / n;
    r->media_mv = (float)media;
    r->min_mv = mn;
    r->max_mv = mx;
    r->com_bias = media > BIAS_MV;

    if (r->com_bias) {
        double var = (double)soma_q / n - media * media;
        r->rms_mv = (float)sqrt(var > 0 ? var : 0);
        r->saturado = mn <= ZERO_MV || mx >= SATURA_MV;
    } else {
        r->rms_mv = (float)sqrt(2.0 * (double)soma_q_pos / n);
        r->saturado = mx >= SATURA_MV;
    }
}
