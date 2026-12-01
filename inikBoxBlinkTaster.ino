#include <Wire.h>
#include <U8g2lib.h>
#include <Adafruit_NeoPixel.h>

U8G2_SSD1306_64X48_ER_F_HW_I2C display(U8G2_R0, U8X8_PIN_NONE);

const int PIN_SCHW = 4;  // schwarz (INPUT_PULLUP -> LOW wenn gedrueckt)
const int PIN_ROT  = 5;  // rot     (INPUT_PULLUP -> LOW wenn gedrueckt)
const int PIN_LED  = 7;  // RGB-LED

Adafruit_NeoPixel led(1, PIN_LED, NEO_GRB + NEO_KHZ800);

unsigned long previousMillis = 0;
unsigned long interval = 300;
const unsigned long MIN_INTERVAL = 50;
const unsigned long MAX_INTERVAL = 1500;
const unsigned long STEP = 100;

bool ledState = false;
bool blinkAktiv = true;
int  farbe = 0;          // 0 rot, 1 gruen, 2 blau

bool lastSchw = HIGH;
bool lastRot  = HIGH;

void zeigeFarbe() {
  if (!ledState || !blinkAktiv) {
    led.clear();
  } else if (farbe == 0) {
    led.setPixelColor(0, led.Color(255, 0, 0));
  } else if (farbe == 1) {
    led.setPixelColor(0, led.Color(0, 255, 0));
  } else {
    led.setPixelColor(0, led.Color(0, 0, 255));
  }
  led.show();
}

void setup() {
  Wire.begin(8, 10);

  pinMode(PIN_SCHW, INPUT_PULLUP);
  pinMode(PIN_ROT,  INPUT_PULLUP);

  display.begin();
  display.clearBuffer();
  display.setFont(u8g2_font_6x10_tf);

  const char* name = "Nick";
  int x = (64 - display.getStrWidth(name)) / 2; // (64 - 24) / 2 = 20
  display.setCursor(x, 29);
  display.print(name);
  display.sendBuffer();

  led.begin();
  led.setBrightness(40);
  led.clear();
  led.show();
}

void loop() {
  unsigned long currentMillis = millis();

  bool aktSchw = digitalRead(PIN_SCHW);
  bool aktRot  = digitalRead(PIN_ROT);

  // Schwarzer Taster: schneller blinken bzw. Blinken wieder einschalten
  if (lastSchw == HIGH && aktSchw == LOW) {
    if (!blinkAktiv) {
      blinkAktiv = true;
      interval = MAX_INTERVAL;
    } else if (interval > MIN_INTERVAL + STEP) {
      interval -= STEP;
    } else {
      interval = MIN_INTERVAL;
    }
    delay(20);
  }

  // Roter Taster: langsamer blinken, am Ende Blinken ganz abschalten
  if (lastRot == HIGH && aktRot == LOW) {
    if (blinkAktiv) {
      if (interval + STEP <= MAX_INTERVAL) {
        interval += STEP;
      } else {
        blinkAktiv = false;
        ledState = false;
        zeigeFarbe();
      }
    }
    delay(20);
  }

  lastSchw = aktSchw;
  lastRot  = aktRot;

  // Blinken ohne delay()
  if (blinkAktiv && (currentMillis - previousMillis >= interval)) {
    previousMillis = currentMillis;

    ledState = !ledState;
    if (ledState) {
      farbe = (farbe + 1) % 3;
    }
    zeigeFarbe();
  }
}