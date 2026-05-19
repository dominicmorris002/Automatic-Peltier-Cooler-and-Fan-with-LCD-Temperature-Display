#include <LiquidCrystal.h>

const int RS = 12;
const int EN = 11;
const int D4 = 5;
const int D5 = 4;
const int D6 = 3;
const int D7 = 2;

#define TEMP_PIN A1

LiquidCrystal lcd(RS, EN, D4, D5, D6, D7);

void setup() {
  Serial.begin(9600);
  lcd.begin(16, 2);
  
  // Clear any garbage on screen
  lcd.clear();
  
  // Make a nice clean header
  lcd.setCursor(0, 0);
  lcd.print("TEMP:");
}

void loop() {
  // Read temperature
  int reading = analogRead(TEMP_PIN);
  float voltage = reading * (5.0 / 1023.0);
  float temperatureC = (voltage - 0.5) * 100;
  float temperatureF = (temperatureC * 9.0 / 5.0) + 32.0;
  
  // Clear the bottom line first
  lcd.setCursor(0, 1);
  lcd.print("                "); // 16 spaces to clear line
  
  // Print temperature with fewer decimals and more spacing
  lcd.setCursor(0, 1);
  lcd.print(temperatureC, 0); // Remove decimal for cleaner look
  lcd.print("C  ");  // Extra spaces for separation
  lcd.print(temperatureF, 0);
  lcd.print("F");
  
  // Serial Monitor output
  Serial.print("Temperature: ");
  Serial.print(temperatureC, 1);
  Serial.print("°C / ");
  Serial.print(temperatureF, 1);
  Serial.println("°F");
  
  delay(1000);
}