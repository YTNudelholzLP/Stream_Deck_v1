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

int mode = 0; // 0=Volume, 1=Scroll
int volumeLevel = 10; // Anzeige auf Display

bool buttonPressed = false;
unsigned long buttonPressStart = 0;
bool blinkState = false;
unsigned long lastBlinkMillis = 0;
bool isLongPressActive = false;

int encAPrev = HIGH;
int encBPrev = HIGH;
unsigned long lastKeyMillis = 0;
const unsigned long keyInterval = 40; // Mindestzeit zwischen Encoder-Schritten

void setup() {
  pinMode(buttonPin, INPUT_PULLUP);
  pinMode(encA, INPUT_PULLUP);
  pinMode(encB, INPUT_PULLUP);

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
  display.setTextSize(1);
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
      Consumer.write(MEDIA_VOLUME_MUTE);
    } else {
      mode = !mode;
    }
    drawOLED();
  }

  // --- Encoder mit Entprellung / Übersteuer-Fix ---
  int encAState = digitalRead(encA);
  int encBState = digitalRead(encB);
  unsigned long now = millis();

  if(now - lastKeyMillis >= keyInterval){
    if(encAPrev == LOW && encAState == HIGH){ // nur auf steigende Flanke von A
      if(encBState == LOW){
        // Drehrichtung -> CW
        if(mode == 0){
          if(volumeLevel < 100) volumeLevel=volumeLevel+2;
          Consumer.write(MEDIA_VOLUME_UP);
        } else {
          BootKeyboard.press(KEY_UP_ARROW);
          BootKeyboard.release(KEY_UP_ARROW);
        }
      } else {
        // Drehrichtung -> CCW
        if(mode == 0){
          if(volumeLevel > 0) volumeLevel=volumeLevel-2;
          Consumer.write(MEDIA_VOLUME_DOWN);
        } else {
          BootKeyboard.press(KEY_DOWN_ARROW);
          BootKeyboard.release(KEY_DOWN_ARROW);
        }
      }
      lastKeyMillis = now;
      drawOLED();
    }
  }

  encAPrev = encAState;
  encBPrev = encBState;
}

void drawOLED(){
  display.clearDisplay();

  // --- Modus / Blink ---
  display.setTextSize(2);
  display.setCursor(0,0);
  if(isLongPressActive && blinkState){
    display.println("Change");
  } else {
    //display.print("Mode:");
    display.println(mode==0?" Volume":"");
  }

  // --- Lautstärke ---
  display.setTextSize(2);
  display.setCursor(0,32);
  if(mode == 0){
    //display.print("Vol: ");
    display.print(volumeLevel);
    display.println("%");
  } else {
    display.setTextSize(3);
    display.print("Scroll");
  }
  // --- Balkenanzeige ---
  if(mode == 0){
    int barWidth = map(volumeLevel,0,100,0,SCREEN_WIDTH-10);
    display.fillRect(0,58,barWidth,6,SSD1306_WHITE);
  }
  display.display();
}
