# Conectividade: protótipo x implementação real

## No protótipo
Os dispositivos simulados no Wokwi se conectam por **Wi-Fi** à rede virtual `Wokwi-GUEST` (aberta, sem senha), usam o broker público HiveMQ na porta 1883 (sem criptografia) e o endereço IP é atribuído por DHCP. Isso é suficiente para demonstrar o fluxo de dados, mas não é adequado para produção.

## Em uma implementação real (ambientes internos de um prédio ou campus)
| Aspecto | Protótipo | Implementação real |
|---|---|---|
| Rede | Wi-Fi virtual aberta | Wi-Fi 2,4 GHz (ESP32) em uma **rede/VLAN exclusiva para IoT**, com WPA2/WPA3 (ou WPA2-Enterprise, se for rede corporativa/acadêmica) |
| Credenciais | Fixas no código | **Provisionamento** pelo usuário (portal cativo/WiFiManager ou BLE), sem senha no código |
| Endereçamento | DHCP | DHCP com reserva de IP por MAC (ou IP fixo) para facilitar a gestão |
| Alternativa cabeada | — | **Ethernet/PoE** (ex.: ESP32 com W5500 ou LAN8720) onde o sinal Wi-Fi é fraco ou a rede é crítica; o PoE também resolve a alimentação |
| Mensageria | MQTT sem TLS (porta 1883), broker público | **MQTT sobre TLS** (porta 8883) com usuário/senha ou certificado de cliente, em broker privado (ex.: HiveMQ Cloud, Mosquitto ou EMQX) |
| Robustez | Reconexão simples | Reconexão com *backoff*, watchdog, buffer local de leituras durante quedas e sincronização de horário (NTP) |
| Gateway local | Não há | Opcional: broker local (Mosquitto) na rede do prédio, com *bridge* para a nuvem, que mantém o controle do exaustor mesmo sem Internet |

## Se o Wi-Fi não for a melhor opção
- **Locais sem cobertura Wi-Fi (porões, galpões, áreas externas amplas):** usar **LoRaWAN**, com baixo consumo e longo alcance. Os dispositivos enviam pacotes pequenos a um gateway LoRaWAN, que os repassa ao servidor de rede e este ao broker MQTT. Como o ar interno muda devagar, enviar a cada poucos minutos é suficiente.
- **Locais isolados, sem infraestrutura de rede:** **NB-IoT ou LTE-M** (rede celular), com cartão SIM no dispositivo.
- **Muitos sensores em um mesmo prédio:** **Zigbee ou Thread/BLE mesh** com um gateway que converte para MQTT.

## Segurança do atuador
Em uma instalação real, o módulo relé comuta a alimentação do exaustor (127/220 V) e deve ser dimensionado para a corrente do motor (com contator, se necessário), instalado em caixa isolada e protegido por fusível/disjuntor, seguindo as normas elétricas.
