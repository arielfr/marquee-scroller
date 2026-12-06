#pragma once
// Small 11x8 icons inside the scrolling text (drawn by icons.ino).
//
// A text carries an icon as the private-use character ICON_CODEPOINT + n (UTF-8, see
// iconChar()). forDisplay() turns it into the two bytes ICON_CELL + 2n and ICON_CELL + 2n + 1,
// so the icon takes two letter cells (12 columns); scrollStep() draws it there, animated.
// The bytes 0x80-0xF7 are CP437 letters and symbols that forDisplay() never writes itself.

#define ICON_CODEPOINT 0xE000
#define ICON_CELL 0x80
#define ICON_W 11  // icon width in LEDs (the 12th column is the space before the next letter)

enum IconId : uint8_t {
  // alerts (the first five share their number with the alert types of alerts.ino)
  ICON_RAIN, ICON_SUN, ICON_STORM, ICON_WIND, ICON_SNOW, ICON_WARMER, ICON_COLDER,
  // current weather
  ICON_MOON, ICON_CLOUD, ICON_PARTLY, ICON_FOG,
  // everything else
  ICON_WIFI, ICON_HOME, ICON_NEWS, ICON_HEART, ICON_PRINTER, ICON_WARNING, ICON_NO_WIFI,
  ICON_SLEEP, ICON_PHONE, ICON_CHECK,
  // sky
  ICON_SUNRISE, ICON_SUNSET, ICON_MOON_PHASE,
  // current weather values (they draw the value itself)
  ICON_TEMPERATURE, ICON_HUMIDITY, ICON_WIND_ARROW,
  // special dates
  ICON_TREE, ICON_FIREWORK, ICON_PI, ICON_PUMPKIN, ICON_CAKE,
  // football, Formula 1
  ICON_BALL, ICON_FLAG,
  ICON_COUNT
};
// Cells go up to 0xF7: 0xF8 is the degree sign of the font.
static_assert(ICON_CELL + 2 * ICON_COUNT <= 0xF8, "too many icons");
