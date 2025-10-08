#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <HID-Project.h>

#define buttonPin 4
#define ledPin 13
#define encA 5
#define encB 6

LiquidCrystal_I2C lcd(0x27,16,2);

bool lastButtonState = HIGH;
unsigned long buttonPressStart = 0;
bool buttonPressed = false;
bool blinkState = false;

int lastEncA = LOW;
int mode = 0; // 0=Volume, 1=Scroll
int volumeLevel = 10; // Startwert (synchron zu echter Lautstärke)

unsigned long lastKeyMillis = 0;
const unsigned long keyInterval = 40;
unsigned long lastBlinkMillis = 0;
bool isLongPressActive = false;

void setup() {
  pinMode(buttonPin, INPUT_PULLUP);
  pinMode(ledPin, OUTPUT);
  pinMode(encA, INPUT_PULLUP);
  pinMode(encB, INPUT_PULLUP);

  BootKeyboard.begin();
  Consumer.begin();

  lcd.init();
  lcd.backlight();
  lcd.clear();
  lcd.setCursor(0,0);
  lcd.print("Sync Volume...");
  lcd.setCursor(0,1);
  lcd.print("Please wait");

  // --- Lautstärke auf definierten Wert bringen ---
  for (int i = 0; i < 50; i++) {     // runter auf 0 %
    Consumer.write(MEDIA_VOLUME_DOWN);
    delay(10);
  }
  for (int i = 0; i < 5; i++) {     // hoch auf 10 %
    Consumer.write(MEDIA_VOLUME_UP);
    delay(10);
  }

  volumeLevel = 10;
  delay(200);

  lcd.clear();
  lcd.setCursor(0,0);
  lcd.print("Ready....");
  updateLCD();
}

void loop() {
  bool reading = digitalRead(buttonPin);

  if (reading == LOW && !buttonPressed) {
    buttonPressed = true;
    buttonPressStart = millis();
  }

  if (buttonPressed && (millis() - buttonPressStart > 500)) {
    if (!isLongPressActive) {
      isLongPressActive = true;
      lastBlinkMillis = millis();
    }
    if (millis() - lastBlinkMillis > 250) {
      blinkState = !blinkState;
      lcd.setCursor(0,0);
      if (blinkState) {
        lcd.print("Mode: ");
        lcd.print((mode == 0) ? "Volume     " : "Scroll     ");
      } else {
        lcd.print("                ");
      }
      lastBlinkMillis = millis();
    }
  }

  if (reading == HIGH && buttonPressed) {
    unsigned long pressDuration = millis() - buttonPressStart;
    buttonPressed = false;
    isLongPressActive = false;

    if (pressDuration < 500) {
      Consumer.write(MEDIA_VOLUME_MUTE);
      lcd.setCursor(0,0);
      lcd.print("Muted            ");
      delay(250);
    } else {
      mode = !mode;
      lcd.setCursor(0,0);
      lcd.print("Mode: ");
      lcd.print((mode == 0) ? "Volume     " : "Scroll     ");
      delay(200);
    }
    updateLCD();
  }

  int encAState = digitalRead(encA);
  int encBState = digitalRead(encB);

  if (encAState != lastEncA) {
    unsigned long now = millis();
    if (now - lastKeyMillis >= keyInterval) {
      if (encBState != encAState) {
        if (mode == 0) {
          Consumer.write(MEDIA_VOLUME_UP);
          if (volumeLevel < 100) volumeLevel += 2;
        } else {
          BootKeyboard.press(KEY_UP_ARROW);
          BootKeyboard.release(KEY_UP_ARROW);
        }
      } else {
        if (mode == 0) {
          Consumer.write(MEDIA_VOLUME_DOWN);
          if (volumeLevel > 0) volumeLevel -= 2;
        } else {
          BootKeyboard.press(KEY_DOWN_ARROW);
          BootKeyboard.release(KEY_DOWN_ARROW);
        }
      }
      lastKeyMillis = now;
      updateLCD();
    }
  }
  lastEncA = encAState;
}

void updateLCD() {
  lcd.setCursor(0,1);
  if (mode == 0) {
    lcd.print("Vol: ");
    if (volumeLevel < 10) lcd.print(" ");
    lcd.print(volumeLevel);
    lcd.print("%   ");
  } else {
    lcd.print("Scroll Mode      ");
  }
}
