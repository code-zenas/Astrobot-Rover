//----------------------------------------Include the NodeMCU ESP8266 Library
#include <ESP8266WiFi.h>
//----------------------------------------
#include "DHT.h"  //--> Include the DHT Sensor Library 
#define DHTTYPE DHT11 //--> Defines the type of DHT sensor used (DHT11, DHT21, and DHT22), in this project the sensor used is DHT11.

#define LEDonBoard 2  //--> Defining an On Board LED, used for indicators when the process of connecting to a wifi router

String apiKey = "TIQ9TCWCFMGSHLZM"; //--> Enter your Write API key from ThingSpeak

//----------------------------------------SSID and Password of your WiFi router
const char* ssid = "Kavya_School";
const char* password = "Kavya_School";
//----------------------------------------
//----------------------------------------ThingSpeak Server
const char* server = "api.thingspeak.com";
//----------------------------------------

const int DHTPin = D1;
const int SoilMoisturePin = A0;
const int UVPin = D2;  

DHT dht(DHTPin, DHTTYPE); //--> Initialize DHT sensor, DHT dht(Pin_used, Type_of_DHT_Sensor);
int soilMoistureValue = 0;

WiFiClient client;

void setup() {
  // put your setup code here, to run once:
  Serial.begin(9600);
  delay(500);
  dht.begin();  //--> Start reading DHT11 sensors
  delay(500);
  
  WiFi.begin(ssid, password); //--> Connect to your WiFi router
  Serial.println("");
    
  pinMode(LEDonBoard, OUTPUT); //--> On Board LED port Direction output
  digitalWrite(LEDonBoard, HIGH); //--> Turn off Led On Board
  
  //----------------------------------------Wait for connection
  Serial.print("Connecting");
  while (WiFi.status() != WL_CONNECTED) {
    Serial.print(".");
    //----------------------------------------Make the On Board Flashing LED on the process of connecting to the wifi router.
    digitalWrite(LEDonBoard, LOW);
    delay(250);
    digitalWrite(LEDonBoard, HIGH);
    delay(250);
    //----------------------------------------
  }
  //----------------------------------------
  digitalWrite(LEDonBoard, HIGH); //--> Turn off the On Board LED when it is connected to the wifi router.
  //----------------------------------------If connection successful show IP address in serial monitor
  Serial.println("");
  Serial.print("Successfully connected to : ");
  Serial.println(ssid);
}

void loop() {
  // put your main code here, to run repeatedly:
  float h = dht.readHumidity();
  float t = dht.readTemperature();
  float i = dht.computeHeatIndex();
  float s = readSoilMoisture();
  float uv = readUVSensor();  // Read UV sensor data
      
  if (isnan(h) || isnan(t) || isnan(i) || isnan(s) || isnan(uv)) {
    Serial.println("Failed to read from sensors!");
    return;
  }

  if (client.connect(server, 80))  {  
    String postStr = apiKey;
    postStr +="&field1=";
    postStr += String(t);
    postStr +="&field2=";
    postStr += String(h);
    postStr +="&field3=";
    postStr += String(i);
    postStr +="&field4=";
    postStr += String(s);
    postStr +="&field5=";
    postStr += String(uv);

    postStr += "\r\n\r\n";
 
    client.print("POST /update HTTP/1.1\n");
    client.print("Host: api.thingspeak.com\n");
    client.print("Connection: close\n");
    client.print("X-THINGSPEAKAPIKEY: "+apiKey+"\n");
    client.print("Content-Type: application/x-www-form-urlencoded\n");
    client.print("Content-Length: ");
    client.print(postStr.length());
    client.print("\n\n");
    client.print(postStr);
 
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
  client.stop();
  Serial.println("Waiting...");

  // thingspeak needs minimum 15 sec delay between updates
  //----------------------------------------The on-board blinks as an indicator that the program is running.
  digitalWrite(LEDonBoard, LOW);
  delay(250);
  digitalWrite(LEDonBoard, HIGH);
  delay(750);
  //----------------------------------------
}

float readSoilMoisture() {
  int soilMoistureValue = analogRead(SoilMoisturePin);
  soilMoistureValue = constrain(soilMoistureValue, 400, 1023); // keep the range 400 to 1023
  float percentage = map(soilMoistureValue, 400, 1023, 0, 100); // mapping the range to 0-100
  return percentage;
}

float readUVSensor() {
  int uvLevel = averageAnalogRead(UVPin);
  int refLevel = averageAnalogRead(A0);

  // Use the 3.3V power pin as a reference to get a very accurate output value from the sensor
  float outputVoltage = 3.3 / refLevel * uvLevel;

  // Convert the voltage to a UV intensity level
  float uvIntensity = mapfloat(outputVoltage, 0.99, 2.8, 0.0, 15.0);

  // Map UV intensity to percentage scale
  int uvPercentage = map(uvIntensity, 0.0, 15.0, 0, 100);

  Serial.print("UV Percentage: ");
  Serial.print(uvPercentage);
  Serial.print("%");

  // Display condition based on UV percentage
  if (uvPercentage < 30) {
    Serial.println(" - Low UV Radiation");
  } else if (uvPercentage < 70) {
    Serial.println(" - Moderate UV Radiation");
  } else {
    Serial.println(" - High UV Radiation");
  }

  return uvPercentage;
}

// Takes an average of readings on a given pin
// Returns the average
int averageAnalogRead(int pinToRead) {
  byte numberOfReadings = 8;
  unsigned int runningValue = 0;

  for (int x = 0; x < numberOfReadings; x++)
    runningValue += analogRead(pinToRead);
  runningValue /= numberOfReadings;

  return runningValue;
}

float mapfloat(float x, float in_min, float in_max, float out_min, float out_max) {
  return (x - in_min) * (out_max - out_min) / (in_max - in_min) + out_min;
}
