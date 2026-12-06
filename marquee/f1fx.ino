/**********************************************
  Formula 1 animations (full screen, the web server keeps answering):
  - playF1LightsOut(): ~4 s, the five start lights come on one by one, stay on for a moment
    (a little longer or shorter each time, like the real ones) and go out together; then a
    car races across the display.
  - playF1Checkered(): ~3 s, a checkered flag filling the display waves in the wind.
  Both are drawn around the middle of the display, so they work on 4 modules (32x8) and on
  wider ones. Played by f1.ino; they end with invalidateClock() like the celebrations.
***********************************************/

// F1 car seen from the side, nose to the right: rear wing, cockpit, front wing, two wheels.
static const uint16_t F1_CAR[5] PROGMEM = {
  0b100001100000,
  0b110111111100,
  0b111111111111,
  0b011000000110,
  0b011000000110};
const int F1_CAR_W = 12;

void drawF1Car(int x, int y) {
  for (int r = 0; r < 5; r++) {
    uint16_t bits = pgm_read_word(&F1_CAR[r]);
    for (int c = 0; c < F1_CAR_W; c++) {
      if (bits & (1 << (F1_CAR_W - 1 - c))) {
        matrix.drawPixel(x + c, y + r, HIGH);
      }
    }
  }
}

// The five lights: boxes 5 LEDs wide and 8 high, one apart; lit = filled.
void drawF1Lights(int x0, int lit) {
  matrix.fillScreen(LOW);
  for (int i = 0; i < 5; i++) {
    int x = x0 + i * 6;
    if (i < lit) {
      matrix.fillRect(x, 0, 5, 8, HIGH);
    } else {
      matrix.drawRect(x, 0, 5, 8, HIGH);
    }
  }
  matrix.write();
}

void playF1LightsOut() {
  const int w = matrix.width();
  const int x0 = (w - 29) / 2;  // 5 boxes of 5 and 4 gaps
  drawF1Lights(x0, 0);
  serviceWait(400);
  for (int lit = 1; lit <= 5; lit++) {
    drawF1Lights(x0, lit);
    serviceWait(600);
  }
  serviceWait(300 + random(900));  // all five on: the wait is never the same
  drawF1Lights(x0, 0);              // lights out
  serviceWait(350);
  // away they go: a car crosses the whole display, faster and faster
  int x = -F1_CAR_W;
  int speed = 1;
  while (x < w) {
    matrix.fillScreen(LOW);
    drawF1Car(x, 3);
    // a few speed lines behind it
    if (speed > 1) {
      matrix.drawFastHLine(x - 2 - speed, 4, speed, HIGH);
      matrix.drawFastHLine(x - 1 - speed, 6, speed - 1, HIGH);
    }
    matrix.write();
    serviceWait(30);
    x += speed;
    if (speed < 4) speed++;
  }
  invalidateClock();
}

void playF1Checkered() {
  const int w = matrix.width();
  // A wave going along the flag: each column of 2x2 squares moves up or down by one LED, the
  // wave moving one column every two frames.
  static const int8_t WAVE[6] PROGMEM = {0, 1, 1, 0, -1, -1};
  for (int f = 0; f < 60; f++) {
    matrix.fillScreen(LOW);
    for (int x = 0; x < w; x++) {
      int q = x / 2;  // column of squares
      int off = (int8_t)pgm_read_byte(&WAVE[((q - f / 2) % 6 + 6) % 6]);
      for (int y = -2; y < 10; y++) {
        int row = y + off;
        // 2x2 squares (+4 keeps the division away from negative numbers)
        if (row >= 0 && row < 8 && (q + (y + 4) / 2) % 2 == 0) {
          matrix.drawPixel(x, row, HIGH);
        }
      }
    }
    matrix.write();
    serviceWait(50);
  }
  invalidateClock();
}
