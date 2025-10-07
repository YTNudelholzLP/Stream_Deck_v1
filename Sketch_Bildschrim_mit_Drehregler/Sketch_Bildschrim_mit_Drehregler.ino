#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <HID-Project.h>

#define buttonPin 4
#define ledPin 13
#define encA 5
#define encB 6

LiquidCrystal_I2C lcd(0x27,16,2);

bool lastButtonState = HIGH;
unsigned long lastDebounceMillis = 0;
const unsigned long debounceDelay = 50;

int lastEncA = LOW;
int mode = 0; // 0=Lautstärke, 1=Scroll
int volumeLevel = 50;

unsigned long lastKeyMillis = 0;
const unsigned long keyInterval = 50; // Mindestabstand zwischen Keypresses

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
  lcd.print("Bereit...");
  updateLCD();
}

void loop() {
  // --- Taster Moduswechsel ---
  bool reading = digitalRead(buttonPin);
  if (reading != lastButtonState) lastDebounceMillis = millis();
  if ((millis() - lastDebounceMillis) > debounceDelay) {
    static bool buttonStateStable = HIGH;
    if (reading != buttonStateStable) {
      buttonStateStable = reading;
      if (buttonStateStable == LOW) {
        mode = 1 - mode;
        lcd.setCursor(0,0);
        lcd.print(mode == 0 ? "Modus: Lautst." : "Modus: Scroll ");
        delay(200);
      }
    }
  }
  lastButtonState = reading;

  // --- Rotary Encoder ---
  int encAState = digitalRead(encA);
  int encBState = digitalRead(encB);

  if(encAState != lastEncA){
    unsigned long now = millis();
    if(now - lastKeyMillis >= keyInterval){ // nur alle X ms Keypress
      if(encBState != encAState){
        if(mode == 0){
          if(volumeLevel < 100) volumeLevel++;
          Consumer.write(MEDIA_VOLUME_UP);
        } else {
          BootKeyboard.press(KEY_UP_ARROW);
          BootKeyboard.release(KEY_UP_ARROW);
        }
      } else {
        if(mode == 0){
          if(volumeLevel > 0) volumeLevel--;
          Consumer.write(MEDIA_VOLUME_DOWN);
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
  if(mode == 0){
    lcd.print("Vol: ");
    if(volumeLevel<10) lcd.print(" ");
    lcd.print(volumeLevel);
    lcd.print("%   ");
  } else {
    lcd.print("Scrollmodus       ");
  }
}
