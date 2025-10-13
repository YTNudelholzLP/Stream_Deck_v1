#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <HID-Project.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET    -1
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

#define buttonPin 4
#define encA 5
#define encB 6

byte mode = 1; // 0=Menü, 1=Volume, 2=Scroll, 99=Change to Menu
byte volumeLevel = 10; // Anzeige auf Display

byte MenuIndex = 1;  //Position im Menü
byte MenuLenght = 2; // Length of the Menu
const char* MenuEntry[2] = {"Volume", "Scroll"};

bool buttonPressed = false;
unsigned long buttonPressStart = 0;
bool blinkState = false;
unsigned long lastBlinkMillis = 0;
bool isLongPressActive = false;

int encAPrev = HIGH;
int encBPrev = HIGH;
unsigned long lastKeyMillis = 0;
const unsigned long keyInterval = 40; // Mindestzeit zwischen Encoder-Schritten

// ------------------------------------------------------------------
// Setup
// ------------------------------------------------------------------
void setup() {
  pinMode(buttonPin, INPUT_PULLUP);
  pinMode(encA, INPUT_PULLUP);
  pinMode(encB, INPUT_PULLUP);
  Serial.begin(9600);

  BootKeyboard.begin();
  Consumer.begin();

  if(!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    for(;;); // OLED nicht gefunden
  }

  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(2);
  display.setCursor(0,0);
  display.println("Sync Volume...");
  display.setTextSize(2);
  display.setCursor(0,32);
  display.println("Please wait");
  display.display();

  // --- Lautstärke auf 0% setzen ---
  for(int i=0; i<50; i++){  
    Consumer.write(MEDIA_VOLUME_DOWN);
    delay(10);
  }

  // --- Lautstärke auf 10% hochfahren ---
  for(int i=0; i<5; i++){
    Consumer.write(MEDIA_VOLUME_UP);
    delay(10);
  }
  volumeLevel = 10;

  delay(200);

  drawOLED();
}

// ------------------------------------------------------------------
// Loop
// ------------------------------------------------------------------
void loop() {
  // --- Button ---
  bool reading = digitalRead(buttonPin);
  if(reading == LOW && !buttonPressed){
    buttonPressed = true;
    buttonPressStart = millis();
  }

  if(buttonPressed && (millis() - buttonPressStart > 500)){
    if(!isLongPressActive){
      isLongPressActive = true;
      mode = 99;
      lastBlinkMillis = millis();
    }
    if(millis() - lastBlinkMillis > 250){
      blinkState = !blinkState;
      drawOLED();
      lastBlinkMillis = millis();
    }
  }

  if(reading == HIGH && buttonPressed){
    unsigned long pressDuration = millis() - buttonPressStart;
    buttonPressed = false;
    isLongPressActive = false;

    if(pressDuration < 500){
      if(mode==1){
        Consumer.write(MEDIA_VOLUME_MUTE);
      }
      if(mode==0){
        mode = MenuIndex;
        delay(200);
      }
    } else {
      mode = 0;
    }
    drawOLED();
  }

  // --- Encoder ---
  int encAState = digitalRead(encA);
  int encBState = digitalRead(encB);
  unsigned long now = millis();

  if(now - lastKeyMillis >= keyInterval){
    if(encAPrev == LOW && encAState == HIGH){ // nur auf steigende Flanke von A
      if(encBState == LOW){
        // CW
        if(mode == 1){
          if(volumeLevel < 100) volumeLevel += 2;
          Consumer.write(MEDIA_VOLUME_UP);
        } else if(mode == 2) {
          BootKeyboard.press(KEY_UP_ARROW);
          BootKeyboard.release(KEY_UP_ARROW);
        } else if(mode == 0){
          if(MenuIndex < MenuLenght) ++MenuIndex;
        }
      } else {
        // CCW
        if(mode == 1){
          if(volumeLevel > 0) volumeLevel -= 2;
          Consumer.write(MEDIA_VOLUME_DOWN);
        } else if(mode == 2){
          BootKeyboard.press(KEY_DOWN_ARROW);
          BootKeyboard.release(KEY_DOWN_ARROW);
        } else if(mode == 0){
          if (MenuIndex > 1) --MenuIndex;
        }
      }
      lastKeyMillis = now;
      drawOLED();
    }
  }

  encAPrev = encAState;
  encBPrev = encBState;
}

// ------------------------------------------------------------------
// OLED Zeichnen (Hauptfunktion)
// ------------------------------------------------------------------
void drawOLED(){
  display.clearDisplay();

  // --- Modus / Blink ---
  display.setTextSize(2);
  display.setCursor(0,0);
  if(isLongPressActive && blinkState){
    display.println("Menue");
  }

  // --- Zustände ---
  if(mode == 0){
    drawMenu(MenuEntry, MenuLenght, MenuIndex);
  } else if(mode == 1) {
    display.setTextSize(2);
    display.setCursor(0,0);
    display.print("Volume ");
    display.print(volumeLevel);
    display.println("%");
    int barWidth = map(volumeLevel,0,100,0,SCREEN_WIDTH-10);
    display.fillRect(0,58,barWidth,6,SSD1306_WHITE);
  } else if(mode == 2){
    display.setTextSize(3);
    display.setCursor(0,0);
    display.print("Scroll");
  }

  display.display();
}

// ------------------------------------------------------------------
// Menüanzeige als eigene Funktion (wiederverwendbar)
// Übergabe: Liste der Einträge, Länge, aktueller Index
// ------------------------------------------------------------------
void drawMenu(const char* entries[], int length, int index){
  display.setTextSize(2);
  display.setCursor(0,0);
  display.print("Menue");
  
  display.setTextSize(2);
  display.setCursor(0,32);
  display.print(entries[index-1]);

  // optionaler Debug
  Serial.print("MenuIndex = ");
  Serial.println(index);
}
