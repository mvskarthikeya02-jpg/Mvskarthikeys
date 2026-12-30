#include <Wire.h>
#include <LiquidCrystal_I2C.h>

LiquidCrystal_I2C lcd(0x27, 16, 2);   // try 0x3F if the screen stays blank

const int SOUND = 2, TRIG = 9, ECHO = 10, GAS = A0, LDR = A1, RAIN_AO = A2, LINK = 11;
const int RAIN_WET = 700;             // below this = rain (see calibration)
int rainRaw = 1023, cm = -1;          // cm: 999 = nothing in range
const bool LDR_HAS_AO = true;       // set false for a 3-pin (DO only) HW-072

int quiet;                            // sound sensor output when silent
volatile int clapCount = 0;
volatile unsigned long lastClap = 0;
bool running = false;
int rain = -1, object = -1, air = -1, light = -1;   // -1 = not read yet

void clapISR() {
  if (digitalRead(SOUND) != quiet && millis() - lastClap > 150) {
    clapCount++;
    lastClap = millis();
  }
}

int getClaps() {                      // claps counted after a 0.7 s pause
  int n = 0;
  noInterrupts();
  if (clapCount > 0 && millis() - lastClap > 700) {
    n = clapCount;
    clapCount = 0;
  }
  interrupts();
  return n;
}

int average(int pin) {
  long total = 0;
  for (int i = 0; i < 20; i++) { total += analogRead(pin); delay(5); }
  return total / 20;
}

// middle value of 5 pings, so one bad echo is ignored
int distanceCm() {
  int d[5];
  for (int i = 0; i < 5; i++) {
    digitalWrite(TRIG, LOW);
    delayMicroseconds(2);
    digitalWrite(TRIG, HIGH);
    delayMicroseconds(10);
    digitalWrite(TRIG, LOW);
    long us = pulseIn(ECHO, HIGH, 30000);
    int v = us > 0 ? us / 58 : 999;
    int j = i;
    while (j > 0 && d[j - 1] > v) { d[j] = d[j - 1]; j--; }
    d[j] = v;
    delay(40);
  }
  return d[2];
}

// 1200 baud to NodeMCU. The pin only pulls LOW or floats, never gives 5V.
void sendBit(bool high) {
  pinMode(LINK, high ? INPUT : OUTPUT);
  delayMicroseconds(833);
}

void sendData() {
  String m = String(running) + "," + rain + "," + rainRaw + "," + cm + ","
           + air + "," + light + "," + int(LDR_HAS_AO) + "\n";
  for (unsigned int i = 0; i < m.length(); i++) {
    char c = m[i];
    sendBit(false);                        // start bit
    for (int b = 0; b < 8; b++) sendBit(bitRead(c, b));
    sendBit(true);                         // stop bit
  }
}

void show(String a, String b) {
  lcd.clear();
  lcd.print(a);
  lcd.setCursor(0, 1);
  lcd.print(b);
}

// waits, and returns false if two claps stop the system
bool waitFor(unsigned long ms) {
  unsigned long start = millis();
  while (millis() - start < ms) {
    if (getClaps() >= 2) return false;
  }
  return true;
}

void runCycle(bool &warmed) {
  // 1. Rain (averaged analog reading)
  rainRaw = average(RAIN_AO);
  rain = rainRaw < RAIN_WET;
  if (rain) show("Rain detected", "Value: " + String(rainRaw));
  else show("No rain", "All clear");
  sendData();
  if (!waitFor(3000)) { running = false; return; }

  // 2. Ultrasonic, 50 cm limit
  cm = distanceCm();
  object = cm <= 50;
  if (object) show("Object detected", "Route not clear");
  else show("No object", "Route clear");
  sendData();
  if (!waitFor(3000)) { running = false; return; }

  // 3. MQ-135 (10 s warm-up once after each start)
  if (!warmed) {
    show("MQ135 warming up", "");
    for (int s = 10; s > 0; s--) {
      lcd.setCursor(0, 1);
      lcd.print(String(s) + " sec   ");
      if (!waitFor(1000)) { running = false; return; }
    }
    warmed = true;
  }
  air = average(GAS);
  show("Air value:", String(air));
  sendData();
  if (!waitFor(3000)) { running = false; return; }

  // 4. LDR
  if (LDR_HAS_AO) {
    light = map(average(LDR), 1023, 0, 0, 100);
    show(light >= 50 ? "Yes, it's bright" : "It is dark/dim",
         "Light: " + String(light) + "%");
  } else {
    light = (digitalRead(LDR) == LOW);   // LOW = bright
    show(light ? "Yes, it's bright" : "It is dark/dim", "");
  }
  sendData();
  if (!waitFor(3000)) { running = false; return; }
}

void showAll() {
  show("System stopped", "All readings:");
  delay(2000);
  show(rain < 0 ? "Rain: --" : rain ? "Rain: YES" : "Rain: NO",
       object < 0 ? "Object: --" : object ? "Object: YES" : "Object: NO");
  delay(5000);
  show("Air: " + (air < 0 ? String("--") : String(air)),
       "Light: " + (light < 0 ? String("--") : LDR_HAS_AO ? String(light) + "%" : String(light ? "Bright" : "Dark")));
  delay(5000);
}

void setup() {
  pinMode(SOUND, INPUT);
  digitalWrite(LINK, LOW);
  pinMode(LINK, INPUT);
  pinMode(TRIG, OUTPUT);
  pinMode(ECHO, INPUT);
  lcd.init();
  lcd.backlight();
  delay(1000);
  quiet = digitalRead(SOUND);
  attachInterrupt(digitalPinToInterrupt(SOUND), clapISR, CHANGE);
  show("Clap once:start", "Clap twice:stop");
}

void loop() {
  if (getClaps() != 1) return;        // only one clap starts it

  running = true;
  bool warmed = false;
  rain = object = air = light = cm = -1;
  rainRaw = 1023;
  sendData();
  show("System started", "");
  if (!waitFor(1500)) running = false;

  while (running) runCycle(warmed);

  sendData();                          // website shows STOPPED
  showAll();
  noInterrupts();
  clapCount = 0;
  interrupts();
  show("Clap once:start", "Clap twice:stop");
}
