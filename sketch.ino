
#define BLYNK_PRINT Serial

#define BLYNK_TEMPLATE_ID "TMPL58DEQGadl"
#define BLYNK_TEMPLATE_NAME "HealthMonitoring"
#define BLYNK_AUTH_TOKEN "2d4WhCxJmQaIbzUtdYFKScNkyuiYoCMZ"


#include <WiFi.h>
#include <HTTPClient.h>
#include <BlynkSimpleEsp32.h>
#include <OneWire.h>
#include <DallasTemperature.h>


char ssid[] = "Wokwi-GUEST";
char pass[] = "";


const char* server = "http://api.thingspeak.com/update";
String apiKey = "R8KXYC4JTVBSEU63";


const int HEART_RATE_PIN = 34; // Heart rate sensor / potentiometer
const int ONE_WIRE_BUS   = 4;  // DS18B20 temperature sensor
const int ALERT_LED      = 2;  // Onboard LED


OneWire oneWire(ONE_WIRE_BUS);
DallasTemperature tempSensor(&oneWire);
BlynkTimer timer;


int heartRate;
float bodyTemp;


bool ledState = false;
unsigned long previousMillis = 0;
const long blinkInterval = 500; // milliseconds


String classifyHealth(int hr, float temp) {
  if (hr > 110 || temp > 38.0) {
    return "CRITICAL";
  } else if (hr > 95 || temp > 37.5) {
    return "WARNING";
  } else {
    return "NORMAL";
  }
}


void sendHeartRateToThingSpeak(int hr) {
  if (WiFi.status() == WL_CONNECTED) {
    HTTPClient http;
    String url = String(server) + "?api_key=" + apiKey + "&field1=" + String(hr);
    http.begin(url);
    int httpResponseCode = http.GET();
    if (httpResponseCode > 0) {
      Serial.print("ThingSpeak Update OK, Code: ");
      Serial.println(httpResponseCode);
    } else {
      Serial.print("ThingSpeak Error, Code: ");
      Serial.println(httpResponseCode);
    }
    http.end();
  }
}


void readAndSendHealthData() {
  // Heart Rate
  heartRate = map(analogRead(HEART_RATE_PIN), 0, 4095, 60, 140);

  // Temperature
  tempSensor.requestTemperatures();
  bodyTemp = tempSensor.getTempCByIndex(0);

  // Health Classification
  String healthStatus = classifyHealth(heartRate, bodyTemp);

  // Send to ThingSpeak
  sendHeartRateToThingSpeak(heartRate);

  // Alert LED Logic
  if (healthStatus == "CRITICAL") {
    unsigned long currentMillis = millis();
    if (currentMillis - previousMillis >= blinkInterval) {
      previousMillis = currentMillis;
      ledState = !ledState;
      digitalWrite(ALERT_LED, ledState);
    }
    Serial.println("CRITICAL Patient requires immediate attention!");
  } else if (healthStatus == "WARNING") {
    digitalWrite(ALERT_LED, HIGH); // steady ON for WARNING
    Serial.println("WARNING: Patient may need attention.");
  } else {
    digitalWrite(ALERT_LED, LOW);  // OFF for NORMAL
    Serial.println("Patient is stable.");
  }

  // Serial Output
  Serial.println("Heart Rate: " + String(heartRate) + " BPM");
  Serial.println("Temperature: " + String(bodyTemp) + " °C");
  Serial.println("\n");
}


void setup() {
  Serial.begin(115200);

  pinMode(ALERT_LED, OUTPUT);
  tempSensor.begin();

  // Connect to WiFi
  Serial.print("Connecting to WiFi");
  WiFi.begin(ssid, pass);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi Connected");

  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass);
  timer.setInterval(2000L, readAndSendHealthData);
}


void loop() {
  Blynk.run();
  timer.run();
}
