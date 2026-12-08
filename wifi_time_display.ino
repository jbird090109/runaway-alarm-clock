#include <WiFi.h>
#include "time.h"
#include <Wire.h>
#include "Adafruit_LEDBackpack.h"

const char* ssid     = "JJ2.0";   
const char* password = "YOUR_PASSWORD";

const char* ntpServer = "pool.ntp.org";
const long  gmtOffset_sec = -28800;   
const int   daylightOffset_sec = 0;  

Adafruit_7segment display = Adafruit_7segment();

void setup() {
  Serial.begin(115200);
  display.begin(0x70);

  WiFi.begin(ssid, password);
  Serial.print("Connecting");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi connected.");


  configTime(gmtOffset_sec, daylightOffset_sec, ntpServer);
  struct tm timeinfo;
  while (!getLocalTime(&timeinfo)) {
    Serial.println("Waiting for time...");
    delay(500);
  }
  Serial.println("Time received.");

 
  WiFi.disconnect(true);
  WiFi.mode(WIFI_OFF);
}

void loop() {
  struct tm timeinfo;
  if (!getLocalTime(&timeinfo)) {
    Serial.println("Failed to obtain time");
    delay(1000);
    return;
  }

  int hour   = timeinfo.tm_hour;
  int minute = timeinfo.tm_min;
  int second = timeinfo.tm_sec;


  display.writeDigitNum(0, hour / 10);
  display.writeDigitNum(1, hour % 10);
  display.writeDigitNum(3, minute / 10);
  display.writeDigitNum(4, minute % 10);
  display.drawColon(second % 2 == 0);
  display.writeDisplay();

  delay(200);
}