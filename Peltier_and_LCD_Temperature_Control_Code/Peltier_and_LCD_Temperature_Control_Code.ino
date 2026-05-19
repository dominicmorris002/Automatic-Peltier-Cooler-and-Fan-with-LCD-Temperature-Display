#include <LiquidCrystal.h>

// LCD Pins
const int RS = 12;
const int EN = 11;
const int D4 = 5;
const int D5 = 4;
const int D6 = 3;
const int D7 = 2;

#define TEMP_PIN A1  // Temperature sensor pin

// L298N H-Bridge control pins - PELTIER (Channel A)
#define MOTOR_PIN1 8  // IN1
#define MOTOR_PIN2 9  // IN2
#define ENA 10        // Enable pin (PWM) - for Peltier

// L298N H-Bridge control pins - FAN MOTOR (Channel B)
#define MOTOR_PIN3 6  // IN3
#define MOTOR_PIN4 7  // IN4
#define ENB 13        // Enable pin (NOTE: Pin 13 is NOT PWM, fan will be ON/OFF only)

// Temperature thresholds
const float TEMP_THRESHOLD_ON = 10.0;   // Start cooling above this
const float TEMP_THRESHOLD_OFF = 9.0;   // Stop cooling below this

// LCD object
LiquidCrystal lcd(RS, EN, D4, D5, D6, D7);

unsigned long lastLCDUpdate = 0;
const unsigned long LCD_INTERVAL = 500;

bool peltierRunning = false;

// Moving average buffer
const int BUFFER_SIZE = 20;
float tempBuffer[BUFFER_SIZE];
int bufferIndex = 0;
bool bufferFilled = false;

void setup() {
  Serial.begin(9600);
  
  lcd.begin(16, 2);
  lcd.setCursor(0, 0);
  lcd.print("PELTIER MAX PWR");

  pinMode(MOTOR_PIN1, OUTPUT);
  pinMode(MOTOR_PIN2, OUTPUT);
  pinMode(ENA, OUTPUT);
  
  pinMode(MOTOR_PIN3, OUTPUT);
  pinMode(MOTOR_PIN4, OUTPUT);
  pinMode(ENB, OUTPUT);
  
  // Initialize temperature buffer
  for (int i = 0; i < BUFFER_SIZE; i++) {
    tempBuffer[i] = 0;
  }
  
  stopPeltier();
  runFan(); // Start fan immediately at max speed
  
  Serial.println("=== PELTIER + FAN H-BRIDGE CONTROL ===");
  Serial.println("PELTIER: L298N OUT1 and OUT2 (Channel A - ENA/IN1/IN2)");
  Serial.println("FAN: L298N OUT3 and OUT4 (Channel B - ENB/IN3/IN4)");
  Serial.println("Peltier: MAXIMUM power (PWM 255)");
  Serial.println("Fan: Pin 13 (no PWM) - FULL ON");
  Serial.println("Fan runs continuously to cool hot side!");
  Serial.println("======================================");
}

void loop() {
  float temperatureC = getStableTemp();
  float temperatureF = (temperatureC * 9.0 / 5.0) + 32.0;

  // Update LCD
  if (millis() - lastLCDUpdate >= LCD_INTERVAL) {
    lastLCDUpdate = millis();
    lcd.setCursor(0, 1);
    lcd.print("                ");
    lcd.setCursor(0, 1);
    lcd.print(temperatureC, 0);
    lcd.print("C ");
    lcd.print(temperatureF, 0);
    lcd.print("F ");
    lcd.print(peltierRunning ? "ON" : "OFF");
  }

  // Serial output
  Serial.print("Temp: ");
  Serial.print(temperatureC, 2);
  Serial.print("C (");
  Serial.print(temperatureF, 1);
  Serial.print("F) | Peltier: ");
  Serial.print(peltierRunning ? "ON-MAX" : "OFF");
  Serial.print(" | Fan: ON-MAX");
  Serial.print(" | PWM: ");
  Serial.println(peltierRunning ? "255/255" : "0/255");

  // Peltier control with hysteresis
  if (temperatureC >= TEMP_THRESHOLD_ON && !peltierRunning) {
    runPeltier();
    peltierRunning = true;
    Serial.println(">>> PELTIER COOLING ON - MAXIMUM POWER <<<");
  } else if (temperatureC < TEMP_THRESHOLD_OFF && peltierRunning) {
    stopPeltier();
    peltierRunning = false;
    Serial.println(">>> PELTIER OFF <<<");
  }

  delay(100);
}

// Get single raw temperature reading
float getRawTemp() {
  int reading = analogRead(TEMP_PIN);
  float voltage = reading * (5.0 / 1023.0);
  return (voltage - 0.5) * 100;
}

// Get heavily averaged temperature
float getStableTemp() {
  float sum = 0;
  for (int i = 0; i < 10; i++) {
    sum += getRawTemp();
    delay(5);
  }
  float avgTemp = sum / 10.0;
  
  tempBuffer[bufferIndex] = avgTemp;
  bufferIndex = (bufferIndex + 1) % BUFFER_SIZE;
  if (bufferIndex == 0) bufferFilled = true;
  
  float movingAvg = 0;
  int count = bufferFilled ? BUFFER_SIZE : bufferIndex;
  for (int i = 0; i < count; i++) {
    movingAvg += tempBuffer[i];
  }
  
  return movingAvg / count;
}

// MAXIMUM POWER to Peltier via H-Bridge OUT1/OUT2 (Channel A)
void runPeltier() {
  digitalWrite(MOTOR_PIN1, HIGH);
  digitalWrite(MOTOR_PIN2, LOW);
  analogWrite(ENA, 255); // MAXIMUM PWM - FULL POWER
}

void stopPeltier() {
  digitalWrite(MOTOR_PIN1, LOW);
  digitalWrite(MOTOR_PIN2, LOW);
  analogWrite(ENA, 0);
}

// FAN control - runs continuously at MAX to cool hot side (Channel B)
void runFan() {
  digitalWrite(MOTOR_PIN3, HIGH);
  digitalWrite(MOTOR_PIN4, LOW);
  digitalWrite(ENB, HIGH); // Pin 13 is NOT PWM, so just HIGH for full power
}

void stopFan() {
  digitalWrite(MOTOR_PIN3, LOW);
  digitalWrite(MOTOR_PIN4, LOW);
  digitalWrite(ENB, LOW);
}