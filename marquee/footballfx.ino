/**********************************************
  Football animations (full screen, the web server keeps answering):
  - playFootballGoal(): ~3 s, a shot flies into the net, the net bulges and shakes, then
    "GOL" ("GOAL" in English) flashes between two spinning balls.
  - playFootballVictory(): ~5 s, a cup rises, shines, balls bounce at its sides with stars
    twinkling around, and at the end the cup is lifted twice.
  Both are drawn around the middle of the display, so they work on 4 modules (32x8) and on
  wider ones. Played by football.ino; they end with invalidateClock() like the celebrations.
***********************************************/

// Small ball for the full-screen scenes: a 4x4 ring with one LED inside going round, so
// it seems to spin. Top left corner at x, y; spin moves the inner LED.
void drawSmallBall(int x, int y, int spin) {
  matrix.drawFastHLine(x + 1, y, 2, HIGH);
  matrix.drawFastHLine(x + 1, y + 3, 2, HIGH);
  matrix.drawFastVLine(x, y + 1, 2, HIGH);
  matrix.drawFastVLine(x + 3, y + 1, 2, HIGH);
  int k = ((spin % 4) + 4) % 4;  // inner LED clockwise: top left, top right, bottom right, bottom left
  matrix.drawPixel(x + ((k == 1 || k == 2) ? 2 : 1), y + (k >= 2 ? 2 : 1), HIGH);
}

//************************************************************
// Goal
//************************************************************

// The goal seen from the side, in a 32-column scene: the front post at column GOAL_POST
// with the crossbar on row 0, the roof of the net going back to the back of the net
// (column GOAL_BACK, rows 3-7). bulge pushes the back of the net out by 0-2 LEDs around
// the rows where the ball hit it (rows 2-5); shake (0/1) moves the mesh sideways. The mesh
// is left out around the ball at bx, by, so the ball stays readable inside the net.
const int GOAL_POST = 19;
const int GOAL_ROOF_END = 26;  // last LED of the roof before it slopes down
const int GOAL_BACK = 29;

void drawGoal(int ox, int bulge, int shake, int bx, int by) {
  matrix.drawFastVLine(ox + GOAL_POST, 0, 8, HIGH);                                // post
  matrix.drawFastHLine(ox + GOAL_POST, 0, GOAL_ROOF_END - GOAL_POST + 1, HIGH);  // crossbar + roof
  for (int r = 1; r < 8; r++) {
    // back of the net: a slope from the roof down to row 3, then straight down
    int back = r < 3 ? GOAL_ROOF_END + r : GOAL_BACK;
    int push = (r >= 2 && r <= 5) ? bulge : (r == 1 || r == 6) ? bulge / 2 : 0;
    matrix.drawPixel(ox + back + push, r, HIGH);
    // mesh: a dot every other LED on rows 2, 4 and 6, staggered row to row so it reads as
    // a net and not as stripes
    if (r % 2 == 1) continue;
    for (int c = GOAL_POST + 2 + ((r / 2 + shake) % 2); c < back + push - 1; c += 2) {
      int x = ox + c;
      if (x >= bx - 1 && x <= bx + 4 && r >= by - 1 && r <= by + 4) continue;  // around the ball
      matrix.drawPixel(x, r, HIGH);
    }
  }
}

void playFootballGoal() {
  const int w = matrix.width();
  const int ox = (w - 32) / 2;  // the 32-column scene, in the middle

  // 1. The shot (16 frames x 40 ms): from off the left edge of the display, rising a little,
  //    to the back of the net (ball's right edge on the net).
  const int SHOT = 16;
  const int startX = -4;
  const int endX = ox + GOAL_BACK - 3;
  for (int f = 0; f <= SHOT; f++) {
    matrix.fillScreen(LOW);
    float t = (float)f / SHOT;
    int bx = startX + (int)lround((endX - startX) * t);
    int by = (int)lround(4 - 4.5 * t + 2.5 * t * t);  // 4 -> 2, a rising shot
    drawGoal(ox, 0, 0, bx, by);
    drawSmallBall(bx, by, f);
    matrix.write();
    serviceWait(40);
  }

  // 2. In the net (16 frames x 45 ms): the net bulges out with the ball in it, shakes
  //    while it calms down and the ball drops to the ground.
  static const int8_t BULGE[16] PROGMEM = {2, 2, 2, 1, 2, 1, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0};
  for (int f = 0; f < 16; f++) {
    matrix.fillScreen(LOW);
    int bulge = (int8_t)pgm_read_byte(&BULGE[f]);
    // the ball goes out with the net, falls to the ground and rolls back a little (one LED
    // away from the back of the net, so the two don't merge)
    int bx = f < 7 ? endX - 1 + bulge : endX - 2;
    int by = f < 4 ? 2 : (f < 7 ? 2 + (f - 3) : 4);
    drawGoal(ox, bulge, f < 9 ? f % 2 : 0, bx, by);
    drawSmallBall(bx, by, f < 7 ? SHOT + f : 0);
    matrix.write();
    serviceWait(45);
  }

  // 3. "GOL" / "GOAL" flashing (4 x 350 ms), with a ball spinning on each side when there is
  //    room for it.
  PGM_P word = uiLang == LANG_EN ? PSTR("GOAL") : PSTR("GOL");
  const int len = strlen_P(word);
  const int textX = (w - len * width) / 2;
  const int textEnd = textX + len * width - spacer;  // first column after the last letter
  const boolean balls = textX >= 6;
  for (int f = 0; f < 28; f++) {
    matrix.fillScreen(LOW);
    boolean on = (f % 7) < 5;  // 250 ms on, 100 ms off
    if (on) {
      matrix.setCursor(textX, 0);
      matrix.print(FPSTR(word));
    }
    if (balls) {
      drawSmallBall(textX - 6, 2, f);
      drawSmallBall(textEnd + 2, 2, -f);
    }
    matrix.write();
    serviceWait(50);
  }
  invalidateClock();
}

//************************************************************
// Victory
//************************************************************

// Cup in rows 1-7, so it can be lifted one row (row 0 stays free).
static const uint16_t CUP[8] PROGMEM = {
  0b00000000000,
  0b01111111110,
  0b10111111101,
  0b10111111101,
  0b01011111010,
  0b00001110000,
  0b00000100000,
  0b00011111000};

// A star twinkling at x, y: a dot, a cross, a dot (age 0..5).
void drawTwinkle(int x, int y, int age) {
  matrix.drawPixel(x, y, HIGH);
  if (age >= 2 && age <= 3) {
    matrix.drawPixel(x - 1, y, HIGH);
    matrix.drawPixel(x + 1, y, HIGH);
    matrix.drawPixel(x, y - 1, HIGH);
    matrix.drawPixel(x, y + 1, HIGH);
  }
}

void playFootballVictory() {
  const int w = matrix.width();
  const int x0 = (w - ICON_W) / 2;  // the cup
  const int leftBall = x0 - 7;      // 4x4 balls, 3 columns away from the cup
  const int rightBall = x0 + ICON_W + 3;
  // Stars around (not over the cup); more of them on wider displays.
  const int STARS = 4 + w / 16;
  int8_t sx[12], sy[12], sAge[12];
  for (int i = 0; i < STARS && i < 12; i++) {
    sAge[i] = -1 - random(12);  // they start one after the other
    sx[i] = sy[i] = 0;
  }
  // Bounce heights of a ball over 12 frames: up and down fast near the ground, slow at the top.
  static const int8_t HOP[12] PROGMEM = {4, 3, 2, 1, 1, 0, 0, 1, 1, 2, 3, 4};

  const int FRAMES = 100;  // x 50 ms
  const int RISE = 10;     // the cup comes up from below during the first half second
  const int LIFT = 76;     // then it is lifted twice
  for (int f = 0; f < FRAMES; f++) {
    matrix.fillScreen(LOW);

    // the cup: rising, still, or lifted (row 0 is free for that)
    int cupY = 0;
    if (f < RISE) {
      cupY = 6 - (f * 6) / (RISE - 1);  // 6 (only the rim shows) .. 0
    } else if (f >= LIFT) {
      int k = (f - LIFT) % 12;
      cupY = (k >= 2 && k < 8) ? -1 : 0;
    }
    drawRows(CUP, x0, cupY);
    // a shine going across the bowl (a dark diagonal) every 1.5 s
    int shine = (f - RISE) % 30;
    if (f >= RISE && shine < 10) {
      for (int r = 1; r <= 4; r++) {
        int c = shine - (r - 1);
        if (c >= 2 && c <= 8) matrix.drawPixel(x0 + c, cupY + r, LOW);
      }
    }

    if (f >= RISE) {
      // stars: each lives 6 frames, then comes back somewhere else
      for (int i = 0; i < STARS && i < 12; i++) {
        if (sAge[i] < 0) {
          sAge[i]++;
          continue;
        }
        if (sAge[i] == 0) {
          // a place on either side of the cup (a free column between it and the star),
          // not on the columns of the balls; a few tries, else it waits for the next turn
          boolean placed = false;
          for (int t = 0; t < 4 && !placed; t++) {
            int side = random(2);
            int room = side ? w - (x0 + ICON_W + 3) : x0 - 2;
            if (room < 1) continue;
            int x = side ? x0 + ICON_W + 3 + random(room) : random(room);
            int ball = side ? rightBall : leftBall;
            if (x >= ball - 1 && x <= ball + 4) continue;
            sx[i] = x;
            sy[i] = 1 + random(6);
            placed = true;
          }
          if (!placed) {
            sAge[i] = -1 - random(4);
            continue;
          }
        }
        drawTwinkle(sx[i], sy[i], sAge[i]);
        if (++sAge[i] > 5) sAge[i] = -random(6);
      }
      // two balls bouncing, one on each side, half a bounce apart
      int g = f - RISE;
      drawSmallBall(leftBall, pgm_read_byte(&HOP[g % 12]), g);
      drawSmallBall(rightBall, pgm_read_byte(&HOP[(g + 6) % 12]), -g);
    }
    matrix.write();
    serviceWait(50);
  }
  invalidateClock();
}
