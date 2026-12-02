/*
 * Sensor de tensao AC: modulo ZMPT101B (pinos VCC, OUT, GND, GND).
 *
 * Ligacao:  VCC -> 5V/VIN, GND -> GND (os dois GND sao o mesmo),
 *           OUT --[10k]-- TENSAO_PINO   (o resistor protege o pino, ver abaixo)
 *           Bornes de entrada (L, N) -> rede 127 V.  CUIDADO: tensao de rede.
 *
 * Em 5 V o OUT do ZMPT101B fica em volta de ~2,5 V e pode passar de 3,3 V se o
 * ganho (trimpot) estiver alto. Ajuste o trimpot com o firmware teste_sensor
 * ate o max ficar abaixo de ~3000 mV e o min acima de ~200 mV.
 */
#pragma once

#include <stdbool.h>

/* Tem que ser ADC1 (GPIO32-39): o ADC2 nao funciona com o Wi-Fi ligado. */
#define TENSAO_PINO  35

void sensor_tensao_iniciar(void);

/* Mede ~10 ciclos da rede (~167 ms, bloqueante) e devolve a tensao RMS em V.
 * Retorna false se o sinal saturar o ADC (ganho alto demais no trimpot). */
bool sensor_tensao_ler(float *tensao_v);
