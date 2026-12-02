// AirGuard IoT - ESP32 no Wokwi (uma sala monitorada e controlada)
// Cada sala tem o MESMO circuito: DHT22 + potenciometro (sensor de gas simulado) + modulo rele (exaustor)
// >>> Para o segundo dispositivo, troque apenas SALA_ID para "sala2" <<<
#include <WiFi.h>
#include <PubSubClient.h>
#include "DHT.h"
#include <time.h>

#define SALA_ID "sala1"

#define DHTPIN  15
#define POTPIN  34
#define RELEPIN 26
#define RELE_ATIVO_ALTO true   // se o rele ligar invertido no Wokwi, troque para false

DHT dht(DHTPIN, DHT22);

const char* ssid   = "Wokwi-GUEST";
const char* broker = "broker.hivemq.com";

String topicoTelem   = String("airguard-upm/") + SALA_ID + "/telemetria";
String topicoStatus  = String("airguard-upm/") + SALA_ID + "/status";
String topicoComando = String("airguard-upm/") + SALA_ID + "/comando";
String topicoEstado  = String("airguard-upm/") + SALA_ID + "/estado";

WiFiClient espClient;
PubSubClient mqtt(espClient);
unsigned long ultimo = 0;
bool releLigado = false;

void setRele(bool ligar) {
  releLigado = ligar;
  digitalWrite(RELEPIN, (ligar == RELE_ATIVO_ALTO) ? HIGH : LOW);
}

void publicaEstado() {
  mqtt.publish(topicoEstado.c_str(), releLigado ? "ON" : "OFF", true);
}

void callback(char* topic, byte* payload, unsigned int len) {
  String m;
  for (unsigned int i = 0; i < len; i++) m += (char)payload[i];
  m.trim();
  m.toUpperCase();
  Serial.println("Comando recebido: " + m);
  if (m == "ON") { setRele(true);  publicaEstado(); }
  else if (m == "OFF") { setRele(false); publicaEstado(); }
}

void conectaWiFi() {
  WiFi.begin(ssid, "", 6);
  while (WiFi.status() != WL_CONNECTED) delay(250);
  Serial.println("Wi-Fi OK");
}

void conectaMQTT() {
  while (!mqtt.connected()) {
    String id = String("airguard-upm-") + SALA_ID + "-" + String(random(0xffff), HEX);
    // Last Will: se o dispositivo cair, o broker publica "offline"
    if (mqtt.connect(id.c_str(), nullptr, nullptr, topicoStatus.c_str(), 1, true, "offline")) {
      mqtt.publish(topicoStatus.c_str(), "online", true);
      mqtt.subscribe(topicoComando.c_str(), 1);
      publicaEstado();
      Serial.println("MQTT OK (" + id + ")");
    } else {
      Serial.print("Falha MQTT, estado: ");
      Serial.println(mqtt.state());
      delay(2000);
    }
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(RELEPIN, OUTPUT);
  setRele(false);
  dht.begin();
  conectaWiFi();
  configTime(-3 * 3600, 0, "pool.ntp.org");
  mqtt.setServer(broker, 1883);
  mqtt.setCallback(callback);
  mqtt.setKeepAlive(60);
}

void loop() {
  if (WiFi.status() != WL_CONNECTED) conectaWiFi();
  if (!mqtt.connected()) {
    Serial.print("Desconectado, estado=");
    Serial.println(mqtt.state());
    conectaMQTT();
  }
  mqtt.loop();

  if (millis() - ultimo >= 10000) {
    ultimo = millis();
    float t = dht.readTemperature();
    float u = dht.readHumidity();
    int gas = analogRead(POTPIN);   // 0-4095
    if (isnan(t) || isnan(u)) { Serial.println("Falha no DHT22"); return; }
    char msg[128];
    snprintf(msg, sizeof(msg),
             "{\"temperatura\":%.1f,\"umidade\":%.1f,\"gas\":%d,\"ts\":%lu}",
             t, u, gas, (unsigned long)time(nullptr));
    bool ok = mqtt.publish(topicoTelem.c_str(), msg);
    Serial.print(ok ? "Publicado: " : "ERRO ao publicar: ");
    Serial.println(msg);
  }
}
