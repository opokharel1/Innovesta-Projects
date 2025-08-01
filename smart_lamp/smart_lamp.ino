
//  mine
#define BLYNK_TEMPLATE_ID "TMPL67bl9vNwn"
#define BLYNK_TEMPLATE_NAME "Smart Lamp"
#define BLYNK_AUTH_TOKEN "AUJ7sSmQahATEFVVLdWqpUSkzr5hRrvy"

// iot club
// #define BLYNK_TEMPLATE_ID "TMPL6QkzDj3S2"
// #define BLYNK_TEMPLATE_NAME "Smart Home"
// #define BLYNK_AUTH_TOKEN "Pv48tOC6iZn0ktD97nWkIT2Wd1kB45VV"


#define LED_PIN 2  // or directly: #define LED_PIN 2

#define BLYNK_PRINT Serial

#include <ESP8266WiFi.h>
#include <BlynkSimpleEsp8266.h>
#include <WiFiManager.h> // WiFi AutoConnect Library
#include <DHT.h>

BlynkTimer timer;

char auth[] = BLYNK_AUTH_TOKEN;

// Pin Mapping for ESP8266 (NodeMCU)
const int pins[] = {D1, D2, D5, D6, D7, D8};
// GPIO Mapping: D1 (GPIO5), D2 (GPIO4), D3 (GPIO0), D4 (GPIO2), D5 (GPIO14), D6 (GPIO12), D7 (GPIO13), D8 (GPIO15)
// const int pinCount = 6; // Total number of pins
const int pinCount = sizeof(pins) / sizeof(pins[0]);

DHT dht(D3, DHT22);

void sendSensor(){
  float h= dht.readHumidity();
  float t= dht.readTemperature();

  if (isnan(h)|| isnan(t)){
    Serial.println("Failed to read from DHT sensor!!!");
    return;
  }
  Blynk.virtualWrite(V6, h);  
  Blynk.virtualWrite(V7, t);
}


void setup() {
  Serial.begin(115200);
  delay(2000);
  Serial.println("Check ESP8266 ");
  pinMode(LED_PIN, OUTPUT);
  dht.begin();

  timer.setInterval(1000L, sendSensor);

  for(int i=0; i<5; i++){
    digitalWrite(LED_PIN, HIGH);
    delay(500);
    digitalWrite(LED_PIN, LOW);
    delay(500);
  }

  // Initialize all pins as OUTPUT
  for (int i = 0; i < pinCount; i++) {
    pinMode(pins[i], OUTPUT);
    digitalWrite(pins[i], LOW); // Ensure all outputs start LOW
  }

  Serial.println("ESP8266 Home Automation System Starting...");
  Serial.println("Type 'reset' in Serial Monitor to clear Wi-Fi settings.");

  // Check if user inputs "reset" in Serial Monitor
  long startTime = millis();
  while (millis() - startTime < 5000) { // Wait for 5 seconds
    if (Serial.available()) {
      String command = Serial.readStringUntil('\n');
      command.trim();
      if (command == "reset") {
        Serial.println("Resetting Wi-Fi settings...");
        WiFiManager wifiManager;
        wifiManager.resetSettings(); // Clear stored Wi-Fi
        delay(1000);
        ESP.restart(); // Restart ESP8266
      }
    }
  }
 
  // Normal Wi-Fi auto-connect
  WiFiManager wifiManager;
  wifiManager.autoConnect("ESP8266-Setup");
  Serial.println("Connected to Wi-Fi");

  Blynk.begin(auth, WiFi.SSID().c_str(), WiFi.psk().c_str());
  Serial.println("Connected to Blynk Cloud");
}

// BLYNK WRITE HANDLER FOR 8 PINS
BLYNK_WRITE(V0) { togglePin(0, param.asInt()); } // D1 (GPIO5)
BLYNK_WRITE(V1) { togglePin(1, param.asInt()); } // D2 (GPIO4)
BLYNK_WRITE(V2) { togglePin(2, param.asInt()); } // D5 (GPIO14)
BLYNK_WRITE(V3) { togglePin(3, param.asInt()); } // D6 (GPIO12)
BLYNK_WRITE(V4) { togglePin(4, param.asInt()); } // D7 (GPIO13) 
BLYNK_WRITE(V5) { togglePin(5, param.asInt()); } // D8 (GPIO15)

void togglePin(int index, int state) {
  digitalWrite(pins[index], state ? HIGH : LOW);
  Serial.print("Pin ");
  Serial.print(pins[index]);
  Serial.print(" (GPIO");
  Serial.print(getGPIOFromD(pins[index])); // Get actual GPIO number
  Serial.print(") set to ");
  Serial.println(state ? "HIGH" : "LOW");
}

// Function to get GPIO number from D-pin
int getGPIOFromD(int dPin) {
  switch (dPin) {
    case D1: return 5;
    case D2: return 4;
    case D5: return 14;
    case D6: return 12;
    case D7: return 13;
    case D8: return 15;
    // case D7: return 13;
    // case D8: return 15;
    default: return -1; // Error case
  }
}

void loop() {
  Blynk.run();
  timer.run();
}
