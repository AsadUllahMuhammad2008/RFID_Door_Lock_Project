// RFID access-control sketch for the Arduino Uno.
// A recognized card moves the servo to the unlocked position for five seconds.
// The LCD, LEDs, and buzzer give feedback; unknown cards are denied.

// Libraries for the RC522 RFID reader, I2C LCD, and servo motor.
#include <SPI.h>
#include <MFRC522.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <Servo.h>

// Arduino pins connected to the parts in the circuit diagram.
constexpr byte RFID_SS_PIN = 10;  // RC522 SDA/SS: selects the RFID reader on SPI
constexpr byte RFID_RST_PIN = 9;  // RC522 reset
constexpr byte SERVO_PIN = 6;     // Servo signal wire
constexpr byte GREEN_LED_PIN = 4; // Green access-granted indicator
constexpr byte RED_LED_PIN = 5;   // Red locked/access-denied indicator
constexpr byte BUZZER_PIN = 8;    // Piezo speaker

// Servo positions and how long access remains unlocked.
constexpr byte LOCKED_ANGLE = 0;
constexpr byte UNLOCKED_ANGLE = 90;
constexpr unsigned long UNLOCK_TIME_MS = 5000;

// Replace this example UID with the UID of the card that should be accepted.
// The sketch prints scanned UIDs to Serial Monitor to help identify a card.
const char AUTHORIZED_UID[] = "A3 41 7C 1E";

// Create one software object for each connected peripheral.
MFRC522 rfid(RFID_SS_PIN, RFID_RST_PIN);
LiquidCrystal_I2C lcd(0x27, 16, 2); // 16-column, 2-row LCD at I2C address 0x27
Servo lockServo;

// State used to time the automatic relock without stopping RFID scanning.
bool isUnlocked = false;
unsigned long unlockStartedAt = 0;

// Read the UID bytes from the last scanned card and format them as uppercase
// hexadecimal pairs separated by spaces, e.g. "A3 41 7C 1E".
String readUidString()
{
  String uid;
  for (byte i = 0; i < rfid.uid.size; ++i)
  {
    if (rfid.uid.uidByte[i] < 0x10) uid += '0'; // Keep each byte two digits
    uid += String(rfid.uid.uidByte[i], HEX);
    if (i + 1 < rfid.uid.size) uid += ' ';      // Separate bytes for readability
  }
  uid.toUpperCase(); // Match the format used by AUTHORIZED_UID
  return uid;
}

// Clear the LCD and display a message on its two rows.
void showMessage(const char *line1, const char *line2)
{
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print(line1);
  lcd.setCursor(0, 1);
  lcd.print(line2);
}

// Return the lock to its default state and show the prompt to scan a card.
void setLocked()
{
  isUnlocked = false;
  lockServo.write(LOCKED_ANGLE);
  digitalWrite(GREEN_LED_PIN, LOW);
  digitalWrite(RED_LED_PIN, HIGH);
  showMessage("Access control", "Scan your card");
}

// Unlock the servo, show success indicators, and start the relock timer.
void grantAccess()
{
  isUnlocked = true;
  unlockStartedAt = millis();
  lockServo.write(UNLOCKED_ANGLE);
  digitalWrite(GREEN_LED_PIN, HIGH);
  digitalWrite(RED_LED_PIN, LOW);
  tone(BUZZER_PIN, 1600, 180); // Brief, high-pitched success beep
  showMessage("Access granted", "Unlocked 5 sec");
}

void setup()
{
  // Prepare the indicator and buzzer pins for output and enable UID logging.
  pinMode(GREEN_LED_PIN, OUTPUT);
  pinMode(RED_LED_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  Serial.begin(9600);

  // Start I2C and initialize the LCD. Turn on its backlight so text is visible.
  Wire.begin();
  lcd.init();
  lcd.backlight();

  // Attach the servo, then start the SPI bus and RFID reader.
  lockServo.attach(SERVO_PIN);
  SPI.begin();
  rfid.PCD_Init();

  // Begin in the locked state with the normal card-scanning prompt.
  setLocked();
  Serial.println(F("RFID access control ready. Scan a card to read its UID."));
}

void loop()
{
  // Relock when the configured access time has elapsed. Subtraction remains
  // safe across the millis() counter rollover.
  if (isUnlocked && millis() - unlockStartedAt >= UNLOCK_TIME_MS)
  {
    setLocked();
  }

  // Continue the loop until a new card is present and its UID is read.
  if (!rfid.PICC_IsNewCardPresent() || !rfid.PICC_ReadCardSerial()) return;

  // Print the scanned UID so it can be copied into AUTHORIZED_UID if needed.
  const String scannedUid = readUidString();
  Serial.print(F("Card UID: "));
  Serial.println(scannedUid);

  // Unlock only when the entire scanned UID matches the configured UID.
  if (AUTHORIZED_UID[0] != '\0' && scannedUid.equals(AUTHORIZED_UID))
  {
    grantAccess();
  }
  else
  {
    // Any other card is denied: sound a warning and show the denial message.
    tone(BUZZER_PIN, 450, 500);
    digitalWrite(RED_LED_PIN, HIGH);
    digitalWrite(GREEN_LED_PIN, LOW);
    showMessage("Access denied", "Unknown card");
    delay(1200); // Leave the denial message visible briefly
    if (!isUnlocked) setLocked(); // Restore the waiting prompt if still locked
  }

  // End communication with this card so the reader can handle the next scan.
  rfid.PICC_HaltA();
  rfid.PCD_StopCrypto1();
}
