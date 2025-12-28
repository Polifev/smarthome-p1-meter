#include "WiFiClient.h"
#include <Arduino.h>
#include <ESP8266WiFi.h>

#define BAUD_RATE 115200
#define BUFFER_SIZE 4096

#define WIFI_SSID "VOO-PLEFEVRE"
#define WIFI_PSK "$2612Home$"

#define TCP_MAX_CLIENT 10
#define TCP_PORT 6969

IPAddress local_ip(10, 140, 40, 198);
IPAddress gateway(10, 140, 40, 1);
IPAddress subnet(255, 255, 255, 0);
IPAddress dns1(8, 8, 8, 8);
IPAddress dns2(8, 8, 8, 4);

char buffer[BUFFER_SIZE];

WiFiClient tcpClients[TCP_MAX_CLIENT];
WiFiServer tcpServer(6969);

void connectToWiFiOrDie();
int readData();

void setup() {
    // Setup serial receiver
    Serial.begin(BAUD_RATE, SERIAL_8N1, SerialMode::SERIAL_RX_ONLY, 1, true);
    Serial.setRxBufferSize(8 * 1024);
    Serial.setDebugOutput(false);

    // Setup LED
    pinMode(LED_BUILTIN, OUTPUT);

    // Connect to WiFi
    connectToWiFiOrDie();

    // Start TCP server
    tcpServer.begin();
}

void loop() {
    // TCP check for new clients
    if (tcpServer.hasClient()) {
        for (int i = 0; i < TCP_MAX_CLIENT; i++) {
            if (!tcpClients[i] || !tcpClients[i].connected()) {
                // replace it
                if (tcpClients[i]) {
                    tcpClients[i].stop();
                }

                tcpClients[i] = tcpServer.accept();
                break;
            }
        }

        // Reject if no more space in buffer
        WiFiClient rejectedClient = tcpServer.accept();
        if (rejectedClient) {
            rejectedClient.stop();
        }
    }

    // Reading serial input
    int dataLength = readData();
    buffer[dataLength] = '\0';

    // Send packets to each client
    for (int i = 0; i < TCP_MAX_CLIENT; i++) {
        if (tcpClients[i] && tcpClients[i].connected()) {
            tcpClients[i].print(buffer);
        }
    }
}

// 2 seconds of WiFi blinking
void blinkWiFiSequence() {
    // Quick flashes
    for (int i = 0; i < 5; i++) {
        delay(200);
        digitalWrite(LED_BUILTIN, LOW);
        delay(200);
        digitalWrite(LED_BUILTIN, HIGH);
    }
}

void connectToWiFiOrDie() {
    // Configure
    if (!WiFi.config(local_ip, gateway, subnet, dns1, dns2)) {
        delay(1000);
        ESP.restart();
    }

    // Connect to WiFi
    WiFi.begin(WIFI_SSID, WIFI_PSK);
    int remainingBlinks = 30;
    while (WiFi.status() != WL_CONNECTED && remainingBlinks > 0) {
        blinkWiFiSequence();
        remainingBlinks--;
    }

    // Check if connected
    if (WiFi.status() != WL_CONNECTED) {
        ESP.restart();
    }
}

int readData() {
    int nBytes = 0;

    // Wait until start of transmission
    int started = 0;
    while (started == 0) {
        if (Serial.available() > 0) {
            char c = Serial.read();
            if (c == '/') {
                started = 1;
            }
        }
        delay(10);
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
}
