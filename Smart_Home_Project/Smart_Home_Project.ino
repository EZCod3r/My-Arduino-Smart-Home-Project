#include <Servo.h>
#include <SPI.h>
#include <MFRC522.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

/* ================= RFID ================= */
#define SS_PIN 10
#define RST_PIN 9
MFRC522 rfid(SS_PIN, RST_PIN);

// Correct RFID UID
byte correctUID[4] = {0xB3, 0x85, 0x15, 0x56};

/* ================= LCD ================= */
LiquidCrystal_I2C lcd(0x27, 16, 2);

/* ================= SERVOS ================= */
Servo doorServo;
Servo laundryServo;

#define DOOR_SERVO_PIN    6
#define LAUNDRY_SERVO_PIN 5

int laundryPos = 0;   // 0 = closed, 90 = open

/* ================= RAIN SENSOR ================= */
#define RAIN_PIN 2   // Digital rain sensor output

/* ================= LEDs ================= */
#define GREEN_LED   7
#define RED_LED     8
#define YELLOW_LED  A2
#define BLUE_LED    A3

/* ================= DOOR TIMER ================= */
unsigned long doorOpenedTime = 0;
bool doorIsOpen = false;

/* ================= GAS SENSOR ================= */
// int GAS_Red_led = 4;
int GAS_Green_led = 3;
int GAS_sensor_pin = A0;
int GAS_sensor_thres = 400;
int buzzerPin = 4;
/* ================================================= */
void setup() {
  Serial.begin(9600);

  // LEDs
  pinMode(GREEN_LED, OUTPUT);
  pinMode(RED_LED, OUTPUT);
  pinMode(YELLOW_LED, OUTPUT);
  pinMode(BLUE_LED, OUTPUT);

  // Rain sensor
  pinMode(RAIN_PIN, INPUT);

  // Gas sensor
  // pinMode(GAS_Red_led,OUTPUT);
  pinMode(GAS_Green_led,OUTPUT);
  pinMode(GAS_sensor_pin,INPUT);
  pinMode(buzzerPin, OUTPUT);

  // Servos
  doorServo.attach(DOOR_SERVO_PIN);
  laundryServo.attach(LAUNDRY_SERVO_PIN);

  doorServo.write(0);      // Door closed
  laundryServo.write(0);   // Laundry closed

  // RFID
  SPI.begin();
  rfid.PCD_Init();

  // LCD
  lcd.init();
  lcd.backlight();
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("System Ready");
  lcd.setCursor(0, 1);
  lcd.print("Tap Card");

  // LED states
  digitalWrite(GREEN_LED, LOW);
  digitalWrite(RED_LED, HIGH);
  digitalWrite(YELLOW_LED, LOW);
  digitalWrite(BLUE_LED, LOW);

  Serial.println("System Ready");

}

/* ================= DOOR FUNCTIONS ================= */

void openDoor() {
  if (!doorIsOpen) {
    doorServo.write(110);
    digitalWrite(GREEN_LED, HIGH);
    digitalWrite(RED_LED, LOW);

    lcd.clear();
    lcd.print("Door OPEN");

    doorOpenedTime = millis();
    doorIsOpen = true;

    Serial.println("Door Opened");
  }
}

void closeDoor() {
  doorServo.write(0);
  digitalWrite(GREEN_LED, LOW);
  digitalWrite(RED_LED, HIGH);

  lcd.clear();
  lcd.print("Door CLOSED");
  delay(2000);

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Tap Card");

  doorIsOpen = false;
  Serial.println("Door Closed");
}

/* ================= RFID ================= */

bool checkUID(byte *uid) {
  for (byte i = 0; i < 4; i++) {
    if (uid[i] != correctUID[i]) return false;
  }
  return true;
}

void wrongCard() {
  lcd.clear();
  lcd.print("ACCESS DENIED");

  for (byte i = 0; i < 4; i++) {
    digitalWrite(RED_LED, HIGH);
    delay(250);
    digitalWrite(RED_LED, LOW);
    delay(250);
  }

  lcd.clear();
  lcd.print("Tap Card");
}

/* ================= RAIN SERVO ================= */

void handleRainSensor() {
  int rainValue = digitalRead(RAIN_PIN);

  // NO RAIN → close laundry
  if (rainValue == LOW && laundryPos == 90) {
    digitalWrite(YELLOW_LED, LOW);
    digitalWrite(BLUE_LED, HIGH);

    for (int pos = 90; pos >= 0; pos--) {
      laundryServo.write(pos);
      delay(10);
    }
    laundryPos = 0;
  }

  // RAIN → open laundry
  else if (rainValue == HIGH && laundryPos == 0) {
    digitalWrite(BLUE_LED, LOW);
    digitalWrite(YELLOW_LED, HIGH);

    for (int pos = 0; pos <= 90; pos++) {
      laundryServo.write(pos);
      delay(10);
    }
    laundryPos = 90;
  }
}

/* ================= MAIN LOOP ================= */

void loop() {

  handleRainSensor();

  // ---------- Bluetooth / Serial ----------
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();

    if (cmd == "1") openDoor();
    else if (cmd == "0") closeDoor();
  }

  // ---------- Auto close after 10s ----------
  if (doorIsOpen && millis() - doorOpenedTime >= 10000) {
    closeDoor();
  }

  // ---------- RFID ----------
  if (rfid.PICC_IsNewCardPresent() && rfid.PICC_ReadCardSerial()) {

    if (checkUID(rfid.uid.uidByte)) {
      openDoor();
    } else {
      wrongCard();
    }

    rfid.PICC_HaltA();
  }
  //-----------Gas sensor-----------
  int Gas_value= analogRead(A0);
  if (Gas_value > GAS_sensor_thres){

    // digitalWrite(GAS_Red_led,HIGH);
    digitalWrite(GAS_Green_led,LOW);
    Serial.println("Gas leak Detected!");
    tone(buzzerPin, 1000);  
    delay(1000);
    noTone(buzzerPin);
    delay(1000);
    

  }
  else{
    // digitalWrite(GAS_Red_led,LOW);
    digitalWrite(GAS_Green_led,HIGH);
    Serial.println("No Gas Detected.");

  }
  delay(100);
}
