#include <LiquidCrystal.h>
#include <avr/sleep.h>

// LCD Pins
const int RS = 12;
const int EN = 11;
const int D4 = 5;
const int D5 = 4;
const int D6 = 3;
const int D7 = 2;

// Backlight control pin (must wire LED+ → pin 6 with a resistor)
const int BACKLIGHT_PIN = 6;

#define TEMP_PIN A1

LiquidCrystal lcd(RS, EN, D4, D5, D6, D7);

unsigned long lastUpdate = 0;
const unsigned long UPDATE_INTERVAL = 2000; // 2 seconds (very low power)

// ---------- low-power sleep ----------
void lowPowerDelay(unsigned long ms) {
  unsigned long start = millis();
  while (millis() - start < ms) {
    set_sleep_mode(SLEEP_MODE_IDLE);
    sleep_enable();
    sleep_cpu();
    sleep_disable();
  }
}

void setup() {
  Serial.begin(9600);

  lcd.begin(16, 2);

  // Top-line greeting
  lcd.setCursor(0, 0);
  lcd.print("Hello :)       ");

  // Very dim backlight to save power
  pinMode(BACKLIGHT_PIN, OUTPUT);
  analogWrite(BACKLIGHT_PIN, 10); // extremely low brightness

  Serial.println("Low-power thermometer running...");
}

void loop() {

  if (millis() - lastUpdate >= UPDATE_INTERVAL) {
    lastUpdate = millis();

    // ---- Read temperature (TMP36 method) ----
    int reading = analogRead(TEMP_PIN);
    float voltage = reading * (5.0 / 1023.0);
    float temperatureC = (voltage - 0.5) * 100.0;
    float temperatureF = temperatureC * 9.0 / 5.0 + 32.0;

    // ---- Update LCD ----
    lcd.setCursor(0, 1);
    lcd.print("                ");  // clear line
    lcd.setCursor(0, 1);
    lcd.print(temperatureC, 0);
    lcd.print("C ");
    lcd.print(temperatureF, 0);
    lcd.print("F");

    // Serial output (optional)
    Serial.print("Temp: "); Serial.print(temperatureC);
    Serial.print(" C  "); Serial.print(temperatureF);
    Serial.println(" F");
  }

  // Sleep almost the entire time
  lowPowerDelay(50);   // only wakes every 50ms but uses very little power
}

