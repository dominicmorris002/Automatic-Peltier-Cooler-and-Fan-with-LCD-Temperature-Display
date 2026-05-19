#include <LiquidCrystal.h>

// LCD Pins
const int RS = 12;
const int EN = 11;
const int D4 = 5;
const int D5 = 4;
const int D6 = 3;
const int D7 = 2;

#define TEMP_PIN A1  // Temperature sensor pin

// Motor control pins
#define MOTOR_PIN1 8
#define MOTOR_PIN2 9
#define ENB 10  // PWM-enabled pin

// Temperature thresholds with hysteresis
const float TEMP_THRESHOLD_ON = 10.0;   // Turn motor ON above this temp
const float TEMP_THRESHOLD_OFF = 9.0;   // Turn motor OFF below this temp

// LCD object
LiquidCrystal lcd(RS, EN, D4, D5, D6, D7);

unsigned long lastLCDUpdate = 0;
const unsigned long LCD_INTERVAL = 500; // Update LCD every 500ms

bool motorRunning = false;

// Moving average buffer for extra stability
const int BUFFER_SIZE = 20;
float tempBuffer[BUFFER_SIZE];
int bufferIndex = 0;
bool bufferFilled = false;

void setup() {
  Serial.begin(9600);
  
  lcd.begin(16, 2);
  lcd.setCursor(0, 0);
  lcd.print("TEMP:");

  pinMode(MOTOR_PIN1, OUTPUT);
  pinMode(MOTOR_PIN2, OUTPUT);
  pinMode(ENB, OUTPUT);

  // Initialize temperature buffer
  for (int i = 0; i < BUFFER_SIZE; i++) {
    tempBuffer[i] = 0;
  }

  // Force motor ON at startup for testing
  runMotor();
  motorRunning = true;
  
  Serial.println("=== MOTOR DIAGNOSTIC MODE ===");
  Serial.println("Motor FORCED ON at startup");
  Serial.println("Monitoring for shutdowns...");
}

void loop() {
  // Get heavily averaged temperature reading
  float temperatureC = getStableTemp();
  float temperatureF = (temperatureC * 9.0 / 5.0) + 32.0;

  // Update LCD every 500ms
  if (millis() - lastLCDUpdate >= LCD_INTERVAL) {
    lastLCDUpdate = millis();
    lcd.setCursor(0, 1);
    lcd.print("                "); // clear line
    lcd.setCursor(0, 1);
    lcd.print(temperatureC, 1);
    lcd.print("C ");
    lcd.print(motorRunning ? "ON " : "OFF");
  }

  // Detailed serial output for diagnostics
  Serial.print("Temp: ");
  Serial.print(temperatureC, 2);
  Serial.print("C | Raw: ");
  Serial.print(getRawTemp(), 2);
  Serial.print("C | Motor: ");
  Serial.print(motorRunning ? "ON" : "OFF");
  Serial.print(" | Threshold: ");
  Serial.println(motorRunning ? TEMP_THRESHOLD_OFF : TEMP_THRESHOLD_ON);

  // Fan control with hysteresis
  if (temperatureC >= TEMP_THRESHOLD_ON && !motorRunning) {
    runMotor();
    motorRunning = true;
    Serial.println(">>> MOTOR TURNED ON <<<");
  } else if (temperatureC < TEMP_THRESHOLD_OFF && motorRunning) {
    stopMotor();
    motorRunning = false;
    Serial.println("!!! WARNING: MOTOR TURNED OFF - TEMP DROPPED BELOW 9C !!!");
  }

  delay(100);
}

// Get single raw temperature reading
float getRawTemp() {
  int reading = analogRead(TEMP_PIN);
  float voltage = reading * (5.0 / 1023.0);
  return (voltage - 0.5) * 100;
}

// Get heavily averaged and filtered temperature
float getStableTemp() {
  // Take 10 rapid readings and average
  float sum = 0;
  for (int i = 0; i < 10; i++) {
    sum += getRawTemp();
    delay(5);
  }
  float avgTemp = sum / 10.0;
  
  // Add to moving average buffer
  tempBuffer[bufferIndex] = avgTemp;
  bufferIndex = (bufferIndex + 1) % BUFFER_SIZE;
  if (bufferIndex == 0) bufferFilled = true;
  
  // Calculate moving average
  float movingAvg = 0;
  int count = bufferFilled ? BUFFER_SIZE : bufferIndex;
  for (int i = 0; i < count; i++) {
    movingAvg += tempBuffer[i];
  }
  
  return movingAvg / count;
}

// Motor control functions - MAXIMUM POWER
void runMotor() {
  digitalWrite(MOTOR_PIN1, HIGH);
  digitalWrite(MOTOR_PIN2, LOW);
  analogWrite(ENB, 255); // MAXIMUM PWM - FULL POWER
}

void stopMotor() {
  digitalWrite(MOTOR_PIN1, LOW);
  digitalWrite(MOTOR_PIN2, LOW);
  analogWrite(ENB, 0);
}