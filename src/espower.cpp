// #include "ESP8266WiFi.h"
#include "WiFiClient.h"
#include <Arduino.h>
#include <PubSubClient.h>
#include <WiFiManager.h>
#include <cstdlib>

#define BAUD_RATE 115200
#define BUFFER_SIZE 4096
#define BROKER_PORT 1883

char buffer[BUFFER_SIZE];
PubSubClient *mqttClient;
WiFiClient wifi;

void connectToWifiOrDie();
int readData();
void publish(char *data);
void reconnectToBroker();

void setup() {
  Serial.begin(BAUD_RATE, SERIAL_8N1, SerialMode::SERIAL_RX_ONLY, 1, true);
  Serial.setRxBufferSize(8 * 1024);
  Serial.setDebugOutput(false);

  pinMode(LED_BUILTIN, OUTPUT);
  digitalWrite(LED_BUILTIN, HIGH);
  connectToWifiOrDie();

  mqttClient = new PubSubClient(wifi);
  mqttClient->setServer("192.168.129.196", BROKER_PORT);

  reconnectToBroker();
}

void loop() {
  int dataLength = readData();
  buffer[dataLength] = '\0';
  Serial.print("READ ");
  Serial.print(dataLength, DEC);
  Serial.println(" BYTES:");
  Serial.write(buffer, dataLength);
  publish(buffer);
}

void connectToWifiOrDie() {
  WiFiManager wm;
  wm.setConfigPortalTimeout(180);

  // Used to reset wifi params
  // wm.resetSettings();

  bool res = wm.autoConnect();
  Serial.println("[INFO] Trying to connect to WiFi network");
  if (!res) {
    Serial.println("[ERR] Failed to connect to WiFi network");
    ESP.restart();
  } else {
    Serial.println("[INFO] Connected !");
  }
}

void reconnectToBroker() {
  while (!mqttClient->connected()) {
    // TODO: last will message
    mqttClient->connect("bubulle", "mqtt_user", "mqtt_password"
                        /* , statusTopic, 0, false, "dead"*/
    );
    delay(5000);
  }
  mqttClient->setBufferSize(BUFFER_SIZE);
}

int readData() {
  int nBytes = 0;

  // Wait until start of transmission
  int started = 0;
  while (started == 0) {
    if (Serial.available() > 0) {
      char c = Serial.read();
      Serial.print(c);
      if (c == '/') {
        started = 1;
      }
      delay(10);
    }
  }

  // Transmission started, reading until '!'
  digitalWrite(LED_BUILTIN, LOW);

  buffer[nBytes++] = '/';
  char current = '\0';
  for (; nBytes < BUFFER_SIZE - 1 && current != '!'; nBytes++) {
    // Waiting data to be available
    while (Serial.available() == 0) {
      delay(10);
    }

    // Pushing data into buffer
    current = Serial.read();
    buffer[nBytes] = current;
  }

  digitalWrite(LED_BUILTIN, HIGH);
  return nBytes;

  // TODO: Read CRC and validates. for now this will be discarded
}

void publish(char *data) { mqttClient->publish("esp8266", data); }
