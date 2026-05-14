#include <WiFi.h>
#include <PubSubClient.h>
#include <SPI.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_BMP280.h>

// -------- WIFI --------
const char* ssid = "Cami";
const char* password = "12345678";

// -------- MQTT --------
const char* mqtt_server = "broker.emqx.io";
const int mqtt_port = 1883;

// 🔥 TODOS EN GRUPO 10
const char* topic_pot  = "instrumentacion/grupo10/potenciometro";
const char* topic_led  = "instrumentacion/grupo10/control";
const char* topic_temp = "instrumentacion/grupo10/temperatura";
const char* topic_pres = "instrumentacion/grupo10/presion";

// -------- PINES --------
const int pinLED = 2;
const int pinPot = 34;

// -------- SPI BMP280 --------
#define BMP_SCK  18
#define BMP_MISO 19
#define BMP_MOSI 23
#define BMP_CS   5

Adafruit_BMP280 bmp(BMP_CS, BMP_MOSI, BMP_MISO, BMP_SCK);

WiFiClient espClient;
PubSubClient client(espClient);

unsigned long tiempoAnterior = 0;
const long intervalo = 2000;

// -------- WIFI --------
void setup_wifi() {
  Serial.print("Conectando WiFi...");
  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("\n✅ WiFi conectado");
  Serial.print("IP: ");
  Serial.println(WiFi.localIP());
}

// -------- CALLBACK --------
void callback(char* topic, byte* payload, unsigned int length) {

  String mensaje = "";

  for (int i = 0; i < length; i++) {
    mensaje += (char)payload[i];
  }

  Serial.print("Mensaje recibido: ");
  Serial.println(mensaje);

  if (mensaje == "1") {
    digitalWrite(pinLED, HIGH);
    Serial.println("LED ENCENDIDO");
  }
  else if (mensaje == "0") {
    digitalWrite(pinLED, LOW);
    Serial.println("LED APAGADO");
  }
}

// -------- RECONEXIÓN --------
void reconnect() {
  while (!client.connected()) {
    Serial.print("Conectando MQTT...");

    String clientId = "ESP32_" + String(random(0xffff), HEX);

    if (client.connect(clientId.c_str())) {
      Serial.println("✅ MQTT conectado");

      client.subscribe(topic_led);

    } else {
      Serial.print("❌ Error: ");
      Serial.println(client.state());
      delay(3000);
    }
  }
}

// -------- SETUP --------
void setup() {

  Serial.begin(115200);

  pinMode(pinLED, OUTPUT);
  digitalWrite(pinLED, LOW);

  setup_wifi();

  client.setServer(mqtt_server, mqtt_port);
  client.setCallback(callback);

  // -------- BMP280 --------
  if (!bmp.begin()) {
    Serial.println("❌ BMP280 NO DETECTADO");
    while (1);
  }

  Serial.println("✅ BMP280 OK");
}

// -------- LOOP --------
void loop() {

  if (!client.connected()) {
    reconnect();
  }

  client.loop();

  if (millis() - tiempoAnterior > intervalo) {

    tiempoAnterior = millis();

    // -------- POT --------
    int pot = analogRead(pinPot);
    client.publish(topic_pot, String(pot).c_str());

    // -------- BMP --------
    float temp = bmp.readTemperature();
    float pres = bmp.readPressure() / 100.0;

    client.publish(topic_temp, String(temp).c_str());
    client.publish(topic_pres, String(pres).c_str());

    // -------- DEBUG --------
    Serial.print("Pot: "); Serial.println(pot);
    Serial.print("Temp: "); Serial.println(temp);
    Serial.print("Pres: "); Serial.println(pres);
  }
}