# CYD Street Light - ESP32 medidora

Firmware da **ESP32 do poste**: cria a propria rede Wi-Fi (Access Point), mede
tensao e corrente e publica 1x por segundo via DDS. O display que mostra os dados
(CYD, ESP32-2432S028) fica na branch `DDS_CYD_Implementation` e conecta nessa rede
pela tela de Wi-Fi. Nao precisa de roteador.

| Rede | Valor |
|---|---|
| Nome / senha | `WIFI_SSID` / `WIFI_PASS` em `src/credenciais.h` (senha com 8+ caracteres) |
| IP da medidora | `192.168.4.1` (a CYD recebe IP por DHCP, `192.168.4.x`) |
| Canal | 6, ate 4 clientes |

A comunicacao e DDS/RTPS direto entre as placas (sem broker/agent), usando
[embeddedRTPS](https://github.com/embedded-software-laboratory/embeddedRTPS).
As placas se descobrem por multicast dentro da rede da medidora.
Topico `poste_medicao`, tipo `streetlight::Medicao` (IDL em `lib/StreetLightDDS/sl_dds.h`).

A **corrente** e lida do modulo ZMCT103C de 3 pinos (HW-670: VCC, GND, OUT) no GPIO34
(`src/sensor_corrente.*`: ligacao e calibracao no comentario). Para ver o sinal do
sensor em tempo real no serial: `pio run -e teste_sensor -t upload`.

A **tensao** ainda nao tem sensor (fica para depois). Por enquanto e **calculada**
a partir da potencia nominal da carga, `V = CARGA_POTENCIA_W / I` (`src/main.cpp`),
e publicada no campo `tensao_v`. Nao e medicao: sem corrente publica 0 V. A carga
atual e uma lampada LED 9 W / 127 V (FP >= 0,7, ~0,07-0,10 A); a conta ignora o
fator de potencia, entao o valor so da uma ideia da ordem de grandeza.

### Sensor de tensao ZMPT101B (em validacao)

O modulo ZMPT101B (VCC, OUT, GND, GND) esta sendo validado **sozinho**, com o firmware
`teste_sensor`; ainda **nao** esta integrado no `medidor` (que segue publicando a tensao
calculada acima). Codigo em `src/sensor_tensao.*` (GPIO35).

**Validado** com o firmware `teste_sensor` (VCC 5 V, OUT --10k-- GPIO35, trimpot na posicao atual):

| Teste | Resultado |
|---|---|
| Sem rede | media ~2560 mV (bias), ruido ~11-12 mV RMS (~9 V convertido) -> reporta 0 V |
| Com rede | senoide limpa 2290-2830 mV, ~174,5 mV RMS, sem saturar (folga ate 3100 mV ~ 140 V) |
| Calibracao | multimetro 125,5 V -> `TENSAO_FATOR_V_POR_V = 719.2`; leituras 125,2-126,4 V (< 1 %) |
| Limite de zero | `TENSAO_MINIMA_V = 30`: abaixo disso reporta 0 (margem sobre o ruido) |

Ligacao (os bornes L/N ficam na rede 127 V: monte com a tomada desligada):

```
ZMPT101B VCC -- 5V/VIN
ZMPT101B GND -- GND          (os dois GND do modulo sao o mesmo)
ZMPT101B OUT --[10k]-- GPIO35
```

Em 5 V o OUT fica em volta de ~2,5 V e, com ganho alto no trimpot, passa de 3,3 V;
o resistor de 10k limita a corrente para dentro do pino nesse caso.

Roteiro de validacao (`pio run -e teste_sensor -t upload`, linha `tensao` no serial):

1. **Sem rede** (L/N soltos): antes de ligar no GPIO, meca o OUT com o multimetro
   (~2,5 V; acima de ~3,0 V nao ligue). Ja ligado: media ~2500 mV (`bias`), min ~ max,
   RMS de poucos mV, sem `SATURADO`.
2. **Com rede**: gire o trimpot ate sumir o `SATURADO` (max < ~3000 mV, min > ~200 mV).
   No modo bruto (`r`) a onda deve ser uma senoide sem topos achatados.
3. **Escala**: compare o RMS (mV) com o multimetro na tomada para obter o fator
   `TENSAO_FATOR_V_POR_V`; o valor deve ficar estavel por minutos e cair para ~0
   ao desligar a tomada.

### Limites do sensor de corrente

| Limite | Detalhe |
|---|---|
| Faixa | Com o ganho atual do trimpot: ~3,3 V de pico por A, ou seja, ate **~0,9 A**. Acima disso o ADC satura e a leitura e descartada. Para mais corrente, baixe o ganho no trimpot e recalibre. |
| Correntes pequenas | Abaixo de ~150 mV o ADC da ESP32 nao distingue nada de 0 V: correntes abaixo de **~0,05 A** perdem precisao e abaixo de 0,02 A sao reportadas como 0. |
| Meio ciclo | O OUT do modulo oscila em volta de 0 V e a ESP32 so le o semiciclo positivo. O RMS e calculado assumindo onda simetrica (senoide); cargas com corrente distorcida (fontes chaveadas, LED com driver barato) podem dar erro. |
| Calibracao | `CORRENTE_FATOR_A_POR_V = 0.404`, feita com ferro de solda 25 W / 127 V nominal (~0,197 A), sem alicate amperimetro: erro de alguns %, conforme a tensao real da rede. Recalibre multiplicando o fator por `I_real / I_lido`. |
| Tensao no pino | Com o modulo em 5 V, corrente muito acima da faixa pode levar o OUT acima de 3,3 V e danificar o GPIO34. |
| Pino | Precisa ser ADC1 (GPIO32-39): o ADC2 nao funciona com o Wi-Fi ligado. |

### Outras limitacoes

- **Tensao nao e medida**: `CARGA_POTENCIA_W` e fixo (9 W, lampada LED). Ao trocar a
  carga ajuste o valor, senao a tensao publicada fica errada.
- **Sem potencia real / fator de potencia**: sem sensor de tensao nao da para medir a fase
  entre tensao e corrente; so corrente RMS.
- **Rede fixa em 60 Hz** (`REDE_HZ` em `src/adc_rms.h`). Em rede de 50 Hz a janela
  deixa de ter ciclos inteiros e a leitura oscila.
- **Leitura bloqueante**: cada leitura de corrente ocupa o `loop()` por ~167 ms (10 ciclos)
  a cada segundo. O Wi-Fi e o DDS rodam em outras tasks e nao sao afetados.
- **Um poste por medidora**: `POSTE_ID` fixo em `src/main.cpp`; a rede aceita ate 4 clientes.

## Peculiaridades

- **Modulo sem bias**: o OUT do HW-670 fica em 0 V sem corrente (nao em VCC/2 como em
  outros modulos ZMCT103C). Por isso a leitura usa so o semiciclo positivo.
- **Piso do ADC**: com o pino em 0 V, `analogReadMilliVolts()` devolve ~142 mV, nao 0.
  Leituras ate `ZERO_MV` (150 mV, `src/adc_rms.cpp`) sao tratadas como 0 V.
- **Dois ambientes**: `pio run` sem `-e` compila os dois. Gravar `teste_sensor` deixa a
  placa **sem Wi-Fi/DDS** ate gravar `medidor` de novo. No teste, digite `r` (amostras
  brutas, para o Serial Plotter) ou `s` (resumo) no monitor.
- **USB no WSL**: a placa (CP210x) precisa ser conectada ao WSL com
  `usbipd.exe attach --wsl --busid 1-1` (o BUSID aparece em `usbipd.exe list`). A conexao
  costuma cair depois de cada gravacao; se o upload falhar com *port is busy or doesn't
  exist*, rode o attach de novo. A CYD usa outro conversor (CH340): confira qual porta e qual.
- **Monitor serial**: `monitor_dtr = 0` / `monitor_rts = 0` no `platformio.ini` evitam que
  abrir o monitor resete a placa. Em scripts, abra a porta sem acionar DTR/RTS (e o
  `pio device monitor` exige terminal interativo).

## Estrutura

| Caminho | Conteudo |
|---|---|
| `src/main.cpp` | Rede Wi-Fi (AP), leitura e publicador DDS |
| `src/adc_rms.*` | Amostragem e RMS de sinal AC no ADC1 (comum aos sensores) |
| `src/sensor_corrente.*` | Corrente RMS do modulo ZMCT103C (GPIO34) |
| `src/sensor_tensao.*` | Tensao RMS do modulo ZMPT101B (GPIO35, em validacao) |
| `src/teste/sensor_teste.cpp` | Firmware de teste: sinal dos dois sensores no serial (`-e teste_sensor`) |
| `src/credenciais.h.example` | Modelo do nome/senha da rede criada |
| `lib/StreetLightDDS` | Topico DDS (igual na branch da CYD) |
| `lib/embeddedRTPS`, `lib/MicroCDR` | Copias das bibliotecas (ver "embeddedRTPS na ESP32") |

## Compilar e gravar

```sh
cp src/credenciais.h.example src/credenciais.h   # nome/senha da rede do poste
pio run -e medidor -t upload --upload-port /dev/ttyUSB0
pio device monitor
```

## embeddedRTPS na ESP32

Copia do commit `2932c64`, com as adaptacoes (marcadas com `[ESP32]` ou em arquivos proprios):

- `include/rtps/config.h` e `src/config_esp32.cpp`: IP definido em tempo de execucao (DHCP),
  GUID aleatorio, pilhas em bytes e prioridades abaixo da task do lwIP.
- `include/esp32_compat/`: redireciona `FreeRTOS.h`/`semphr.h` para `freertos/...` do ESP-IDF.
- `src/communication/UdpDriver.cpp`: compatibilidade com o lwIP dual-stack (IPv4+IPv6) do ESP-IDF.
- `src/rtps.cpp` removido (inicializacao de lwIP para Linux/Windows).
