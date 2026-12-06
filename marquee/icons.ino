/**********************************************
  Icons of the scrolling text (11x8 LEDs, ids in Icons.h).

  Each bitmap row is 11 bits, bit 10 = left column, kept in flash. drawIcon() draws an
  icon at a position with an animation step (scrollStep() passes millis() / 120, so the
  animations run at ~8 steps per second while the text goes by).
***********************************************/

static const uint16_t CLOUD[8] PROGMEM = {
  0b00011011100,
  0b01111111110,
  0b11111111111,
  0b01111111110,
  0b00000000000,
  0b00000000000,
  0b00000000000,
  0b00000000000};
static const uint16_t SUN_CORE[8] PROGMEM = {
  0b00000000000,
  0b00000000000,
  0b00001110000,
  0b00011111000,
  0b00001110000,
  0b00000000000,
  0b00000000000,
  0b00000000000};
static const uint16_t SUN_STRAIGHT[8] PROGMEM = {
  0b00000100000,
  0b00000000000,
  0b00000000000,
  0b01000000010,
  0b00000000000,
  0b00000000000,
  0b00000100000,
  0b00000000000};
static const uint16_t SUN_DIAGONAL[8] PROGMEM = {
  0b00000000000,
  0b00100000100,
  0b00000000000,
  0b00000000000,
  0b00000000000,
  0b00100000100,
  0b00000000000,
  0b00000000000};
static const uint16_t SNOW_STRAIGHT[8] PROGMEM = {
  0b00000100000,
  0b00000100000,
  0b00010101000,
  0b00111111100,
  0b00010101000,
  0b00000100000,
  0b00000100000,
  0b00000000000};
static const uint16_t SNOW_DIAGONAL[8] PROGMEM = {
  0b00100000100,
  0b00010001000,
  0b00001110000,
  0b00001110000,
  0b00001110000,
  0b00010001000,
  0b00100000100,
  0b00000000000};
static const uint16_t THERMOMETER[8] PROGMEM = {
  0b00001110000,
  0b00001010000,
  0b00001010000,
  0b00001010000,
  0b00001010000,
  0b00011111000,
  0b00011111000,
  0b00001110000};
static const uint16_t MOON[8] PROGMEM = {
  0b00001110000,
  0b00011000000,
  0b00110000000,
  0b00110000000,
  0b00110000000,
  0b00011000000,
  0b00001110000,
  0b00000000000};
static const uint16_t PARTLY_SUN[8] PROGMEM = {
  0b00000001100,
  0b00000011110,
  0b00000011110,
  0b00000001100,
  0b00000000000,
  0b00000000000,
  0b00000000000,
  0b00000000000};
static const uint16_t PARTLY_CLOUD[8] PROGMEM = {
  0b00000000000,
  0b00000000000,
  0b00000000000,
  0b00110110000,
  0b01111111000,
  0b11111111100,
  0b01111111000,
  0b00000000000};
static const uint16_t ARC3[8] PROGMEM = {
  0b00111111100,
  0b01000000010,
  0b10000000001,
  0b00000000000,
  0b00000000000,
  0b00000000000,
  0b00000000000,
  0b00000000000};
static const uint16_t ARC2[8] PROGMEM = {
  0b00000000000,
  0b00000000000,
  0b00011111000,
  0b00100000100,
  0b00000000000,
  0b00000000000,
  0b00000000000,
  0b00000000000};
static const uint16_t ARC1[8] PROGMEM = {
  0b00000000000,
  0b00000000000,
  0b00000000000,
  0b00000000000,
  0b00001110000,
  0b00010001000,
  0b00000000000,
  0b00000000000};
static const uint16_t WIFI_DOT[8] PROGMEM = {
  0b00000000000,
  0b00000000000,
  0b00000000000,
  0b00000000000,
  0b00000000000,
  0b00000000000,
  0b00000000000,
  0b00000100000};
static const uint16_t NO_WIFI_X[8] PROGMEM = {
  0b00000000000,
  0b00000000000,
  0b00000000000,
  0b00000000000,
  0b00000000000,
  0b00001010000,
  0b00000100000,
  0b00001010000};
static const uint16_t HOME[8] PROGMEM = {
  0b00000100000,
  0b00001010000,
  0b00010001000,
  0b00111111100,
  0b00010001000,
  0b00010001000,
  0b00010001000,
  0b00011111000};
static const uint16_t NEWS[8] PROGMEM = {
  0b11111111110,
  0b10000000010,
  0b10000000010,
  0b10000000010,
  0b10000000010,
  0b10000000010,
  0b10000000010,
  0b11111111110};
static const uint16_t HEART_BIG[8] PROGMEM = {
  0b00110001100,
  0b01111011110,
  0b01111111110,
  0b01111111110,
  0b00111111100,
  0b00011111000,
  0b00001110000,
  0b00000100000};
static const uint16_t HEART_SMALL[8] PROGMEM = {
  0b00000000000,
  0b00011011000,
  0b00111111100,
  0b00111111100,
  0b00011111000,
  0b00001110000,
  0b00000100000,
  0b00000000000};
static const uint16_t PRINTER[8] PROGMEM = {
  0b11111111111,
  0b10000000001,
  0b10000000001,
  0b10000000001,
  0b10000000001,
  0b10000000001,
  0b10000000001,
  0b11111111111};
static const uint16_t TRIANGLE[8] PROGMEM = {
  0b00000100000,
  0b00001010000,
  0b00001010000,
  0b00010001000,
  0b00010001000,
  0b00100000100,
  0b00100000100,
  0b01111111110};
static const uint16_t BANG[8] PROGMEM = {
  0b00000000000,
  0b00000000000,
  0b00000100000,
  0b00000100000,
  0b00000100000,
  0b00000000000,
  0b00000100000,
  0b00000000000};
static const uint16_t SLEEP_MOON[8] PROGMEM = {
  0b00000000000,
  0b00111000000,
  0b01100000000,
  0b01100000000,
  0b01100000000,
  0b01100000000,
  0b00111000000,
  0b00000000000};
static const uint16_t PHONE[8] PROGMEM = {
  0b11110000000,
  0b10010000000,
  0b10010000000,
  0b10010000000,
  0b10010000000,
  0b11110000000,
  0b10110000000,
  0b11110000000};
static const uint16_t WAVE1[8] PROGMEM = {
  0b00000000000,
  0b00000000000,
  0b00000000000,
  0b00000100000,
  0b00000100000,
  0b00000000000,
  0b00000000000,
  0b00000000000};
static const uint16_t WAVE2[8] PROGMEM = {
  0b00000000000,
  0b00000000000,
  0b00000010000,
  0b00000001000,
  0b00000001000,
  0b00000010000,
  0b00000000000,
  0b00000000000};
static const uint16_t WAVE3[8] PROGMEM = {
  0b00000000000,
  0b00000001000,
  0b00000000100,
  0b00000000010,
  0b00000000010,
  0b00000000100,
  0b00000001000,
  0b00000000000};

static const uint16_t DROP_OUTLINE[8] PROGMEM = {
  0b00000100000,
  0b00001010000,
  0b00010001000,
  0b00100000100,
  0b00100000100,
  0b00100000100,
  0b00010001000,
  0b00001110000};
static const uint16_t TREE_SMALL[8] PROGMEM = {
  0b00000100000,
  0b00000100000,
  0b00001110000,
  0b00011111000,
  0b00001110000,
  0b00111111100,
  0b01111111110,
  0b00000100000};

static const uint16_t PI_SMALL[8] PROGMEM = {
  0b00000000000,
  0b00111111100,
  0b00010001000,
  0b00010001000,
  0b00010001000,
  0b00010001000,
  0b00100001100,
  0b00000000000};
static const uint16_t PUMPKIN_SMALL[8] PROGMEM = {
  0b00000100000,
  0b00001010000,
  0b00111111100,
  0b01101110110,
  0b01111111110,
  0b01010101010,
  0b00111111100,
  0b00000000000};
static const uint16_t CAKE_SMALL[8] PROGMEM = {
  0b00000000000,
  0b00010101000,
  0b00010101000,
  0b00111111100,
  0b00101010100,
  0b00111111100,
  0b00111111100,
  0b00000000000};

// Football (8x8, in the left columns) seen face on: a patch in the middle and five patches
// on the edge. The four frames turn the edge patches clockwise by 18° each (a fifth of the
// way to the same picture again), which is how far the ball turns when it rolls ~1 LED.
static const uint16_t BALL_ROLL[4][8] PROGMEM = {
  {0b00111100000,
   0b01000110000,
   0b11011001000,
   0b10111101000,
   0b10111101000,
   0b11011001000,
   0b01000110000,
   0b00111100000},
  {0b00111100000,
   0b01100110000,
   0b10011001000,
   0b10111101000,
   0b10111101000,
   0b11011011000,
   0b01000010000,
   0b00111100000},
  {0b00111100000,
   0b01100010000,
   0b10011011000,
   0b10111101000,
   0b10111101000,
   0b10011011000,
   0b01100010000,
   0b00111100000},
  {0b00111100000,
   0b01000010000,
   0b11011011000,
   0b10111101000,
   0b10111101000,
   0b10011001000,
   0b01100110000,
   0b00111100000}};

// Draws an 8-row bitmap (PROGMEM) with its top left corner at x, y.
void drawRows(const uint16_t* rows, int x, int y) {
  for (int r = 0; r < 8; r++) {
    uint16_t bits = pgm_read_word(&rows[r]);
    for (int c = 0; c < ICON_W; c++) {
      if (bits & (1 << (ICON_W - 1 - c))) {
        matrix.drawPixel(x + c, y + r, HIGH);
      }
    }
  }
}

// Draws an icon with its top left corner at x, y; step moves the animation.
void drawIcon(uint8_t icon, int x, int y, long step) {
  switch (icon) {
    case ICON_RAIN:
      drawRows(CLOUD, x, y);
      // Drops in columns 1, 3, 5, 7, 9 falling straight down; every other column is half
      // a fall behind, so they don't line up into a diagonal (which looked like sideways rain).
      for (int i = 0; i < 5; i++) {
        matrix.drawPixel(x + 1 + 2 * i, y + 4 + (step + (i % 2) * 2) % 4, HIGH);
      }
      break;
    case ICON_STORM:
      drawRows(CLOUD, x, y);
      if (step % 6 < 3) {  // lightning on and off
        matrix.drawPixel(x + 6, y + 4, HIGH);
        matrix.drawPixel(x + 5, y + 5, HIGH);
        matrix.drawPixel(x + 6, y + 5, HIGH);
        matrix.drawPixel(x + 5, y + 6, HIGH);
        matrix.drawPixel(x + 4, y + 7, HIGH);
      }
      // rain on both sides, falling straight down like the rain icon
      matrix.drawPixel(x + 1, y + 4 + step % 4, HIGH);
      matrix.drawPixel(x + 9, y + 4 + step % 4, HIGH);
      break;
    case ICON_SUN:  // rays twinkling
      drawRows(SUN_CORE, x, y);
      drawRows(step % 4 < 2 ? SUN_STRAIGHT : SUN_DIAGONAL, x, y);
      break;
    case ICON_WIND: {  // dashes blowing
      static const uint8_t rows[3] = {1, 4, 6};
      for (int i = 0; i < 3; i++) {
        for (int c = 0; c < ICON_W; c++) {
          if ((c + step + i * 2) % 6 < 4) {
            matrix.drawPixel(x + c, y + rows[i], HIGH);
          }
        }
      }
      break;
    }
    case ICON_SNOW:  // snowflake turning
      drawRows((step / 3) % 2 == 0 ? SNOW_STRAIGHT : SNOW_DIAGONAL, x, y);
      break;
    case ICON_WARMER:
    case ICON_COLDER: {
      // The mercury fills the tube from the bulb up (warmer) or empties it (colder).
      drawRows(THERMOMETER, x, y);
      int level = (step / 2) % 5;  // 0..4 LEDs
      if (icon == ICON_COLDER) {
        level = 4 - level;
      }
      for (int r = 0; r < level; r++) {
        matrix.drawPixel(x + 5, y + 4 - r, HIGH);
      }
      break;
    }
    case ICON_MOON:  // a star next to it twinkles
      drawRows(MOON, x, y);
      matrix.drawPixel(x + 8, y + 2, HIGH);
      if ((step / 3) % 2 == 0) {
        matrix.drawPixel(x + 8, y + 1, HIGH);
        matrix.drawPixel(x + 7, y + 2, HIGH);
        matrix.drawPixel(x + 9, y + 2, HIGH);
        matrix.drawPixel(x + 8, y + 3, HIGH);
      }
      break;
    case ICON_CLOUD:  // drifting slowly (only to the right: the column on the left belongs to the previous letter)
      drawRows(CLOUD, x + (step / 5) % 2, y + 2);
      break;
    case ICON_PARTLY:  // sun behind a cloud, its rays twinkling
      drawRows(PARTLY_SUN, x, y);
      if (step % 4 < 2) {
        matrix.drawPixel(x + 5, y + 0, HIGH);
        matrix.drawPixel(x + 10, y + 0, HIGH);
        matrix.drawPixel(x + 10, y + 3, HIGH);
      } else {
        matrix.drawPixel(x + 8, y + 4, HIGH);  // (hidden by the cloud most of the time)
        matrix.drawPixel(x + 5, y + 2, HIGH);
        matrix.drawPixel(x + 10, y + 2, HIGH);
      }
      drawRows(PARTLY_CLOUD, x, y);
      break;
    case ICON_FOG:  // banks of fog drifting one way and the other
      for (int i = 0; i < 3; i++) {
        int shift = (i % 2 == 0) ? step / 2 : 100 - step / 2 % 100;
        for (int c = 0; c < ICON_W; c++) {
          if ((c + shift) % 5 < 3) {
            matrix.drawPixel(x + c, y + 1 + i * 3, HIGH);
          }
        }
      }
      break;
    case ICON_WIFI:
    case ICON_PHONE:
    case ICON_NO_WIFI:
      drawSignal(icon, x, y, step);
      break;
    case ICON_HOME:  // the window light goes on and off
      drawRows(HOME, x, y);
      if ((step / 4) % 2 == 0) {
        matrix.drawPixel(x + 5, y + 5, HIGH);
      }
      break;
    case ICON_NEWS: {  // the lines get written
      drawRows(NEWS, x, y);
      int written = step % 16;
      for (int c = 0; c < 6; c++) {
        if (c < written) matrix.drawPixel(x + 2 + c, y + 2, HIGH);
        if (c < written - 6) matrix.drawPixel(x + 2 + c, y + 5, HIGH);
      }
      break;
    }
    case ICON_HEART:  // beating
      drawRows(step % 8 < 2 ? HEART_BIG : HEART_SMALL, x, y);
      break;
    case ICON_PRINTER: {  // the print head goes back and forth over the part
      drawRows(PRINTER, x, y);
      int pos = step % 12;
      int head = pos < 7 ? 1 + pos : 13 - pos;  // 1..7
      matrix.drawFastHLine(x + head, y + 2, 3, HIGH);
      matrix.drawPixel(x + head + 1, y + 3, HIGH);
      matrix.drawFastHLine(x + 3, y + 6, 5, HIGH);  // the part
      break;
    }
    case ICON_WARNING:  // the "!" blinks
      drawRows(TRIANGLE, x, y);
      if ((step / 3) % 2 == 0) {
        drawRows(BANG, x, y);
      }
      break;
    case ICON_SLEEP: {  // a "z" floats up from the moon
      drawRows(SLEEP_MOON, x, y);
      int top = 4 - (step / 2) % 5;
      matrix.drawFastHLine(x + 6, y + top, 4, HIGH);
      matrix.drawPixel(x + 8, y + top + 1, HIGH);
      matrix.drawPixel(x + 7, y + top + 2, HIGH);
      matrix.drawFastHLine(x + 6, y + top + 3, 4, HIGH);
      break;
    }
    case ICON_SUNRISE:
    case ICON_SUNSET:
      drawSunOnHorizon(icon == ICON_SUNRISE, x, y, step);
      break;
    case ICON_MOON_PHASE:
      drawMoonPhase(x, y);
      break;
    case ICON_TEMPERATURE:
      drawThermometerNow(x, y, step);
      break;
    case ICON_HUMIDITY:
      drawHumidityDrop(x, y, step);
      break;
    case ICON_WIND_ARROW:
      drawWindArrow(x, y, step);
      break;
    case ICON_TREE:  // small tree, its lights blinking
      drawRows(TREE_SMALL, x, y);
      if (step % 4 < 2) {
        matrix.drawPixel(x + 4, y + 3, LOW);
        matrix.drawPixel(x + 7, y + 5, LOW);
        matrix.drawPixel(x + 2, y + 6, LOW);
      } else {
        matrix.drawPixel(x + 6, y + 3, LOW);
        matrix.drawPixel(x + 3, y + 5, LOW);
        matrix.drawPixel(x + 8, y + 6, LOW);
        matrix.drawPixel(x + 5, y + 6, LOW);
      }
      break;
    case ICON_FIREWORK: {  // a burst opening up
      int r = (step / 2) % 5;
      static const int8_t dirs[8][2] = {{0, -1}, {1, -1}, {1, 0}, {1, 1}, {0, 1}, {-1, 1}, {-1, 0}, {-1, -1}};
      if (r == 0) {
        matrix.drawPixel(x + 5, y + 4, HIGH);
      } else {
        for (int i = 0; i < 8; i++) {
          int k = (i % 2) ? (r * 3 + 2) / 4 : r;  // diagonals a bit shorter: round burst
          matrix.drawPixel(x + 5 + dirs[i][0] * k, y + 4 + dirs[i][1] * k, HIGH);
        }
      }
      break;
    }
    case ICON_PI:  // a sparkle jumping around it
      drawRows(PI_SMALL, x, y);
      matrix.drawPixel(x + (step % 4 < 2 ? 0 : 10), y + (step % 2 ? 0 : 7), HIGH);
      break;
    case ICON_PUMPKIN:  // the eyes blink
      drawRows(PUMPKIN_SMALL, x, y);
      if ((step / 3) % 4 == 3) {
        matrix.drawPixel(x + 3, y + 3, HIGH);
        matrix.drawPixel(x + 7, y + 3, HIGH);
      }
      break;
    case ICON_CAKE:  // candle flames flickering
      drawRows(CAKE_SMALL, x, y);
      for (int c = 3; c <= 7; c += 2) {
        if ((step + c) % 3 != 0) matrix.drawPixel(x + c, y, HIGH);
      }
      break;
    case ICON_BALL:
      drawRollingBall(x, y, step);
      break;
    case ICON_FLAG:
      drawWavingFlag(x, y, step);
      break;
    case ICON_CHECK: {  // drawn stroke by stroke (step 0..8)
      static const int8_t points[8][2] = {{2, 4}, {3, 5}, {4, 6}, {5, 5}, {6, 4}, {7, 3}, {8, 2}, {9, 1}};
      int count = step > 8 ? 8 : step;
      for (int i = 0; i < count; i++) {
        matrix.drawPixel(x + points[i][0], y + points[i][1], HIGH);
        matrix.drawPixel(x + points[i][0], y + points[i][1] - 1, HIGH);
      }
      break;
    }
  }
}

// Thermometer showing the current temperature: the mercury rises to its level (0°C empty,
// 35°C full), stays there a moment and starts again.
void drawThermometerNow(int x, int y, long step) {
  drawRows(THERMOMETER, x, y);
  float t = weatherClient.getTemp(0).toFloat();
  float celsius = IS_METRIC ? t : (t - 32) * 5 / 9;
  int level = constrain((int)lround(celsius * 4 / 35), 0, 4);
  int k = (step / 2) % (level + 6);
  int shown = k < level ? k : level;
  for (int r = 0; r < shown; r++) {
    matrix.drawPixel(x + 5, y + 4 - r, HIGH);
  }
}

// Drop filled up to the humidity, with a small ripple on top.
void drawHumidityDrop(int x, int y, long step) {
  drawRows(DROP_OUTLINE, x, y);
  // inside of the drop, row by row (row, first column, last column), bottom up
  static const int8_t inside[5][3] = {{6, 4, 6}, {5, 3, 7}, {4, 3, 7}, {3, 3, 7}, {2, 4, 6}};
  int level = constrain((int)lround(weatherClient.getHumidity(0).toFloat() * 5 / 100), 0, 5);
  for (int i = 0; i < level; i++) {
    for (int c = inside[i][1]; c <= inside[i][2]; c++) {
      boolean surface = i == level - 1 && level < 5;
      if (!surface || (c + step / 3) % 2 == 0) {
        matrix.drawPixel(x + c, y + inside[i][0], HIGH);
      }
    }
  }
}

// Arrow pointing where the wind blows to (OpenWeatherMap gives where it comes from), nudging
// forward now and then.
void drawWindArrow(int x, int y, long step) {
  static const int8_t dirs[8][2] = {{0, -1}, {1, -1}, {1, 0}, {1, 1}, {0, 1}, {-1, 1}, {-1, 0}, {-1, -1}};
  float from = weatherClient.getDirection(0).toFloat();
  int s = ((int)((from + 180 + 22.5) / 45)) % 8;
  int vx = dirs[s][0], vy = dirs[s][1];
  int cx = 5, cy = 3;
  int nudge = (step / 4) % 2;
  if (cx + vx * (3 + nudge) < 0 || cx + vx * (3 + nudge) > 10 || cy + vy * (3 + nudge) < 0 || cy + vy * (3 + nudge) > 7) {
    nudge = 0;
  }
  cx += vx * nudge;
  cy += vy * nudge;
  for (int k = -3; k <= 3; k++) {  // shaft
    matrix.drawPixel(x + cx + vx * k, y + cy + vy * k, HIGH);
  }
  int tx = cx + vx * 3, ty = cy + vy * 3;  // head: back from the tip along the two neighbor directions
  for (int side = -1; side <= 1; side += 2) {
    int n = (s + side + 8) % 8;
    for (int k = 1; k <= 2; k++) {
      matrix.drawPixel(x + tx - dirs[n][0] * k, y + ty - dirs[n][1] * k, HIGH);
    }
  }
}

// Checkered flag on its pole (column 0): five columns of 2x2 squares, 6 rows high. A wave
// runs along it away from the pole, lowering one column of squares at a time by one LED
// (the column next to the pole stays put); it moves one column every three steps.
void drawWavingFlag(int x, int y, long step) {
  matrix.drawFastVLine(x, y, 8, HIGH);
  int wave = 1 + (step / 3) % 5;  // column of squares lowered (1..4; 5 = none, a short rest)
  for (int q = 0; q < 5; q++) {
    int off = q == wave ? 1 : 0;
    for (int c = 0; c < 2; c++) {
      for (int r = 0; r < 6; r++) {
        if ((q + r / 2) % 2 == 0) {
          matrix.drawPixel(x + 1 + 2 * q + c, y + r + off, HIGH);
        }
      }
    }
  }
}

// Football rolling right and back across the 11 columns (0..3 LEDs from the left), one LED
// every two steps, with a short stop at each end. The frame follows the position, so the
// patches turn clockwise on the way right and back the other way, like a real roll.
void drawRollingBall(int x, int y, long step) {
  static const uint8_t PATH[16] PROGMEM = {0, 0, 0, 1, 1, 2, 2, 3, 3, 3, 3, 2, 2, 1, 1, 0};
  int pos = pgm_read_byte(&PATH[step % 16]);
  drawRows(BALL_ROLL[pos], x + pos, y);
}

// WiFi arcs, phone waves: lit one by one, then all; "no WiFi" blinks with an x.
void drawSignal(uint8_t icon, int x, int y, long step) {
  if (icon == ICON_NO_WIFI) {
    if (step % 6 < 4) {
      drawRows(ARC3, x, y);
      drawRows(ARC2, x, y);
      drawRows(NO_WIFI_X, x, y);
    }
    return;
  }
  int lit = (step / 3) % 5;  // 0..3 arcs, then a pause with all of them
  if (lit > 3) lit = 3;
  if (icon == ICON_PHONE) {
    drawRows(PHONE, x, y);
    if (lit >= 1) drawRows(WAVE1, x, y);
    if (lit >= 2) drawRows(WAVE2, x, y);
    if (lit >= 3) drawRows(WAVE3, x, y);
  } else {
    drawRows(WIFI_DOT, x, y);
    if (lit >= 1) drawRows(ARC1, x, y);
    if (lit >= 2) drawRows(ARC2, x, y);
    if (lit >= 3) drawRows(ARC3, x, y);
  }
}

// Icon inside a text: a private-use character that forDisplay() turns into the two letter
// cells the icon takes on the display.
String iconChar(uint8_t icon) {
  uint16_t cp = ICON_CODEPOINT + icon;
  String s;
  s += (char)(0xE0 | (cp >> 12));
  s += (char)(0x80 | ((cp >> 6) & 0x3F));
  s += (char)(0x80 | (cp & 0x3F));
  return s;
}

// Icon + space, for the start of a part of the text.
String iconText(uint8_t icon) {
  return iconChar(icon) + " ";
}

// Icon cells inside the scrolling text: forDisplay() writes each icon as two bytes,
// ICON_CELL + 2*icon and ICON_CELL + 2*icon + 1.
boolean isIconCell(char c) {
  return (uint8_t)c >= ICON_CELL && (uint8_t)c < ICON_CELL + 2 * ICON_COUNT;
}

// Icon of the current weather from the OpenWeatherMap icon code ("01d", "10n"...).
uint8_t weatherIcon(const String& owmIcon) {
  String code = owmIcon.substring(0, 2);
  boolean night = owmIcon.endsWith("n");
  if (code == "01") return night ? ICON_MOON : ICON_SUN;
  if (code == "02") return night ? ICON_MOON : ICON_PARTLY;
  if (code == "03" || code == "04") return ICON_CLOUD;
  if (code == "09" || code == "10") return ICON_RAIN;
  if (code == "11") return ICON_STORM;
  if (code == "13") return ICON_SNOW;
  if (code == "50") return ICON_FOG;
  return ICON_CLOUD;
}
