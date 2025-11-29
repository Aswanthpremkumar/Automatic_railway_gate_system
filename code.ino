#include <Servo.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

LiquidCrystal_I2C lcd(0x27, 16, 2);
Servo gate1, gate2;

// Ultrasonic pins
const int trig1 = 2;  // Left
const int echo1 = 3;
const int trig2 = 4;  // Middle (unused)
const int echo2 = 5;
const int trig3 = 6;  // Right
const int echo3 = 7;

// LEDs and buzzer
const int redLED = 10;
const int greenLED = 11;
const int buzzer = 13;

// Distance threshold
const int threshold = 10; // cm

// Servo angles
int gate1_open = 130;
int gate1_close = 30;
int gate2_open = 30;
int gate2_close = 130;

// Flags
bool trainFromLeft = false;
bool trainFromRight = false;
bool gateClosed = false;

// Timing
unsigned long lastTrainTime = 0;
const unsigned long cooldown = 3000; // 3 seconds

// Buzzer control
bool buzzerActive = false;
unsigned long buzzerStartTime = 0;
unsigned long buzzerDuration = 0;
unsigned long lastBuzzToggle = 0;
bool buzzerState = false;

long readDistance(int trigPin, int echoPin) {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);
  long duration = pulseIn(echoPin, HIGH, 30000);
  return duration * 0.034 / 2;
}

void setup() {
  Serial.begin(9600);
  lcd.init();
  lcd.backlight();

  pinMode(trig1, OUTPUT);
  pinMode(echo1, INPUT);
  pinMode(trig2, OUTPUT);
  pinMode(echo2, INPUT);
  pinMode(trig3, OUTPUT);
  pinMode(echo3, INPUT);

  pinMode(redLED, OUTPUT);
  pinMode(greenLED, OUTPUT);
  pinMode(buzzer, OUTPUT);
  digitalWrite(buzzer, LOW);

  gate1.attach(8);
  gate2.attach(9);

  openGate();
  lcd.setCursor(0, 0);
  lcd.print("Railway Crossing");
  lcd.setCursor(0, 1);
  lcd.print("System Ready");
  delay(2000);
  lcd.clear();
}

void loop() {
  unsigned long currentTime = millis();

  long dLeft = readDistance(trig1, echo1);
  long dRight = readDistance(trig3, echo3);

  Serial.print("Left: "); Serial.print(dLeft);
  Serial.print("  Right: "); Serial.println(dRight);

  // Handle non-blocking buzzer
  handleBuzzer(currentTime);

  // Prevent false triggers during cooldown
  if (currentTime - lastTrainTime < cooldown) {
    delay(200);
    return;
  }

  // Train from left
  if (dLeft < threshold && !gateClosed) {
    trainFromLeft = true;
    closeGate();
    lcd.clear();
    lcd.print("Train From Left");
    startBuzzer(5000);  // Start buzzer for up to 5s
  }

  // Train from right
  if (dRight < threshold && !gateClosed) {
    trainFromRight = true;
    closeGate();
    lcd.clear();
    lcd.print("Train From Right");
    startBuzzer(5000);  // Start buzzer for up to 5s
  }

  // Train cleared (left to right)
  if (trainFromLeft && dRight < threshold) {
    stopBuzzer();  // ✅ Stop buzzer immediately
    lcd.clear();
    lcd.print("Train Cleared");
    lcd.setCursor(0, 1);
    lcd.print("Opening Gate...");
    openGate();
    trainFromLeft = false;
    lastTrainTime = millis();
  }

  // Train cleared (right to left)
  if (trainFromRight && dLeft < threshold) {
    stopBuzzer();  // ✅ Stop buzzer immediately
    lcd.clear();
    lcd.print("Train Cleared");
    lcd.setCursor(0, 1);
    lcd.print("Opening Gate...");
    openGate();
    trainFromRight = false;
    lastTrainTime = millis();
  }

  delay(150);
}

// ===========================
// Helper functions
// ===========================

void closeGate() {
  gate1.write(gate1_close);
  gate2.write(gate2_close);
  digitalWrite(redLED, HIGH);
  digitalWrite(greenLED, LOW);
  gateClosed = true;
}

void openGate() {
  gate1.write(gate1_open);
  gate2.write(gate2_open);
  digitalWrite(redLED, LOW);
  digitalWrite(greenLED, HIGH);
  gateClosed = false;
}

// ✅ Start buzzer (non-blocking)
void startBuzzer(unsigned long durationMs) {
  buzzerActive = true;
  buzzerStartTime = millis();
  buzzerDuration = durationMs;
  lastBuzzToggle = millis();
  buzzerState = true;
  digitalWrite(buzzer, HIGH);
}

// ✅ Stop buzzer immediately
void stopBuzzer() {
  buzzerActive = false;
  digitalWrite(buzzer, LOW);
  buzzerState = false;
}

// ✅ Handle buzzer toggling without blocking
void handleBuzzer(unsigned long currentTime) {
  if (buzzerActive) {
    if (currentTime - lastBuzzToggle >= 200) { // toggle every 200 ms
      buzzerState = !buzzerState;
      digitalWrite(buzzer, buzzerState);
      lastBuzzToggle = currentTime;
    }
    if (currentTime - buzzerStartTime >= buzzerDuration) {
      stopBuzzer(); // auto-stop after duration
    }
  }
}


