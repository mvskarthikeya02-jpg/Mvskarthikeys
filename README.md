Clap Weather Station

An Arduino Uno reads the sensors and shows the results on an LCD. A NodeMCU ESP8266 shows the same readings on a web page over its own Wi-Fi.

How it works

• One clap starts the system.
• It checks, in turn: rain, objects within 50 cm, air quality (MQ-135) and light, then repeats.
• Two claps stop it and show the last readings.

Parts

Arduino Uno, NodeMCU ESP8266, sound sensor, rain sensor module, HC-SR04 ultrasonic sensor, MQ-135 gas module, HW-072 LDR module, 16x2 I2C LCD, breadboard, jumper wires.

Wiring

Part pin 	Connects to
Sound DO 	Uno D2
Rain AO 	Uno A2
Ultrasonic Trig 	Uno D9
Ultrasonic Echo 	Uno D10
MQ-135 AO 	Uno A0
LDR AO (DO on a 3-pin module) 	Uno A1
LCD SDA 	Uno A4
LCD SCL 	Uno A5
NodeMCU D5 	Uno D11
NodeMCU GND 	Uno GND

Sensors and LCD use 5V and GND. Power the NodeMCU from its own USB supply (or Uno 5V to VIN if it stays stable).

Setup

1. Install the LiquidCrystal_I2C library and the ESP8266 board package.
2. Upload weather_station.ino to the Uno.
3. Upload nodemcu_website.ino to the NodeMCU.
4. Join the Wi-Fi WeatherStation (password 12345678) and open http://192.168.4.1.

For a 3-pin LDR module, set LDR_HAS_AO = false. To tune rain detection, change RAIN_WET.

Limitations

The air value is a raw sensor number, not an air quality index. The sensor gets only a 10-second warm-up, so early readings may be unsteady.

Credits

Code was drafted with help from Claude (AI). My own work: write it here.
