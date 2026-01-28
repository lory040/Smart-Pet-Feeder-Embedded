#include <Servo.h>
#include <EEPROM.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

#define EEPROM_ADRESA_PORTII 0
#define EEPROM_ADRESA_INTERVAL 10

#define servoPin 9
#define buttonPlusPin 8
#define buttonIntervalPin 7
#define buttonStartPin 5
#define ledPin 13
#define switchPin 6         // întrerupător (simulat cu buton)
#define ledLipsaPin 4       // LED pentru lipsă mâncare

Servo servo;
LiquidCrystal_I2C lcd(0x27, 16, 2);

int portii = 1;
const unsigned long optiuniIntervale[] = {1*60000UL, 2*60000UL, 3*60000UL, 5*60000UL};
int indexInterval = 2;
unsigned long intervalHranire = optiuniIntervale[indexInterval];
unsigned long lastFeeding = 0;
unsigned long lastDebounce = 0;
unsigned long startPressTime = 0;

bool startHranire = false;

void setup() {
  Serial.begin(9600);

  pinMode(buttonPlusPin, INPUT_PULLUP);
  pinMode(buttonIntervalPin, INPUT_PULLUP);
  pinMode(buttonStartPin, INPUT_PULLUP);
  pinMode(ledPin, OUTPUT);
  pinMode(switchPin, INPUT_PULLUP);
  pinMode(ledLipsaPin, OUTPUT);

  digitalWrite(ledPin, LOW);
  digitalWrite(ledLipsaPin, LOW);

  lcd.init();
  lcd.backlight();

  EEPROM.get(EEPROM_ADRESA_PORTII, portii);
  EEPROM.get(EEPROM_ADRESA_INTERVAL, indexInterval);
  indexInterval = constrain(indexInterval, 0, 3);
  intervalHranire = optiuniIntervale[indexInterval];

  afiseazaPeLCD();
}

void loop() {
  unsigned long now = millis();

  // Verificare lipsă mâncare
  bool lipsaMancare = digitalRead(switchPin) == HIGH;
  if (lipsaMancare) {
    digitalWrite(ledLipsaPin, HIGH);

    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print(" Lipsa mancare!");
    lcd.setCursor(0, 1);
    lcd.print("   !Verifica!");
    delay(500); // reduce flickering
    return; // oprește execuția restului din loop
  } else {
    digitalWrite(ledLipsaPin, LOW);
  }

  // Crește porțiile (maxim 8, apoi revine la 1)
  if (digitalRead(buttonPlusPin) == LOW && now - lastDebounce > 300) {
    portii++;
    if (portii > 8) portii = 1;
    lastDebounce = now;
    buzz();

    if (startHranire) {
      lastFeeding = now; // Resetare cronometru
    }

    afiseazaPeLCD();
  }

  // Schimbă intervalul
  if (digitalRead(buttonIntervalPin) == LOW && now - lastDebounce > 300) {
    indexInterval = (indexInterval + 1) % 4;
    intervalHranire = optiuniIntervale[indexInterval];
    lastDebounce = now;
    buzz();

    if (startHranire) {
      lastFeeding = now; // Resetare cronometru
    }

    afiseazaPeLCD();
  }

  // START apăsare scurtă = pornește cronometru
  // START apăsare lungă (>2000ms) = hrănire imediată
  if (digitalRead(buttonStartPin) == LOW) {
    if (startPressTime == 0) startPressTime = now;
  } else if (startPressTime != 0) {
    unsigned long pressDuration = now - startPressTime;

    if (pressDuration >= 2000) {
      hranire(portii);
      Serial.println("Hrănire manuală activată.");
    } else if (now - lastDebounce > 300) {
      EEPROM.put(EEPROM_ADRESA_PORTII, portii);
      EEPROM.put(EEPROM_ADRESA_INTERVAL, indexInterval);
      intervalHranire = optiuniIntervale[indexInterval];
      lastFeeding = now;
      startHranire = true;
      Serial.println("Hrănirea automată pornită.");
    }

    buzz();
    lastDebounce = now;
    startPressTime = 0;
    afiseazaPeLCD();
  }

  // Hrănire automată
  if (startHranire && now - lastFeeding >= intervalHranire) {
    hranire(portii);
    lastFeeding = now;
  }

  // Actualizare afișaj la fiecare secundă
  static unsigned long lastDisplayUpdate = 0;
  if (now - lastDisplayUpdate >= 1000) {
    afiseazaPeLCD();
    lastDisplayUpdate = now;
  }

  delay(10);
}

void hranire(int portii) {
  Serial.print("Hrănesc cu "); Serial.print(portii); Serial.println(" porții.");
  servo.attach(servoPin);
  for (int i = 0; i < portii; i++) {
    servo.write(120);
    delay(180);
    servo.write(90);
    delay(300);
  }
  servo.detach();
  buzz(); // semnal vizual după hrănire

  // Simulare vibrație pentru deblocare
  servo.attach(servoPin);
  for (int i = 0; i < 3; i++) {
    servo.write(100); delay(100);
    servo.write(80);  delay(100);
  }
  servo.write(90); // poziție neutră
  delay(200);
  servo.detach();
}

void buzz() {
  digitalWrite(ledPin, HIGH);
  delay(100);
  digitalWrite(ledPin, LOW);
}

void afiseazaPeLCD() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Portii: ");
  lcd.print(portii);
  lcd.print(" ");

  if (startHranire) {
    long timpRamaseMs = intervalHranire - (millis() - lastFeeding);
    if (timpRamaseMs < 0) timpRamaseMs = 0;

    if (timpRamaseMs > 60000UL) {
      long tRamMin = timpRamaseMs / 60000UL;
      lcd.print(" ");
      lcd.print(" ");
      lcd.print(tRamMin);
      lcd.print("min");
    } else {
      long tRamSec = timpRamaseMs / 1000UL;
      lcd.print(" ");
      lcd.print(" ");
      lcd.print(tRamSec);
      lcd.print("s");
    }
  }

  lcd.setCursor(0, 1);
  lcd.print("Interval: ");
  lcd.print(intervalHranire / 60000UL);
  lcd.print("min");
}
