# MQTT

Broker público: `broker.hivemq.com`, porta 1883 (sem TLS, apenas para fins didáticos).
Os tópicos usam o prefixo `airguard-upm/` para evitar colisão com outros usuários do broker público.
Há um conjunto de tópicos para cada sala (`sala1`, `sala2`).

| Tópico | Direção | QoS / retenção |
|---|---|---|
| `airguard-upm/<sala>/telemetria` | sala → Node-RED | QoS 0 |
| `airguard-upm/<sala>/status` | sala → todos | retido (Last Will `offline`) |
| `airguard-upm/<sala>/comando` | Node-RED → sala | QoS 1, retido |
| `airguard-upm/<sala>/estado` | sala → Node-RED | retido |

Exemplo de telemetria:

```json
{"temperatura":24.0,"umidade":40.0,"gas":2762,"ts":1795137930}
```

Teste manual pelo HiveMQ Web Client (https://www.hivemq.com/demos/websocket-client/): assine `airguard-upm/#` e publique `ON` ou `OFF` em `airguard-upm/sala1/comando`.
