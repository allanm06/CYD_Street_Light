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
(`src/sensor_corrente.*`), e a **tensao** do modulo ZMPT101B (VCC, OUT, GND, GND) no
GPIO35 (`src/sensor_tensao.*`); as duas vao no topico DDS. Para ver o sinal dos
sensores em tempo real no serial: `pio run -e teste_sensor -t upload`.

### Ligacao

Monte **exatamente** assim: as calibracoes ja incluem esses resistores. Mudar, tirar ou
acrescentar um resistor muda a escala e exige recalibrar.

```
Corrente (ZMCT103C / HW-670)         Tensao (ZMPT101B)
  VCC -- 5V                            VCC -- 5V
  GND -- GND                           GND -- GND   (os dois GND do modulo sao o mesmo)
  OUT --[10k]--+-- GPIO34              OUT --[10k]-- GPIO35   (sem resistor ao GND)
               +--[10k]-- GND          L / N -- rede 127 V    (CUIDADO: tensao de rede)
```

- **Divisor da corrente (10k/10k)**: reduz o sinal a 1/2, entao com o modulo em 5 V o
  pino nao passa de ~2,5 V. Os dois resistores precisam ser iguais (de preferencia 1 %):
  a proporcao entra na calibracao.
- **10k da tensao**: sem resistor ao GND ele nao muda a escala; so limita a corrente para
  dentro do pino se o OUT passar de 3,3 V. Nao acrescente um resistor ao GND aqui.

Se um dos sensores saturar o ADC, a medicao daquele segundo **nao e publicada** (nem a
outra grandeza) e o motivo aparece no serial; assim nunca sai um valor errado.

### Sensor de tensao ZMPT101B

**Validado** com o firmware `teste_sensor` (VCC 5 V, OUT --10k-- GPIO35, trimpot na posicao atual):

| Teste | Resultado |
|---|---|
| Sem rede | media ~2560 mV (bias), ruido ~11-12 mV RMS (~9 V convertido) -> reporta 0 V |
| Com rede | senoide limpa 2290-2830 mV, ~174,5 mV RMS, sem saturar (folga ate 3100 mV ~ 140 V) |
| Calibracao | protoboard: multimetro 125,5 V -> 719,2. Placa soldada, `medidor` com Wi-Fi: lia 130 V com o multimetro em 125 V -> `TENSAO_FATOR_V_POR_V = 691.5` |
| Limite de zero | `TENSAO_MINIMA_V = 30`: abaixo disso reporta 0 (margem sobre o ruido) |

Ligacao em "Ligacao" acima (monte com a tomada desligada). Em 5 V o OUT fica em volta
de ~2,5 V e, com ganho alto no trimpot, passa de 3,3 V.

Roteiro de validacao / recalibracao (`pio run -e teste_sensor -t upload`, linha `tensao` no serial):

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
| Faixa | Com o ganho atual do trimpot: ~1,6 V de pico por A no pino (depois do divisor), ou seja, ate **~1,9 A**. Acima disso o ADC satura e a leitura e descartada. Para mais corrente, baixe o ganho no trimpot e recalibre. |
| Correntes pequenas | Abaixo de ~150 mV o ADC da ESP32 nao distingue nada de 0 V: correntes abaixo de **~0,1 A** perdem precisao (saem menores que o real) e abaixo de 0,02 A sao reportadas como 0. A lampada LED de 9 W (~0,07-0,10 A) le ~0,07 A; para cargas pequenas, passe o fio 2-3 voltas pelo furo do TC e divida o fator pelo numero de voltas. |
| Meio ciclo | O OUT do modulo oscila em volta de 0 V e a ESP32 so le o semiciclo positivo. O RMS e calculado assumindo onda simetrica (senoide); cargas com corrente distorcida (fontes chaveadas, LED com driver barato) podem dar erro. |
| Calibracao | `CORRENTE_FATOR_A_POR_V = 0.939`, feita na placa soldada (divisor 10k/10k) com ferro de solda 25 W / 127 V nominal (~0,197 A <-> 209,7 mV RMS no pino), sem alicate amperimetro: erro de alguns %, conforme a tensao real da rede. Recalibre multiplicando o fator por `I_real / I_lido`. |
| Tensao no pino | O divisor 10k/10k limita o pino a ~2,5 V com o OUT em 5 V. Sem o divisor, corrente muito acima da faixa pode danificar o GPIO34. |
| Pino | Precisa ser ADC1 (GPIO32-39): o ADC2 nao funciona com o Wi-Fi ligado. |

### Outras limitacoes

- **Sem potencia real / fator de potencia**: tensao e corrente sao lidas em momentos
  diferentes e a corrente so tem o semiciclo positivo; so da para publicar os RMS.
- **Rede fixa em 60 Hz** (`REDE_HZ` em `src/adc_rms.h`). Em rede de 50 Hz a janela
  deixa de ter ciclos inteiros e a leitura oscila.
- **Leitura bloqueante**: tensao e corrente ocupam o `loop()` por ~167 ms cada (10 ciclos),
  ~333 ms a cada segundo. O Wi-Fi e o DDS rodam em outras tasks e nao sao afetados.
- **Um poste por medidora**: `POSTE_ID` fixo em `src/main.cpp`; a rede aceita ate 4 clientes.

## Peculiaridades

- **Wi-Fi gera ruido nos sensores**: com a potencia padrao (~20 dBm) o ruido da tensao
  sem rede chegava a ~50 mV RMS no pino (~35 V convertido) contra ~5 mV sem Wi-Fi. Por isso
  o AP transmite com `AP_POTENCIA_TX = WIFI_POWER_8_5dBm` (`src/main.cpp`): sem rede a
  leitura fica em 0 V e, com rede, a tensao varia ~2-3 V entre leituras (suficiente aqui).
  Se a CYD nao alcancar a medidora, suba para 11 ou 13 dBm. Para mais precisao: capacitor
  ceramico de 10 nF do GPIO ao GND em cada sensor (nao use 100 nF ou mais: atenua os 60 Hz).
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
| `src/sensor_tensao.*` | Tensao RMS do modulo ZMPT101B (GPIO35) |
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
