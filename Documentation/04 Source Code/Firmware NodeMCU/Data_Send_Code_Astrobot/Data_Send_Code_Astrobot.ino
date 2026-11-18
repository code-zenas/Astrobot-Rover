#include <ESP8266WiFi.h>
#include "DHT.h"

#define DHTTYPE DHT11
#define LEDonBoard 2
String apiKey = "TIQ9TCWCFMGSHLZM";

const char* ssid = "Kavya_School";
const char* password = "Kavya_School";
const char* server = "api.thingspeak.com";

const int DHTPin = D1;
const int SoilMoisturePin = A0;
const int UVPin = D2;

DHT dht(DHTPin, DHTTYPE);
int soilMoistureValue = 0;

WiFiClient client;

// Setup function runs once at the beginning
void setup() {
  Serial.begin(9600);
  delay(500);
  dht.begin();
  delay(500);

  WiFi.begin(ssid, password);
  Serial.println("");

  pinMode(LEDonBoard, OUTPUT);
  digitalWrite(LEDonBoard, HIGH);

  Serial.print("Connecting");

  // Wait for WiFi connection
  while (WiFi.status() != WL_CONNECTED) {
    Serial.print(".");
    digitalWrite(LEDonBoard, LOW);
    delay(250);
    digitalWrite(LEDonBoard, HIGH);
    delay(250);
  }
  digitalWrite(LEDonBoard, HIGH);
  Serial.println("");
  Serial.print("Successfully connected to : ");
  Serial.println(ssid);
}

// Loop function runs repeatedly after setup
void loop() {
  // Read sensor data
  float h = dht.readHumidity();
  float t = dht.readTemperature();
  float i = dht.computeHeatIndex();
  float s = readSoilMoisture();
  float uv = readUVSensor();

  // Check for sensor reading errors
  if (isnan(h) || isnan(t) || isnan(i) || isnan(s) || isnan(uv)) {
    Serial.println("Failed to read from sensors!");
    return;
  }

  // Connect to ThingSpeak and send sensor data
  if (client.connect(server, 80)) {
    String postStr = apiKey;
    postStr += "&field1=";
    postStr += String(t);
    postStr += "&field2=";
    postStr += String(h);
    postStr += "&field3=";
    postStr += String(i);
    postStr += "&field4=";
    postStr += String(s);
    postStr += "&field5=";
    postStr += String(uv);

    postStr += "\r\n\r\n";

    // Prepare and send the HTTP POST request to ThingSpeak
    client.print("POST /update HTTP/1.1\n");
    client.print("Host: api.thingspeak.com\n");
    client.print("Connection: close\n");
    client.print("X-THINGSPEAKAPIKEY: " + apiKey + "\n");
    client.print("Content-Type: application/x-www-form-urlencoded\n");
    client.print("Content-Length: ");
    client.print(postStr.length());
    client.print("\n\n");
    client.print(postStr);

    // Print sensor data to Serial Monitor
    Serial.print("Temperature: ");
    Serial.print(t);
    Serial.print(" °C, Humidity: ");
    Serial.print(h);
    Serial.print(", Heat Index: ");
    Serial.print(i);
    Serial.print(", Soil moisture is: ");
    Serial.print(s);
    Serial.print(", UV Index: ");
    Serial.print(uv);

    Serial.println("%. Send to ThingSpeak.");
  }
  // Disconnect from ThingSpeak
  client.stop();
  Serial.println("Waiting...");

  // Blink the on-board LED as an indicator
  digitalWrite(LEDonBoard, LOW);
  delay(250);
  digitalWrite(LEDonBoard, HIGH);
  delay(750);
}

// Function to read soil moisture
float readSoilMoisture() {
  int soilMoistureValue = analogRead(SoilMoisturePin);
  float percentage = map(soilMoistureValue, 0, 1023, 100, 0);
  return percentage;
}

// Function to read UV sensor
float readUVSensor() {
  int uvValue = analogRead(UVPin);
  float uvPercentage = map(uvValue, 0, 1023, 0, 28);
  
  // Print UV percentage and condition to Serial Monitor
  return uvPercentage;
}
