

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_ADDR 0x3C

Adafruit_SSD1306 display(
  SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1
);

// Set current time before uploading
const int SET_HOUR = 21;    // 9 PM
const int SET_MINUTE = 0;
const int SET_SECOND = 0;

const char MY_NAME[] = "SAYED";

enum Emotion {
  HAPPY, SAD, ANGRY, SLEEPY, SURPRISED,
  LOVE, SUSPICIOUS, NEUTRAL, WINK,
  EMOTION_COUNT
};

const char* emotionNames[] = {
  "HAPPY", "SAD", "ANGRY", "SLEEPY",
  "SURPRISED", "LOVE", "SUSPICIOUS",
  "NEUTRAL", "WINK"
};

int emotion = 0;

// Start with clock visible
int mode = 1;  // 0 = eyes, 1 = clock

unsigned long startMillis;
unsigned long lastModeChange;
unsigned long lastEmotionChange;
unsigned long lastBlink;
unsigned long blinkStarted;

bool blinking = false;

// ---------------- EYES ----------------

void drawEye(int x, int y, int w, int h,
             bool closed, int px, int py) {
  if (closed) {
    display.drawLine(
      x, y + h / 2, x + w, y + h / 2,
      SSD1306_WHITE
    );
    return;
  }

  display.fillRoundRect(
    x, y, w, h, 7, SSD1306_WHITE
  );

  display.fillCircle(
    x + w / 2 + px,
    y + h / 2 + py,
    4, SSD1306_BLACK
  );
}

void drawFace() {
  display.clearDisplay();

  int lx = 20, rx = 78;
  int y = 20, w = 30, h = 25;
  int px = 0, py = 0;

  bool leftClosed = blinking;
  bool rightClosed = blinking;

  switch (emotion) {
    case HAPPY:
      y = 25;
      h = 17;
      break;

    case SAD:
      display.drawLine(18, 17, 48, 24, SSD1306_WHITE);
      display.drawLine(80, 24, 110, 17, SSD1306_WHITE);
      break;

    case ANGRY:
      display.drawLine(18, 18, 48, 25, SSD1306_WHITE);
      display.drawLine(80, 25, 110, 18, SSD1306_WHITE);
      py = 3;
      break;

    case SLEEPY:
      y = 28;
      h = 12;
      break;

    case SURPRISED:
      y = 15;
      h = 32;
      w = 25;
      lx = 22;
      rx = 81;
      break;

    case LOVE:
      display.fillCircle(32, 28, 8, SSD1306_WHITE);
      display.fillCircle(40, 28, 8, SSD1306_WHITE);
      display.fillTriangle(
        24, 31, 48, 31, 36, 44, SSD1306_WHITE
      );

      display.fillCircle(88, 28, 8, SSD1306_WHITE);
      display.fillCircle(96, 28, 8, SSD1306_WHITE);
      display.fillTriangle(
        80, 31, 104, 31, 92, 44, SSD1306_WHITE
      );
      break;

    case SUSPICIOUS:
      y = 25;
      h = 17;
      px = 7;
      break;

    case WINK:
      leftClosed = true;
      rightClosed = false;
      break;

    case NEUTRAL:
      break;
  }

  if (emotion != LOVE) {
    drawEye(lx, y, w, h, leftClosed, px, py);
    drawEye(rx, y, w, h, rightClosed, px, py);
  }

  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 55);
  display.print(emotionNames[emotion]);

  display.setCursor(104, 55);
  display.print("EYE");

  display.display();
}

// ---------------- CLOCK ----------------

void drawClock() {
  unsigned long elapsed =
    (millis() - startMillis) / 1000UL;

  unsigned long totalSeconds =
    (unsigned long)SET_HOUR * 3600UL +
    (unsigned long)SET_MINUTE * 60UL +
    SET_SECOND + elapsed;

  int hour24 = (totalSeconds / 3600UL) % 24;
  int minute = (totalSeconds / 60UL) % 60;
  int second = totalSeconds % 60;

  int hour12 = hour24 % 12;
  if (hour12 == 0) hour12 = 12;

  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);

  display.setTextSize(1);
  display.setCursor(0, 3);
  display.print(MY_NAME);
  display.print(" - CLOCK");

  display.drawLine(0, 14, 127, 14, SSD1306_WHITE);

  display.setTextSize(2);
  display.setCursor(8, 24);

  if (hour12 < 10) display.print('0');
  display.print(hour12);
  display.print(':');

  if (minute < 10) display.print('0');
  display.print(minute);
  display.print(':');

  if (second < 10) display.print('0');
  display.print(second);

  display.setTextSize(1);
  display.setCursor(99, 30);
  display.print(hour24 >= 12 ?  "PM" : "AM");


  display.display();
}

// ---------------- SETUP ----------------

void setup() {
  Wire.begin();

  if (!display.begin(
        SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
    while (true) {
      delay(100);
    }
  }

  startMillis = millis();
  lastModeChange = millis();
  lastEmotionChange = millis();
  lastBlink = millis();

  // Show clock immediately
  drawClock();
}

// ---------------- LOOP ----------------

void loop() {
  unsigned long now = millis();

  // Switch between clock and eyes every 10 seconds
  if (now - lastModeChange >= 10000UL) {
    lastModeChange = now;
    mode = 1 - mode;
    blinking = false;

    if (mode == 1) {
      drawClock();
    } else {
      drawFace();
    }
  }

  // Clock refresh
  if (mode == 1) {
    static unsigned long lastClockUpdate = 0;

    if (now - lastClockUpdate >= 250UL) {
      lastClockUpdate = now;
      drawClock();
    }
  }

  // Animated eyes
  if (mode == 0) {
    if (now - lastEmotionChange >= 2000UL) {
      lastEmotionChange = now;
      emotion = (emotion + 1) % EMOTION_COUNT;
      drawFace();
    }

    if (!blinking && now - lastBlink >= 3000UL) {
      blinking = true;
      blinkStarted = now;
      drawFace();
    }

    if (blinking && now - blinkStarted >= 150UL) {
      blinking = false;
      lastBlink = now;
      drawFace();
    }
  }
}

