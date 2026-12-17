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

String nachricht = "Es gibt noch keine Nachricht";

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
  } else if (menuIndex == 3) {
    display.setCursor(0, 12);
    display.print("Nachricht:");
    display.setCursor(0, 28);
    display.print(nachricht);
  }

  display.setFont(u8g2_font_4x6_tf);
  display.setCursor(0, 46);
  display.print(WiFi.softAPIP());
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
  seite += "<hr>";
  seite += "<form action='/nachricht' method='post'><input name='text' maxlength='40'> <button>Senden</button></form>";
  seite += "<p>Aktuelle Nachricht: " + nachricht + "</p>";
  seite += "<p><a href='/ueber'>Über diese Box</a></p>";
  seite += "</body></html>";
  server.send(200, "text/html", seite);
}

void nimmNachricht() {
  nachricht = server.arg("text");
  menuIndex = 3;
  server.sendHeader("Location", "/");
  server.send(303);
}

void sendeUeber() {
  String seite = R"(<!DOCTYPE html><html lang="de"><head><meta charset="UTF-8"><title>Über diese Box</title></head><body>
  <h1>Über diese Box</h1>
  <h2>Steckbrief</h2>
  <p>Beim langen Lernen oder Zocken am Schreibtisch vergesse ich oft rechtzeitig zu lüften, wodurch die Luft stickig wird, meine Konzentration nachlässt und sich im Winter Feuchtigkeit an den Wänden sammeln kann, was dann zu Schimmel führen kann. Davon profitiere vor allem ich selbst im Alltag. Meine erweiterte IniK-Box überwacht das Raumklima dauerhaft, zeigt die Werte direkt am Schreibtisch an und warnt mich rechtzeitig optisch, per Ton oder per Handy-Benachrichtigung ans Stoßlüften. Anders als eine normale Wetterstation aus dem Kaufhaus ist sie kein geschlossenes System, sondern frei programmierbar, um eigene Sensoren (z. B. CO2) erweiterbar und kann Daten exportieren oder an ein Dashboard senden.</p>
  <h2>Ziele</h2>
  <ul>
    <li>Temperatur, Luftfeuchtigkeit und Luftdruck messen</li>
    <li>Aktuelle Werte auf dem Display anzeigen</li>
    <li>Aus Temperatur und Luftfeuchtigkeit eine Lüftungsempfehlung berechnen und anzeigen</li>
    <li>Verlauf der Werte in einem Dashboard (z. B. ThingsBoard) speichern und anzeigen</li>
    <li>Automatische Alarme per Telegram-Bot ans Handy schicken</li>
    <li>Messen, wie verbraucht/stickig die Luft wirklich ist (CO2-Sensor, z. B. SCD40)</li>
    <li>Akustische Erinnerung ans Fensteröffnen (kleiner Buzzer)</li>
  </ul>
  <p><a href='/'>Zurück zu den Messwerten</a></p></body></html>)";
  server.send(200, "text/html", seite);
}

void handleWeiter() {
  menuIndex = (menuIndex + 1) % 4;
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
  display.enableUTF8Print();

  WiFi.mode(WIFI_AP);
  WiFi.softAP("IniK-Box-Nick", "passwort123");

  server.on("/", sendeSeite);
  server.on("/weiter", handleWeiter);
  server.on("/start", handleStart);
  server.on("/nachricht", HTTP_POST, nimmNachricht);
  server.on("/ueber", sendeUeber);
  server.begin();
}

void loop() {
  server.handleClient();

  if (digitalRead(TASTER_SCHWARZ) == LOW) {
    menuIndex = (menuIndex + 1) % 4;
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
