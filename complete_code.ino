#include <WiFi.h>
#include "time.h"
#include <Wire.h>
#include "Adafruit_LEDBackpack.h"

const char* ssid     = "JJ2.0";   
const char* password = "8587260048";

const char* ntpServer = "pool.ntp.org";
const long  gmtOffset_sec = -28800;   
const int   daylightOffset_sec = 0;  
const int modeButton = A0;
const int hourButton = A1;
const int minButton = A2;
const int buzzer = 13;
int alarmHour = 0;
int alarmMinute = 0;
bool settingAlarm = false;
int lastModeState = LOW;
int alarmSetHour = 0;
int alarmSetMin = 0;
unsigned long modePressStart = 0;
bool holdDone = false;
bool alarmRinging = false;
bool alarmDismissed = false;
bool alarmOn = false; 
const int PWMA = 5;    // left motor speed
const int AIN1 = 6;    // left motor direction
const int AIN2 = 9;    // left motor direction
const int PWMB = 10;   // right motor speed
const int BIN1 = 11;   // right motor direction
const int BIN2 = 12;   // right motor direction
const int SPEED = 180;

Adafruit_7segment display = Adafruit_7segment();

void setup() {

  pinMode(PWMA, OUTPUT); pinMode(AIN1, OUTPUT); pinMode(AIN2, OUTPUT);
  pinMode(PWMB, OUTPUT); pinMode(BIN1, OUTPUT); pinMode(BIN2, OUTPUT);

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

  pinMode(modeButton, INPUT);
  pinMode(hourButton, INPUT);
  pinMode(minButton, INPUT);
  pinMode(buzzer, OUTPUT);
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

  // Read buttons
  int modeState   = digitalRead(modeButton);
  int hourState   = digitalRead(hourButton);
  int minuteState = digitalRead(minButton);


  // Button just pressed: start the hold timer
  if (modeState == HIGH && lastModeState == LOW) {
    modePressStart = millis();
    holdDone = false;
  }

  // Held 3 seconds while setting: SAVE the alarm and go back to the clock
  if (modeState == HIGH && settingAlarm && !holdDone && millis() - modePressStart >= 3000) {
    alarmOn = true;
    holdDone = true;
    alarmSetHour = alarmHour;
    alarmSetMin  = alarmMinute;
    settingAlarm = false;
    Serial.print("Alarm saved: ");
    Serial.print(alarmSetHour);
    Serial.print(":");
    Serial.println(alarmSetMin);
  
  }

  if (modeState == HIGH && settingAlarm == false && !alarmRinging && !holdDone && millis() - modePressStart >= 3000) {
      holdDone = true;
      alarmOn = !alarmOn;     
    }

  // Button released after a short tap
  if (modeState == LOW && lastModeState == HIGH && !holdDone && !alarmRinging) {
    if (settingAlarm == false) {
      settingAlarm = true;     
      alarmHour = 0;
      alarmMinute = 0;
      Serial.println("Setting alarm");
    } else {
      settingAlarm = false;    
      Serial.println("Cancelled");
    }
  }

  lastModeState = modeState;


  if (settingAlarm == true) {
    if (hourState == HIGH) {
      alarmHour++;
      if (alarmHour == 24) alarmHour = 0;
    }
    if (minuteState == HIGH) {
      alarmMinute++;
      if (alarmMinute == 60) alarmMinute = 0;
    }

    display.writeDigitNum(0, alarmHour / 10);
    display.writeDigitNum(1, alarmHour % 10);
    display.writeDigitNum(3, alarmMinute / 10);
    display.writeDigitNum(4, alarmMinute % 10);
    display.drawColon(millis() % 1000 < 500);
    display.writeDisplay();
  } else {
    display.writeDigitNum(0, hour / 10);
    display.writeDigitNum(1, hour % 10);
    display.writeDigitNum(3, minute / 10);
    display.writeDigitNum(4, minute % 10, alarmOn);
    display.drawColon(second % 2 == 0);
    display.writeDisplay();
  }


  if (alarmOn && settingAlarm == false && !alarmDismissed && hour == alarmSetHour && minute == alarmSetMin) {
    alarmRinging = true;
  }


  if (minute != alarmSetMin) {
    alarmDismissed = false;
  }


  if (alarmRinging) {
    digitalWrite(buzzer, HIGH);
    delay(50);
    digitalWrite(buzzer, LOW);
    delay(50);
    digitalWrite(buzzer, HIGH);
    delay(50);
    digitalWrite(buzzer, LOW);
    delay(50);
    digitalWrite(buzzer, HIGH);
    delay(50);
    digitalWrite(buzzer, LOW);
    delay(50);
    digitalWrite(buzzer, HIGH);
    delay(50);
    digitalWrite(buzzer, LOW);
    delay(100);


    if (modeState == HIGH && !holdDone && millis() - modePressStart >= 10000) {
      holdDone = true;
      alarmRinging = false;
      alarmDismissed = true;
      digitalWrite(buzzer, LOW);
      Serial.println("Alarm off");
    }
  }

  if (alarmRinging && modeState == LOW) {
    digitalWrite(AIN1, HIGH);
    digitalWrite(AIN2, LOW);
    analogWrite(PWMA, SPEED);

    digitalWrite(BIN1, LOW);
    digitalWrite(BIN2, HIGH);
    analogWrite(PWMB, SPEED);
  } else {
    analogWrite(PWMA, 0);
    analogWrite(PWMB, 0);
  }

  delay(200);
}