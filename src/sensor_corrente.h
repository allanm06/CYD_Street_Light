/*
 * Sensor de corrente AC: modulo ZMCT103C de 3 pinos (HW-670: VCC, GND, OUT).
 *
 * Ligacao (a calibracao ja inclui o divisor; nao mude os resistores):
 *
 *   VCC -- 5V          GND -- GND
 *   OUT --[10k]--+-- CORRENTE_PINO
 *                +--[10k]-- GND       (divisor 1/2: OUT max 5 V -> ~2,5 V no pino)
 *
 * A fase (ou o neutro) da carga passa por dentro do furo do TC.
 *
 * O OUT desse modulo oscila em volta de 0 V (sem bias no meio da faixa), entao
 * a ESP32 so enxerga o semiciclo positivo; adc_rms.cpp detecta e trata isso.
 * Com o ganho atual do trimpot: ~1,6 V de pico por ampere NO PINO (depois do
 * divisor), ou seja, cabe ate ~1,9 A. Para mais corrente, baixe o ganho no
 * trimpot e recalibre.
 */
#pragma once

#include <stdbool.h>

/* Tem que ser ADC1 (GPIO32-39): o ADC2 nao funciona com o Wi-Fi ligado. */
#define CORRENTE_PINO      34

void  sensor_corrente_iniciar(void);

/* Mede ~10 ciclos da rede (~167 ms, bloqueante) e devolve a corrente RMS em A.
 * Retorna false se o sinal saturar o ADC (corrente alta demais para o ganho). */
bool  sensor_corrente_ler(float *corrente_a);
