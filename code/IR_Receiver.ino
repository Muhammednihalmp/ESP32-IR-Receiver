/*******************************************************
 * ESP32 + IR Receiver + SH1106 OLED
 * UNIQUE BOOT ANIMATION + CREATOR: Nihal MP
 * - Matrix rain + glitch name reveal + pulsing icon
 ********************************************************/

#include <Arduino.h>
#include <IRremote.hpp>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>

#define IR_RECEIVE_PIN 27
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
#define OLED_ADDR 0x3C

Adafruit_SH1106G display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// Matrix Rain Variables
#define COLS 16
#define ROWS 8
uint8_t drops[COLS];
bool active[COLS];

void initRain() {
  for (int i = 0; i < COLS; i++) {
    drops[i] = random(0, ROWS);
    active[i] = false;
  }
}

void drawMatrixRain() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SH110X_WHITE);

  for (int x = 0; x < COLS; x++) {
    int colX = x * 8;
    if (!active[x] && random(100) < 5) active[x] = true;

    if (active[x]) {
      // Draw falling character
      char c = random(33, 126);
      display.setCursor(colX, drops[x] * 8);
      display.print(c);

      // Bright head
      display.fillRect(colX, drops[x] * 8, 7, 8, SH110X_WHITE);
      display.setCursor(colX, drops[x] * 8);
      display.setTextColor(SH110X_BLACK);
      display.print(c);
      display.setTextColor(SH110X_WHITE);

      // Fade trail
      if (drops[x] > 0) {
        display.setCursor(colX, (drops[x] - 1) * 8);
        display.print(random(33, 126));
      }
      if (drops[x] > 1) {
        display.setCursor(colX, (drops[x] - 2) * 8);
        display.print(random(33, 126));
      }

      drops[x]++;
      if (drops[x] * 8 > SCREEN_HEIGHT) {
        drops[x] = 0;
        active[x] = false;
      }
    }
  }
  display.display();
}

// Glitch Text Reveal
void glitchText(const char* text, int x, int y, int delayMs = 80) {
  String s = text;
  for (int i = 0; i < s.length(); i++) {
    display.clearDisplay();
    display.setTextSize(2);
    display.setCursor(10, 20);

    // Print revealed part
    for (int j = 0; j <= i; j++) {
      display.print(s[j]);
    }
    // Glitch the rest
    for (int j = i + 1; j < s.length(); j++) {
      if (random(2)) display.print(s[j]);
      else display.print(random(33, 126));
    }
    display.display();
    delay(delayMs);
  }
  delay(300);
}

// Pulsing IR Icon
void pulseIRIcon() {
  int centerX = 64, centerY = 32;
  for (int r = 5; r <= 25; r += 3) {
    display.clearDisplay();
    display.drawCircle(centerX, centerY, r, SH110X_WHITE);
    display.fillCircle(centerX, centerY, 4, SH110X_WHITE);
    display.display();
    delay(80);
  }
  for (int r = 25; r >= 5; r -= 3) {
    display.clearDisplay();
    display.drawCircle(centerX, centerY, r, SH110X_WHITE);
    display.fillCircle(centerX, centerY, 4, SH110X_WHITE);
    display.display();
    delay(60);
  }
}

void showOLED(const String &line1, const String &line2 = "") {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SH110X_WHITE);
  display.setCursor(0, 0);
  display.println(line1);
  if (line2.length()) {
    display.setCursor(0, 16);
    display.println(line2);
  }
  display.display();
}

String toHex(uint32_t v, uint8_t width = 8) {
  char buf[11];
  snprintf(buf, sizeof(buf), "0x%0*lX", width, (unsigned long)v);
  return String(buf);
}

// ==================== UNIQUE BOOT ANIMATION ====================
void bootAnimation() {
  display.clearDisplay();
  display.display();
  randomSeed(millis());

  // 1. Matrix Rain (2 sec)
  initRain();
  for (int i = 0; i < 60; i++) {
    drawMatrixRain();
    delay(70);
  }

  // 2. Glitch Reveal: "Nihal MP"
  display.clearDisplay();
  display.setTextSize(1);
  display.setCursor(35, 10);
  display.println("DECODING...");
  display.display();
  delay(800);

  glitchText("Nihal MP", 15, 25, 100);

  // 3. Pulsing IR Signal
  pulseIRIcon();

  // 4. Final Lock Screen
  display.clearDisplay();
  display.setTextSize(1);
  display.setCursor(15, 15);
  display.println("IR LOCKED & LOADED");
  display.setCursor(25, 30);
  display.println("by Nihal MP");
  display.setCursor(5, 50);
  display.println("Point remote ->");
  display.display();
  delay(1200);

  showOLED("IR Receiver Ready", "Press any button");
}
// ==============================================================

void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println(F("\nESP32 IR Receiver v2"));
  Serial.println(F("Creator: Nihal MP"));

  Wire.begin(21, 22);
  if (!display.begin(OLED_ADDR, true)) {
    Serial.println(F("OLED failed!"));
    while (1) delay(10);
  }

  // RUN THE EPIC ANIMATION
  bootAnimation();

  IrReceiver.begin(IR_RECEIVE_PIN, ENABLE_LED_FEEDBACK, -1);
  Serial.println(F("IR Ready!"));
}

void loop() {
  if (IrReceiver.decode()) {
    const char* proto = IrReceiver.getProtocolString();
    uint16_t addr = IrReceiver.decodedIRData.address;
    uint16_t cmd = IrReceiver.decodedIRData.command;
    uint32_t raw = IrReceiver.decodedIRData.decodedRawData;

    Serial.println(F("--- SIGNAL DETECTED ---"));
    Serial.print(F("Proto: ")); Serial.println(proto);
    Serial.print(F("Addr : 0x")); Serial.println(addr, HEX);
    Serial.print(F("Cmd  : 0x")); Serial.println(cmd, HEX);
    Serial.print(F("Raw  : ")); Serial.println(toHex(raw));
    Serial.println(F("------------------------"));

    String l1 = "Proto: " + String(proto);
    String l2 = (cmd && cmd != 0xFFFF) 
      ? "Cmd: 0x" + String(cmd, HEX) + " ADDR:0x" + String(addr, HEX)
      : "Raw: " + toHex(raw);
    l2.toUpperCase();
    showOLED(l1, l2);

    IrReceiver.resume();
  }
  delay(5);
}