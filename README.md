# RFID-Based Smart Door Lock

An Arduino Uno access-control prototype that reads RFID card UIDs with an MFRC522 module. A configured card is granted access: the servo moves to the unlocked position for five seconds, the green LED turns on, and the buzzer gives a short confirmation beep. Unknown cards are denied and trigger a warning tone and LCD message.

**Prototype notice:** This project demonstrates basic RFID-based access control. It is not suitable as the sole security mechanism for a real door. UID-only checks can be copied or emulated, and a small hobby servo is not a certified door lock.

## Features
- Reads RFID cards using the MFRC522 reader over SPI.
- Compares the scanned UID with one configured authorized UID.
- Moves a servo to the unlocked position for five seconds after a match.
- Shows access status on a 16x2 I2C LCD.
- Uses green and red LEDs for access indication.
- Uses different buzzer tones for accepted and rejected cards.
- Prints scanned UIDs to the Serial Monitor at 9600 baud.
- Uses millis() for the five-second relock timer, so normal relocking does not require a long blocking delay.

## Hardware components

|Component  |  Purpose|
|-----------|---------|
|Arduino Uno  |  Main controller|
|MFRC522 RFID reader  |  Reads RFID card/tag UIDs|
|RFID card or key fob  |  Access credential|
|16x2 LCD with I2C backpack  |  Displays prompts and access status|
|Servo motor  |  Demonstrates locked/unlocked movement|
|Green LED  |  Access granted indicator|
|Red LED  |  Locked / access denied indicator|
|Piezo buzzer  |  Audible feedback|
|Breadboard and jumper wires  |  Prototyping connections|
|Current-limiting resistors  |  Protect the LEDs|
|Suitable regulated power supplies  |  Power the Uno, RFID reader, LCD, and servo|

## Pin connections

The table reflects the Arduino sketch. For the Uno, the MFRC522 uses the hardware SPI pins shown below.

|Module / signal    |    Arduino Uno connection    |    Notes|
|-------------------|------------------------------|---------|
|MFRC522 SDA / SS    |    D10    |    Chip select; the RC522 pin labelled SDA is used as SPI SS here, not I2C SDA.|
|MFRC522 SCK    |    D13    |    SPI clock|
|MFRC522 MOSI    |    D11    |    SPI controller-out / peripheral-in|
|MFRC522 MISO    |    D12    |    SPI controller-in / peripheral-out|
|MFRC522 RST    |    D9    |    Reset|
|MFRC522 3.3V    |    3.3V    |    Do not connect the RC522 supply pin to 5V.|
|MFRC522 GND    |    GND    |    Common ground|
|I2C LCD SDA    |    A4    |    Uno I2C data|
|I2C LCD SCL    |    A5    |    Uno I2C clock|
|I2C LCD VCC / GND    |    5V / GND    |    Confirm the backpack's supply requirements.|
|Servo signal    |    D6    |    Servo red and ground wires need an appropriate supply.|
|Green LED anode    |    D4 through resistor    |    LED cathode to GND|
|Red LED anode    |    D5 through resistor    |    LED cathode to GND|
|Buzzer signal    |    D8    |    Other buzzer terminal to GND; check whether the part is active or passive.|

**Power and grounding:** A servo can draw current surges that reset or destabilize an Uno. Prefer a separate regulated servo supply with enough current for the motor. Connect the servo supply ground to Arduino GND so the signal has a shared reference. Do not feed an unregulated battery pack into the Uno's VIN/barrel input unless its voltage is within the board's specified input range. Keep the MFRC522 powered from 3.3V.

## Important circuit-diagram check: LCD interface

The sketch includes LiquidCrystal_I2C.h and creates the display with LiquidCrystal_I2C lcd(0x27, 16, 2). It therefore expects a 16x2 LCD fitted with an **I2C backpack**, connected using four wires: VCC, GND, SDA (A4), and SCL (A5) on an Uno.

Confirm that 0x27 is the backpack's actual I2C address; some modules use a different address, such as 0x3F.

## Software requirements

Install the following libraries through the Arduino IDE Library Manager (or their equivalent library packages):

- **MFRC522:** RFID reader support.
- **LiquidCrystal_I2C:** I2C character LCD support. Use a library version compatible with the lcd.init() API used in this sketch.
- **Servo:** servo motor control (normally included with the Arduino AVR board package).

The sketch also uses the built-in SPI and Wire libraries.

## Configure and upload

**1.** Connect the components according to the pin table and verify the power connections, especially the RC522 3.3V supply and the servo's external supply/common ground.

**2.** Open the sketch in Arduino IDE and select Arduino Uno and the correct serial port.

**3.** Install the required libraries.

**4.** Upload the sketch.

**5.** Open Tools > Serial Monitor and set the baud rate to 9600.

**6.** Scan a card. The Serial Monitor prints a UID such as A3 41 7C 1E.

**7.** Replace the example value in AUTHORIZED_UID with the UID of the card you intend to accept, preserving the uppercase, two-digit, space-separated format.

**8.** Upload the sketch again and test both the authorized card and an unknown card.

The configured example is:
```
const char AUTHORIZED_UID[] = "A3 41 7C 1E";
```
Replace it with your own scanned UID. Do not treat the example UID as a universal card ID.

## How the program works

**1.** setup() configures the output pins, starts Serial, initializes the I2C LCD, attaches the servo, starts SPI, initializes the RC522, and sets the lock to its default state.

**2.** setLocked() moves the servo to LOCKED_ANGLE, turns the red LED on, turns the green LED off, and displays the scan prompt.

**3.** loop() checks whether the five-second unlock period has elapsed using millis().

**4.** When a card is detected, readUidString() formats its UID as uppercase hexadecimal bytes separated by spaces, and the result is printed to Serial.

**5.** If the UID matches AUTHORIZED_UID, grantAccess() moves the servo to UNLOCKED_ANGLE, turns on the green LED, sounds a short beep, and starts the relock timer.

**6.** Any other UID is denied, a warning tone is played, and the LCD displays an access-denied message.

**7.** The reader is told to halt the card session so it can process a later scan.

Adjustable settings
These constants near the top of the sketch control the main behavior:
constexpr byte LOCKED_ANGLE = 0;
constexpr byte UNLOCKED_ANGLE = 90;
constexpr unsigned long UNLOCK_TIME_MS = 5000;
const char AUTHORIZED_UID[] = "A3 41 7C 1E";
Adjust the servo angles to suit the mechanism, but check that the servo linkage does not bind at either endpoint. The five-second interval is in milliseconds.
Test checklist
- [ ] On power-up, the servo moves to the locked angle and the LCD prompts for a card.
- [ ] The MFRC522 reads a card and prints its UID in the Serial Monitor.
- [ ] The configured UID is accepted: servo moves, green LED turns on, and the success beep sounds.
- [ ] After five seconds, the servo returns to the locked angle and the red LED turns on.
- [ ] An unrecognized UID shows an access-denied message and sounds the warning tone.
- [ ] Repeated scans do not cause resets, brownouts, or loose-wire behavior.
- [ ] The LCD works at the configured I2C address.
Known limitations and possible improvements
- UID-only authentication: the sketch compares a card UID, not cryptographically authenticated credentials. Some RFID UIDs can be copied or emulated. Do not use this as production-grade access control.
- Unauthorized scan while unlocked: in the current sketch, an unknown card changes the LEDs and LCD to the denied state but does not immediately command the servo to relock. The original unlock timer continues. Consider explicitly deciding whether a denied scan should leave the existing unlock interval unchanged or force an immediate lock.
- Blocking denial message: delay(1200) pauses card scanning briefly after a rejected card. A non-blocking timer could improve responsiveness.
- Mechanical security: a hobby servo and a breadboard circuit are demonstration hardware, not a secure door strike or fail-safe locking assembly.
- Power integrity: insufficient servo current can cause resets. Use a suitable regulated supply and common ground.
- UID format and memory: for a more robust embedded implementation, consider fixed-size UID byte comparisons instead of Arduino String objects.
Repository structure
A simple layout for the GitHub repository is:
rfid-based-smart-door-lock/
├── README.md
├── RFID_Access_Control.ino
└── rfid_door_lock_assets/
    └── rfid-door-lock-circuit.png
Save this document as README.md, put your Arduino sketch in the repository (for example, as RFID_Access_Control.ino), and keep the circuit image at the path shown above so the README image renders on GitHub.
License
Add the license you choose as a LICENSE file in the repository. Until a license is included, do not assume that others have permission to reuse, modify, or distribute the project.
