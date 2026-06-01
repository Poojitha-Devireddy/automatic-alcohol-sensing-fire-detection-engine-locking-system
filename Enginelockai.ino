#include <Wire.h>
#include <LiquidCrystal_I2C.h> // Use "LiquidCrystal_I2C by John Rickman" from Library Manager
#include <TinyGPS++.h>
#include <HardwareSerial.h>

LiquidCrystal_I2C lcd(0x27, 16, 2);

// ESP32 Hardware Serial: UART1 for GSM, UART2 for GPS
HardwareSerial gsm(1); // GSM module
HardwareSerial gpsSerial(2); // GPS module
TinyGPSPlus gps;

// ESP32 GPIO pins - change these to match your wiring
const int alcohol = 32; // was D5
const int flame = 33; // was D6
const int buzzer = 25; // was D7

// Motor pins - avoid GPIO 0, 2, 12, 15 which are strapping pins
const int motor1 = 26; // was D0
const int motor2 = 27; // was D8

// I2C pins for LCD
const int SDA_PIN = 21;
const int SCL_PIN = 22;

// Phone Numbers
String numbers[7] = {
  "7013500724", "7569374346", "9030925445", "9291900900",
  "7386961078", "9515591690", "9553331108"
};

bool alcoholSent = false;
bool fireSent = false;

void setup() {
  Serial.begin(9600); // USB debug monitor

  // GPS: NEO-6M TX -> GPIO16, RX -> GPIO17
  gpsSerial.begin(9600, SERIAL_8N1, 16, 17);

  // GSM: SIM800L TX -> GPIO18, RX -> GPIO19
  gsm.begin(9600, SERIAL_8N1, 18, 19);

  Wire.begin(SDA_PIN, SCL_PIN); // LCD on GPIO21=SDA, GPIO22=SCL
  lcd.init();
  lcd.backlight();

  pinMode(alcohol, INPUT);
  pinMode(flame, INPUT);
  pinMode(buzzer, OUTPUT);
  pinMode(motor1, OUTPUT);
  pinMode(motor2, OUTPUT);

  motorON();

  lcd.setCursor(0, 0);
  lcd.print("Vehicle System");
  delay(3000);

  // GSM Init
  gsm.println("AT");
  delay(2000);
  gsm.println("AT+CMGF=1");
  delay(2000);
}

void loop() {
  // Read GPS from UART2, not from USB Serial
  while (gpsSerial.available()) {
    gps.encode(gpsSerial.read());
  }

  // ALCOHOL DETECT
  if (digitalRead(alcohol) == LOW) {
    lcd.clear();
    lcd.print("Alcohol Detect");
    motorOFF();
    beep();
    if (!alcoholSent) {
      sendSMS("ALCOHOL DETECTED");
      alcoholSent = true;
    }
    delay(2000);
  }
  // FIRE DETECT
  else if (digitalRead(flame) == LOW) {
    lcd.clear();
    lcd.print("FIRE DETECT");
    motorOFF();
    beep();
    if (!fireSent) {
      sendSMS("FIRE DETECTED");
      fireSent = true;
    }
    delay(2000);
  }
  // NORMAL
  else {
    lcd.clear();
    lcd.print("System Normal");
    digitalWrite(buzzer, LOW);
    motorON();
    alcoholSent = false;
    fireSent = false;
    delay(1000);
  }
}

void motorON() {
  digitalWrite(motor1, HIGH);
  digitalWrite(motor2, HIGH);
}

void motorOFF() {
  digitalWrite(motor1, LOW);
  digitalWrite(motor2, LOW);
}

void beep() {
  for (int i = 0; i < 3; i++) {
    digitalWrite(buzzer, HIGH);
    delay(300);
    digitalWrite(buzzer, LOW);
    delay(300);
  }
}

void sendSMS(String text) {
  String location = "";
  if (gps.location.isValid()) {
    location = " https://maps.google.com/?q=";
    location += String(gps.location.lat(), 6);
    location += ",";
    location += String(gps.location.lng(), 6);
  } else {
    location = " GPS not available";
  }

  String message = text + location;

  for (int i = 0; i < 7; i++) {
    gsm.print("AT+CMGS=\"");
    gsm.print(numbers[i]);
    gsm.println("\"");
    delay(2000);
    gsm.print(message);
    gsm.write(26); // CTRL+Z
    delay(8000);
  }
}