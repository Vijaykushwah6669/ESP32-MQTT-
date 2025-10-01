#include <WiFi.h>
#include <AsyncMqttClient.h>

#define LED_BUILTIN 2

// WiFi credentials
const char* ssid = "TP-Link_474C";
const char* password = "55185295";

// MQTT broker settings
const char* mqtt_server = "broker.hivemq.com";
const int mqtt_port = 1883;
const char* mqtt_topic = "test/topic@747709";

AsyncMqttClient mqttClient;
TimerHandle_t mqttReconnectTimer;
TimerHandle_t aliveTimer;

void connectToWiFi() {
  Serial.print("Connecting to WiFi: ");
  Serial.println(ssid);
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi connected");
  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());
}

void connectToMqtt() {
  Serial.print("Connecting to MQTT broker: ");
  Serial.print(mqtt_server);
  Serial.print(":");
  Serial.println(mqtt_port);
  mqttClient.connect();
}

void onMqttConnect(bool sessionPresent) {
  Serial.println("Connected to MQTT");
  Serial.print("Session present: ");
  Serial.println(sessionPresent);

  uint16_t packetIdSub = mqttClient.subscribe(mqtt_topic, 2);
  Serial.print("Subscribing to topic ");
  Serial.print(mqtt_topic);
  Serial.print(" with packet ID: ");
  Serial.println(packetIdSub);
}

void onMqttDisconnect(AsyncMqttClientDisconnectReason reason) {
  Serial.println("Disconnected from MQTT");
  Serial.print("Reason code: ");
  Serial.println(static_cast<int>(reason)); // Print numeric reason code

  if (WiFi.isConnected()) {
    xTimerStart(mqttReconnectTimer, 0);
  }
}

void onMqttSubscribe(uint16_t packetId, uint8_t qos) {
  Serial.println("Subscribe acknowledged");
  Serial.print("  packetId: ");
  Serial.println(packetId);
  Serial.print("  qos: ");
  Serial.println(qos);
}

void onMqttMessage(char* topic, char* payload, AsyncMqttClientMessageProperties properties, size_t len, size_t index, size_t total) {
  char message[16]; // Large enough for "relayon" or "relayoff"
  if (len >= sizeof(message)) len = sizeof(message) - 1; // Prevent overflow
  strncpy(message, payload, len);
  message[len] = '\0'; // Null-terminate

  Serial.print("Received message on [");
  Serial.print(topic);
  Serial.print("]: ");
  Serial.println(message);

  if (strcmp(message, "relayon") == 0) {
    digitalWrite(LED_BUILTIN, HIGH);
    Serial.println("LED turned ON");
  } else if (strcmp(message, "relayoff") == 0) {
    digitalWrite(LED_BUILTIN, LOW);
    Serial.println("LED turned OFF");
  }
}

void onMqttPublish(uint16_t packetId) {
  Serial.print("Publish acknowledged. packetId: ");
  Serial.println(packetId);
}

void sendAliveMessage() {
  mqttClient.publish(mqtt_topic, 0, false, "alive");
  Serial.println("Sent alive message");
}

void setup() {
  pinMode(LED_BUILTIN, OUTPUT);
  digitalWrite(LED_BUILTIN, LOW);

  Serial.begin(115200);
  Serial.println("Starting ESP32 with AsyncMqttClient...");

  connectToWiFi();

  mqttClient.onConnect(onMqttConnect);
  mqttClient.onDisconnect(onMqttDisconnect);
  mqttClient.onSubscribe(onMqttSubscribe);
  mqttClient.onMessage(onMqttMessage);
  mqttClient.onPublish(onMqttPublish);
  mqttClient.setServer(mqtt_server, mqtt_port);

  mqttReconnectTimer = xTimerCreate("mqttTimer", pdMS_TO_TICKS(2000), pdFALSE, (void*)0, reinterpret_cast<TimerCallbackFunction_t>(connectToMqtt));
  aliveTimer = xTimerCreate("aliveTimer", pdMS_TO_TICKS(10000), pdTRUE, (void*)0, reinterpret_cast<TimerCallbackFunction_t>(sendAliveMessage));

  connectToMqtt();
  xTimerStart(aliveTimer, 0);
}

void loop() {
  delay(10); // Small delay to prevent watchdog issues
}