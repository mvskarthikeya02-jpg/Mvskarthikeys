#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <SoftwareSerial.h>

ESP8266WebServer server(80);
SoftwareSerial unoLink;
// running, rain, rainRaw, cm, air, light, ldrHasAO
int v[7] = {0, -1, 1023, -1, -1, -1, 1};
unsigned long lastData = 0;

String card(String name, String value, const char *color) {
  return "<div class=c style='border-color:" + String(color) + "'><small>" + name +
         "</small><b>" + value + "</b></div>";
}

void page() {
  const char *grey = "#888", *red = "#e53935", *green = "#43a047", *blue = "#1e88e5";
  bool fresh = lastData > 0;
  String status = !fresh ? "Waiting for Uno" : v[0] ? "RUNNING" : "STOPPED";
  String h = "<!DOCTYPE html><meta charset=utf-8>"
             "<meta name=viewport content='width=device-width,initial-scale=1'>"
             "<meta http-equiv=refresh content=2><title>Weather Station</title>"
             "<style>body{font-family:sans-serif;background:#10172a;color:#fff;"
             "text-align:center;margin:16px}.c{background:#1e293b;border-left:8px solid;"
             "border-radius:12px;padding:14px;margin:12px auto;max-width:420px}"
             "small{display:block;color:#aab}b{font-size:24px}</style>"
             "<h2>&#127780; Weather Station</h2><p>" + status + "</p>";
  h += card("Rain", v[1] < 0 ? "--" : v[1] ? "Rain detected" : "No rain, all clear",
            v[1] < 0 ? grey : v[1] ? red : green);
  h += card("Rain sensor value", v[1] < 0 ? "--" : String(v[2]), blue);
  h += card("Route", v[3] < 0 ? "--" : v[3] <= 50 ? "Object detected, not clear" : "Clear",
            v[3] < 0 ? grey : v[3] <= 50 ? red : green);
  h += card("Distance", v[3] < 0 ? "--" : v[3] >= 999 ? "Out of range" : String(v[3]) + " cm", blue);
  h += card("Air value", v[4] < 0 ? "--" : String(v[4]), blue);
  h += card("Light", v[5] < 0 ? "--" : v[6] ? String(v[5]) + "%" : v[5] ? "Bright" : "Dark", "#fbc02d");
  server.send(200, "text/html", h);
}

void setup() {
  Serial.begin(115200);
  unoLink.begin(1200, SWSERIAL_8N1, D5, -1);
  pinMode(D5, INPUT_PULLUP);
  WiFi.softAP("WeatherStation", "12345678");
  server.on("/", page);
  server.begin();
}

void loop() {
  server.handleClient();
  static String line;
  while (unoLink.available()) {
    char c = unoLink.read();
    if (c != '\n') { if (line.length() < 40) line += c; continue; }
    int t[7];
    if (sscanf(line.c_str(), "%d,%d,%d,%d,%d,%d,%d",
               &t[0], &t[1], &t[2], &t[3], &t[4], &t[5], &t[6]) == 7) {
      memcpy(v, t, sizeof(v));
      lastData = millis();
      Serial.println(line);
    }
    line = "";
  }
}
