#define BLYNK_TEMPLATE_ID "TMPL6EWffDheB"
#define BLYNK_TEMPLATE_NAME "Smart Room"
#define BLYNK_AUTH_TOKEN "FKa4dEAMMVC2NbcZr26RK7U7VmLMONJb"

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <DHT.h>
#include <EEPROM.h>
#include <WiFi.h>
#include <BlynkSimpleEsp32.h>

// --- Config ---
char ssid[] = "Khadija";
char pass[] = "12345678";

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET    -1
#define DHTPIN        2    
#define DHTTYPE       DHT11
#define IR_ENTRANCE   27
#define IR_EXIT       26
#define EEPROM_SIZE   4
#define COUNT_ADDR    0
#define RELAY_PIN     12
#define FAN_ENA       32  
#define FAN_IN1       33  
#define FAN_IN2       14  
#define MQ2_AO        34
#define BUZZER        15
#define SOS_LED       13

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
DHT dht(DHTPIN, DHTTYPE);
BlynkTimer timer;

// --- Variables ---
float temp = 0, hum = 0;
float lastSentTemp = 0, lastSentHum = 0;
int peopleCount = 0;
int lastSavedCount = -1;
bool lastIR1 = HIGH, lastIR2 = HIGH;
bool entranceFirst = false, exitFirst = false;
unsigned long sensorTimeout = 0;
const int irWaitLimit = 5000; 

int gasThreshold = 3200; 
int gasHysteresis = 200; 
unsigned long lastBuzzerUpdate = 0;
int sosStep = 0;
int sosPattern[] = {1,0,1,0,1,0,  1,1,1,0,1,1,1,0,1,1,1,0,  1,0,1,0,1,0};

bool manualOverride = false; 
int manualFanSpeed = 4; 
int currentPWM = 0;
bool gasFlag = false; 
bool lastLightPhysicalState = false;
bool lastGasLedState = false;

// --- Data Saving State Guards ---
bool blynkLightState = false; 
int blynkFanMode = -1;
int totalMsgSent = 0; 
bool blinkState = false;
unsigned long wifiStartTime = 0;

// --- Icons ---
const unsigned char icon_wifi[] PROGMEM = { 0x3C, 0x42, 0x00, 0x3C, 0x42, 0x00, 0x3C, 0x18 }; 
const unsigned char icon_offline[] PROGMEM = { 0x81, 0x42, 0x24, 0x18, 0x18, 0x24, 0x42, 0x81 }; 

void blynkLog(int pin, String reason) {
  totalMsgSent++;
  Serial.println("------------------------------------");
  Serial.print("[BLYNK] PIN: V"); Serial.print(pin);
  Serial.print(" | REASON: "); Serial.println(reason);
  Serial.print("[INFO]  SESSION TOTAL MSGS: "); Serial.println(totalMsgSent);
  Serial.println("------------------------------------");
}

void saveCount() {
  if (peopleCount != lastSavedCount) {
    EEPROM.put(COUNT_ADDR, peopleCount);
    EEPROM.commit();
    lastSavedCount = peopleCount;
  }
}

void updateDisplay(bool gasAlert) {
  display.clearDisplay();
  display.setTextColor(WHITE);
  if (WiFi.status() == WL_CONNECTED) {
    display.drawBitmap(115, 2, icon_wifi, 8, 8, WHITE);
  } else {
    if (millis() - wifiStartTime > 15000) {
      if (blinkState) display.drawBitmap(115, 2, icon_offline, 8, 8, WHITE);
    } else {
      if (blinkState) display.fillCircle(118, 5, 3, WHITE); 
    }
  }
  blinkState = !blinkState;

  if (gasAlert) {
    display.setTextSize(2);
    display.setCursor(5, 10); display.println("CRITICAL:");
    display.setCursor(5, 35); display.println("GAS LEAK");
  } else {
    display.setTextSize(1);
    display.setCursor(0, 0); display.println("SMART ROOM");
    display.drawLine(0, 10, 100, 10, WHITE);
    display.setCursor(0, 22); display.print("TEMP: "); display.print(temp, 1); display.print("C");
    display.setCursor(0, 34); display.print("HUMI: "); display.print(hum, 0); display.print("%");
    display.drawLine(0, 48, 128, 48, WHITE);
    display.setCursor(0, 54); display.print("PEOPLE: "); display.print(peopleCount);
  }
  display.display();
}

void checkOccupancy() {
  int ir1 = digitalRead(IR_ENTRANCE); 
  int ir2 = digitalRead(IR_EXIT);

  if ((entranceFirst || exitFirst) && (millis() - sensorTimeout > irWaitLimit)) {
    Serial.println("\n[!] SENSOR TIMEOUT: Sequence Reset\n");
    entranceFirst = false; exitFirst = false;
  }

  if (ir1 == LOW && lastIR1 == HIGH) {
    if (exitFirst) { 
      if (peopleCount > 0) {
        peopleCount--; saveCount();
        if(Blynk.connected()) { Blynk.virtualWrite(V3, peopleCount); blynkLog(3, "Exit Update"); }
      }
      exitFirst = false;
      Serial.println("\n>>>> EVENT: EXIT COMPLETE");
      Serial.print(">>>> STATUS: People in Room: "); Serial.println(peopleCount);
    } else { entranceFirst = true; sensorTimeout = millis(); Serial.println(">>>> EVENT: Sensor 1 Detected..."); }
  }

  if (ir2 == LOW && lastIR2 == HIGH) {
    if (entranceFirst) {
      peopleCount++; saveCount();
      manualOverride = false; 
      if(Blynk.connected()) { 
        Blynk.virtualWrite(V3, peopleCount); blynkLog(3, "Entry Update");
        if (!blynkLightState) { Blynk.virtualWrite(V4, 1); blynkLog(4, "First Entry: Light Sync"); blynkLightState = true; }
        if (blynkFanMode != 4) { Blynk.virtualWrite(V6, 4); blynkLog(6, "First Entry: Fan Auto Sync"); blynkFanMode = 4; }
      }
      entranceFirst = false;
      Serial.println("\n>>>> EVENT: ENTRY COMPLETE");
      Serial.print(">>>> STATUS: People in Room: "); Serial.println(peopleCount);
    } else { exitFirst = true; sensorTimeout = millis(); Serial.println(">>>> EVENT: Sensor 2 Detected..."); }
  }
  lastIR1 = ir1; lastIR2 = ir2;
}

void manageHardware() {
  int g = analogRead(MQ2_AO);
  bool gasAlert = gasFlag ? (g > (gasThreshold - gasHysteresis)) : (g > gasThreshold);

  if (!manualOverride) {
    bool currentLightState = (peopleCount > 0);
    digitalWrite(RELAY_PIN, currentLightState ? LOW : HIGH);
    if (currentLightState != lastLightPhysicalState) {
       lastLightPhysicalState = currentLightState;
    }
    if (peopleCount == 0 && blynkLightState) {
      if(Blynk.connected()) { Blynk.virtualWrite(V4, 0); blynkLog(4, "Room Empty: Light OFF"); }
      blynkLightState = false;
    }
  }

  int targetPWM = 0;
  if (gasAlert) {
    if (!gasFlag) { 
      manualFanSpeed = 0; 
      if(Blynk.connected()) { Blynk.virtualWrite(V6, 0); blynkLog(6, "Gas: Fan OFF"); blynkFanMode = 0; }
      Serial.println("\n************************************\n* ALERT: GAS LEAKAGE DETECTED !!!  *\n************************************");
      gasFlag = true;
    }
    targetPWM = 0; 
  } else {
    if (gasFlag) { 
      manualFanSpeed = 4; 
      if(Blynk.connected()){ Blynk.virtualWrite(V6, 4); blynkLog(6, "Gas Clear: Fan Auto"); blynkFanMode = 4; }
      Serial.println("\n************************************\n* STATUS: GAS DISPERSED / SECURED  *\n************************************");
      gasFlag = false; 
    }
    if (peopleCount == 0) targetPWM = 0;
    else if (manualFanSpeed == 4) { 
      float hi = temp + (hum * 0.05) + (peopleCount * 1.5);
      if (hi < 33) targetPWM = 0;
      else if (hi < 38) targetPWM = 150;
      else if (hi < 43) targetPWM = 200;
      else targetPWM = 255;
    } else {
      int speeds[] = {0, 140, 190, 255, 0};
      targetPWM = speeds[manualFanSpeed];
    }
  }
  if (currentPWM < targetPWM) currentPWM += 5;
  if (currentPWM > targetPWM) currentPWM -= 5;
  analogWrite(FAN_ENA, currentPWM);
  digitalWrite(FAN_IN1, currentPWM > 10); digitalWrite(FAN_IN2, LOW);
}

BLYNK_WRITE(V7) { if (param.asInt() == 1) { peopleCount = 0; saveCount(); Blynk.virtualWrite(V3, 0); blynkLog(3, "Manual Reset"); } }
BLYNK_WRITE(V4) { 
  int val = param.asInt();
  manualOverride = (val == 0 && peopleCount > 0) ? true : false; 
  digitalWrite(RELAY_PIN, (val == 1) ? LOW : HIGH);
  blynkLightState = (val == 1);
} 
BLYNK_WRITE(V6) { manualFanSpeed = param.asInt(); blynkFanMode = manualFanSpeed; } 

void setup() {
  Serial.begin(115200);
  EEPROM.begin(EEPROM_SIZE);
  EEPROM.get(COUNT_ADDR, peopleCount);
  if (peopleCount < 0 || peopleCount > 100) peopleCount = 0;
  dht.begin();
  pinMode(IR_ENTRANCE, INPUT_PULLUP); pinMode(IR_EXIT, INPUT_PULLUP);
  pinMode(FAN_ENA, OUTPUT); pinMode(FAN_IN1, OUTPUT); pinMode(FAN_IN2, OUTPUT);
  pinMode(BUZZER, OUTPUT); pinMode(SOS_LED, OUTPUT); pinMode(RELAY_PIN, OUTPUT);
  display.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  WiFi.begin(ssid, pass);
  wifiStartTime = millis();
  Blynk.config(BLYNK_AUTH_TOKEN);

  timer.setInterval(5000L, []() {
    float cT = dht.readTemperature();
    float cH = dht.readHumidity();
    int g = analogRead(MQ2_AO);
    if (isnan(cT) || isnan(cH)) return; 
    if (Blynk.connected()) {
      if (abs(cT - lastSentTemp) >= 1.5) { Blynk.virtualWrite(V1, cT); lastSentTemp = cT; blynkLog(1, "Temp Update (>1.5C)"); }
      if (abs(cH - lastSentHum) >= 5.0) { Blynk.virtualWrite(V2, cH); lastSentHum = cH; blynkLog(2, "Hum Update (>5%)"); }
      bool cGas = (g > 3200);
      if (cGas != lastGasLedState) { Blynk.virtualWrite(V5, cGas ? 1 : 0); blynkLog(5, "Gas Status Change"); lastGasLedState = cGas; }
    }
    temp = cT; hum = cH;
  });
}

void loop() {
  Blynk.run();
  timer.run();
  int g = analogRead(MQ2_AO);
  checkOccupancy();
  manageHardware();
  if (g > gasThreshold || (gasFlag && g > (gasThreshold - gasHysteresis))) {
    if (millis() - lastBuzzerUpdate > (sosPattern[sosStep] ? 150 : 100)) {
      digitalWrite(BUZZER, sosPattern[sosStep]); digitalWrite(SOS_LED, sosPattern[sosStep]);
      sosStep = (sosStep + 1) % 24; lastBuzzerUpdate = millis();
    }
  } else { digitalWrite(BUZZER, LOW); digitalWrite(SOS_LED, LOW); }
  static unsigned long lastDisp = 0;
  if (millis() - lastDisp > 600) { updateDisplay(g > gasThreshold); lastDisp = millis(); }
  static unsigned long lastSerial = 0;
  if (millis() - lastSerial > 15000) {
    int currentGasRaw = analogRead(MQ2_AO);
    Serial.println("\n================ REPORT ================");
    Serial.printf("ENVIRONMENT: Temp:%.1fC | Hum:%.0f%%\n", temp, hum);
    Serial.printf("OCCUPANCY:   People in Room: %d\n", peopleCount);
    Serial.printf("GAS LEVEL:   Raw Value: %d \n", currentGasRaw); 
    Serial.printf("NETWORK:     Status: %s | Msgs: %d\n", Blynk.connected()?"ONLINE":"OFFLINE", totalMsgSent);
    Serial.println("========================================\n");
    lastSerial = millis();
  }
}
