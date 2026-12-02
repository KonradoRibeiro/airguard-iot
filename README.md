# AirGuard IoT

Monitoramento e controle inteligente da qualidade do ar em ambientes internos.
Projeto da disciplina **Objetos Inteligentes Conectados** (UPM / Mackenzie) — Grupo 04.
Alinhado ao **ODS 11 (Cidades e Comunidades Sustentáveis), meta 11.6** (reduzir o impacto ambiental negativo, com atenção à qualidade do ar).

**Autores:** Konrado Ribeiro, Melissa Rodrigues, Matheus Silva
**Professor:** Wallace Rodrigues de Santana

## Visão geral

O sistema monitora **duas salas**. Cada sala tem um dispositivo ESP32 com o **mesmo circuito**: sensor DHT22 (temperatura e umidade), um potenciômetro que simula o sensor de gás (MQ-135) e um **módulo relé** que aciona o exaustor da sala. Os dados vão por MQTT ao Node-RED, que valida as leituras, estima o CO₂, classifica a qualidade do ar, decide **de forma independente para cada sala** quando acionar o relé e compara com o clima externo (OpenWeather). Os dados são gravados no InfluxDB Cloud e exibidos em dashboards no Grafana Cloud.

```
Sala 1 (ESP32: DHT22 + sensor de gás + relé)  ──┐  MQTT  airguard-upm/sala1/telemetria
Sala 2 (ESP32: DHT22 + sensor de gás + relé)  ──┤  MQTT  airguard-upm/sala2/telemetria
                                                ▼
                                   Broker público HiveMQ  ◄───────────┐
                                                │                      │ MQTT  airguard-upm/<sala>/comando
                                                ▼                      │ (ON/OFF, retido)
                                             Node-RED ── regras R1 a R5┘
                                              │    ▲
                                              │    └── OpenWeather (clima externo)
                                              ▼
                                     InfluxDB Cloud ──► Grafana Cloud (2 dashboards)
```

## Dispositivos (simulados no Wokwi)

Os dois dispositivos são **instâncias do mesmo circuito**, cada uma em uma sala diferente (`sala1` e `sala2`); só muda o identificador `SALA_ID` no código.

| Componente | Pino (ESP32) | Função |
|---|---|---|
| DHT22 | GPIO 15 | Temperatura e umidade |
| Potenciômetro | GPIO 34 (ADC) | Simula o sensor de gás (MQ-135) |
| Módulo relé | GPIO 26 | Aciona o exaustor (em um projeto real, o relé comuta o exaustor) |

Códigos: `AirGuard - Dispositivo 1/sketch.ino` (sala1) e `AirGuard - Dispositivo 2/sketch.ino` (sala2).

## Tópicos MQTT

| Tópico | Direção | Conteúdo |
|---|---|---|
| `airguard-upm/<sala>/telemetria` | sala → Node-RED | JSON `{temperatura, umidade, gas, ts}` a cada 10 s |
| `airguard-upm/<sala>/status` | sala → todos | `online` / `offline` (retido, com Last Will) |
| `airguard-upm/<sala>/comando` | Node-RED → sala | `ON` / `OFF` para o relé (retido, QoS 1) |
| `airguard-upm/<sala>/estado` | sala → Node-RED | `ON` / `OFF`, estado real do relé (retido) |

`<sala>` é `sala1` ou `sala2`.

## Regras de negócio (Node-RED)

- **R1 – Validação:** descarta leituras com campos ausentes, não numéricos ou fora de faixa.
- **R2 – CO₂ estimado:** `CO₂ (ppm) = 400 + gas/4095 × 1600`.
- **R3 – Classificação:** Boa (< 700 ppm), Moderada (700 a 1000), Ruim (> 1000).
- **R4 – Exaustor (por sala):** liga o relé após 3 leituras consecutivas "Ruim"; desliga quando o CO₂ fica abaixo de 800 ppm (histerese).
- **R5 – Contexto externo:** consulta o clima externo (OpenWeather) a cada 10 min; com ar interno ruim e externo ameno (18 a 28 °C), recomenda ventilação natural.

## Banco de dados (InfluxDB Cloud, bucket `airguard`)

- `qualidade_ar_interna`: temperatura, umidade, gas, co2, leituras_ruim, exaustor_on (tags `classe` e `dispositivo` = sala)
- `clima_externo`: temperatura, umidade (tag `descricao`)
- `eventos_atuador`: comando (1/0), co2 (tags `estado` e `dispositivo`)

## Dashboards (Grafana Cloud)

### Monitoramento
![Dashboard Monitoramento](docs/img/dashboard-monitoramento.png)

### Interno x Externo e Ventilação
![Dashboard Interno x Externo e Ventilação](docs/img/dashboard-interno-externo.png)

Os JSON exportados estão em `grafana/`.

## Como executar

1. Abra os dois projetos no Wokwi (cole o código de cada pasta, monte o circuito e o `libraries.txt` com `PubSubClient` e `DHT sensor library`). Rode-os em janelas separadas e visíveis.
2. Instale o Node.js e o Node-RED: `npm install -g node-red` e rode `node-red`.
3. No Node-RED, instale a paleta `node-red-contrib-influxdb` (Menu → Gerenciar paleta).
4. Importe `node-red/flows.json`. Na aba **AirGuard IoT**, configure as variáveis `OPENWEATHER_KEY` e `CIDADE`; no nó de configuração **InfluxDB Cloud**, informe URL, organização, bucket e token. Veja `.env.example`.
5. Implemente (Deploy). Gire o potenciômetro de uma sala até o CO₂ passar de 1000 ppm: após 3 leituras o relé daquela sala é acionado (a outra sala não é afetada).
6. Importe os dashboards de `grafana/` no Grafana Cloud (fonte de dados: InfluxDB, linguagem Flux).

> **Segurança:** nenhuma chave ou token deve ser commitado. Use `.env` (ignorado pelo Git) e mantenha os placeholders no `flows.json`.

## Conexão com a Internet: protótipo x implementação real

O protótipo usa Wi-Fi (exigência do simulador). Em uma implantação real, a conexão deve ser adaptada; veja [docs/conectividade.md](docs/conectividade.md).

## Estrutura do repositório

```
AirGuard - Dispositivo 1/   código do ESP32 da sala 1
AirGuard - Dispositivo 2/   código do ESP32 da sala 2
node-red/                   fluxo exportado (flows.json)
grafana/                    dashboards exportados (JSON)
docs/                       documentação (MQTT, conectividade) e imagens dos dashboards
.env.example                variáveis de ambiente (sem segredos)
```

## Links

- Vídeo de apresentação: https://www.youtube.com/watch?v=K-wyigap5oY
- Wokwi Dispositivo 1 (sala 1): https://wokwi.com/projects/481053124865694721
- Wokwi Dispositivo 2 (sala 2): https://wokwi.com/projects/482209375235890177
