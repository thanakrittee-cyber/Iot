
#include <Arduino.h>
#include <PubSubClient.h>
#include <WiFi.h>
#include <DHT.h>

// กำหนดขาอุปกรณ์
#define DHT_PIN 12
#define DHT_TYPE DHT22
#define GREEN_LED 26

// เริ่มต้น DHT Sensor
DHT dht(DHT_PIN, DHT_TYPE);

// ตั้งค่า WiFi
const char *ssid = "Wokwi-GUEST";
const char *password = "";

// ตั้งค่า MQTT
WiFiClient wifiClient;

const char *mqttServer = "broker.hivemq.com";
const int mqttPort = 1883;
const char *mqttUser = "";
const char *mqttPassword = "";
const char *topic_pub = "iot6767/kukps";

PubSubClient mqttClient(wifiClient);


unsigned long lastReadTime = 0;
const unsigned long READ_INTERVAL = 5000;
void testMQTTConnection()
{
  IPAddress brokerIP;

  Serial.println("Testing DNS...");

  if (WiFi.hostByName(mqttServer, brokerIP))
  {
    Serial.print("Broker IP: ");
    Serial.println(brokerIP);
  }
  else
  {
    Serial.println("DNS Failed!");
    return;
  }

  Serial.println("Testing TCP...");

  WiFiClient testClient;

  if (testClient.connect(brokerIP, mqttPort))
  {
    Serial.println("TCP Connection Successful!");
    testClient.stop();
  }
  else
  {
    Serial.println("TCP Connection Failed!");
  }
}
void setup_wifi()
{
  delay(10);

  Serial.println();
  Serial.print("Connecting to ");
  Serial.println(ssid);

  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED)
  {
    delay(500);
    Serial.print(".");
  }

  Serial.println();
  Serial.println("WiFi connected");
  Serial.println(WiFi.localIP());
}
void reconnectMQTT()
{
  while (!mqttClient.connected())
  {

    Serial.println("Attempting MQTT connection...");

    String clientId = "ESP32Publisher-" + String(millis());
    Serial.print("MQTT State: ");
    Serial.println(mqttClient.state());

    Serial.print("WiFi Status: ");
    Serial.println(WiFi.status());

    Serial.print("WiFi IP: ");
    Serial.println(WiFi.localIP());
    if (mqttClient.connect(clientId.c_str(), mqttUser, mqttPassword))
    {
      Serial.println("MQTT Connected");
    }
    else
    {
      Serial.print("Failed, rc=");
      Serial.println(mqttClient.state());
      delay(5000);
    }
  }
}
void readAndPublish()
{
  digitalWrite(GREEN_LED, HIGH);

  delay(500);

  float temperature = dht.readTemperature();
  float humidity = dht.readHumidity();

  digitalWrite(GREEN_LED, LOW);

  if (isnan(temperature) || isnan(humidity))
  {
    Serial.println("Failed to read from DHT sensor!");
    return;
  }
  String publishMessage =
      "{\"temperature\":" + String(temperature, 1) +
      " | \"humidity\":" + String(humidity, 1) + "}";

  Serial.println("Temperature: " + String(temperature) + " C");
  Serial.println("Humidity: " + String(humidity) + " %");

  Serial.println("Publishing: " + publishMessage);

  if (mqttClient.publish(topic_pub, publishMessage.c_str()))
  {
    Serial.println("Message Published Successfully");
  }
  else
  {
    Serial.println("Publish Failed");
  }
  Serial.println("-------------------------");
}

void setup()
{

  Serial.begin(115200);

  // กำหนดสถานะ LED
  pinMode(GREEN_LED, OUTPUT);
  digitalWrite(GREEN_LED, LOW);

  // เริ่มต้น DHT
  dht.begin();

  // เชื่อมต่อ WiFi
  setup_wifi();

  testMQTTConnection();
  // ตั้งค่า MQTT
  mqttClient.setServer(mqttServer, mqttPort);
}

void loop()
{
  if (!mqttClient.connected())
  {
    reconnectMQTT();
  }
  mqttClient.loop();
  if (millis() - lastReadTime >= READ_INTERVAL)
  {
    lastReadTime = millis();
    readAndPublish();
  }
}