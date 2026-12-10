#include <WiFi.h>
#include <WebServer.h>
#include <Wire.h>
#include <Adafruit_AHTX0.h>
#include <Adafruit_BMP280.h>
#include <U8g2lib.h>
#include "zugangsdaten.h"

Adafruit_AHTX0 aht;
Adafruit_BMP280 bmp;
U8G2_SSD1306_64X48_ER_F_HW_I2C display(U8G2_R0, U8X8_PIN_NONE);
WebServer server(80);

// meine taster sind vertauscht
const int TASTER_SCHWARZ = 5;   // weiter
const int TASTER_ROT     = 4;   // zurueck zur ersten Seite

int menuIndex    = 0;
int letzterIndex = -1;

float temperatur = 0.0;
float feuchte    = 0.0;
float druck      = 0.0;

void messen() {
  temperatur = bmp.readTemperature();
  sensors_event_t f, t;
  aht.getEvent(&f, &t);
  feuchte = f.relative_humidity;
  druck = bmp.readPressure() / 100.0;
}

void zeigeAufDisplay() {
  display.clearBuffer();
  display.setFont(u8g2_font_6x10_tf);

  if (menuIndex == 0) {
    display.setCursor(0, 12);
    display.print("Temperatur");
    display.setCursor(0, 28);
    display.print(temperatur, 1);
    display.print(" C");
  } else if (menuIndex == 1) {
    display.setCursor(0, 12);
    display.print("Feuchte");
    display.setCursor(0, 28);
    display.print(feuchte, 1);
    display.print(" %");
  } else if (menuIndex == 2) {
    display.setCursor(0, 12);
    display.print("Luftdruck");
    display.setCursor(0, 28);
    display.print(druck, 1);
    display.print(" hPa");
  }

  display.setFont(u8g2_font_4x6_tf);
  display.setCursor(0, 46);
  if (WiFi.status() == WL_CONNECTED) {
    display.print(WiFi.localIP());
  } else {
    display.print("kein WLAN");
  }
  display.sendBuffer();
}

void sendeSeite() {
  messen();
  String seite = "<!DOCTYPE html><html><head><meta charset='UTF-8'><title>IniK-Box</title></head><body>";
  seite += "<h1>Meine IniK-Box</h1>";
  seite += "<p>Temperatur: " + String(temperatur, 1) + " &deg;C</p>";
  seite += "<p>Luftfeuchtigkeit: " + String(feuchte, 1) + " %</p>";
  seite += "<p>Luftdruck: " + String(druck, 1) + " hPa</p>";
  if (feuchte < 30.0 || feuchte > 60.0) {
    seite += "<p style='color:red;'><b>Warnung: Luftfeuchtigkeit liegt unter 30% oder ueber 60%!</b></p>";
  }
  seite += "<p><a href='/weiter'>Naechste Seite</a> | <a href='/start'>Zurueck zum Start</a></p>";
  seite += "</body></html>";
  server.send(200, "text/html", seite);
}

void handleWeiter() {
  menuIndex = (menuIndex + 1) % 3;
  sendeSeite();
}

void handleStart() {
  menuIndex = 0;
  sendeSeite();
}

void setup() {
  Serial.begin(115200);
  pinMode(TASTER_SCHWARZ, INPUT_PULLUP);
  pinMode(TASTER_ROT, INPUT_PULLUP);

  Wire.begin();
  aht.begin();
  bmp.begin(0x77);
  display.begin();

  WiFi.begin(WLAN_NAME, WLAN_PASSWORT);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
  }

  server.on("/", sendeSeite);
  server.on("/weiter", handleWeiter);
  server.on("/start", handleStart);
  server.begin();
}

void loop() {
  server.handleClient();

  if (digitalRead(TASTER_SCHWARZ) == LOW) {
    menuIndex = (menuIndex + 1) % 3;
    delay(200);
  }
  if (digitalRead(TASTER_ROT) == LOW) {
    menuIndex = 0;
    delay(200);
  }

  messen();
  zeigeAufDisplay();
  letzterIndex = menuIndex;
}
