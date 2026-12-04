#include "I18n.h"

uint8_t uiLang = LANG_ES;

namespace {

#define I18N_STR(id, es, en) \
  const char id##_es[] PROGMEM = es; \
  const char id##_en[] PROGMEM = en;
I18N_TEXTS(I18N_STR)
#undef I18N_STR

#define I18N_PTR_ES(id, es, en) id##_es,
#define I18N_PTR_EN(id, es, en) id##_en,
const char* const I18N_ES[T_COUNT] PROGMEM = { I18N_TEXTS(I18N_PTR_ES) };
const char* const I18N_EN[T_COUNT] PROGMEM = { I18N_TEXTS(I18N_PTR_EN) };
#undef I18N_PTR_ES
#undef I18N_PTR_EN

const char* const* const TABLES[LANG_COUNT] = { I18N_ES, I18N_EN };

}  // namespace

PGM_P T(TextId id) {
  if (id >= T_COUNT) {
    return PSTR("");
  }
  PGM_P text = (PGM_P)pgm_read_ptr(&TABLES[uiLang][id]);
  if (pgm_read_byte(text) == 0) {  // not translated / same text: use Spanish
    text = (PGM_P)pgm_read_ptr(&I18N_ES[id]);
  }
  return text;
}

uint8_t langFromCode(const String& code) {
  return code == "en" ? LANG_EN : LANG_ES;
}

// UTF-8 text -> plain text for the LED display: accented letters are shown without the
// accent (á -> a, ñ -> n) and other symbols the font can't draw are replaced, so text
// coming from the web or from OpenWeatherMap never shows up as garbage. The degree sign
// uses the font's own glyph (matrix.cp437(true)).
String forDisplay(const String& in) {
  String out;
  out.reserve(in.length());
  for (unsigned int i = 0; i < in.length(); i++) {
    uint8_t c = in[i];
    if (c < 0x80) {
      out += c < 0x20 ? ' ' : (char)c;  // control bytes would be drawn as symbols (or as icons)
      continue;
    }
    uint16_t cp = 0;
    if ((c & 0xE0) == 0xC0 && i + 1 < in.length()) {
      cp = ((c & 0x1F) << 6) | (in[i + 1] & 0x3F);
      i += 1;
    } else if ((c & 0xF0) == 0xE0 && i + 2 < in.length()) {
      cp = ((c & 0x0F) << 12) | ((in[i + 1] & 0x3F) << 6) | (in[i + 2] & 0x3F);
      i += 2;
    } else {
      continue;  // 4-byte sequences (emoji) and stray bytes are dropped
    }
    if (cp >= ICON_CODEPOINT && cp < ICON_CODEPOINT + ICON_COUNT) {
      out += (char)(ICON_CELL + 2 * (cp - ICON_CODEPOINT));
      out += (char)(ICON_CELL + 2 * (cp - ICON_CODEPOINT) + 1);
      continue;
    }
    char g;
    switch (cp) {
      case 0xE1: case 0xE0: case 0xE2: case 0xE4: case 0xE3: g = 'a'; break;
      case 0xE9: case 0xE8: case 0xEA: case 0xEB: g = 'e'; break;
      case 0xED: case 0xEC: case 0xEE: case 0xEF: g = 'i'; break;
      case 0xF3: case 0xF2: case 0xF4: case 0xF6: case 0xF5: g = 'o'; break;
      case 0xFA: case 0xF9: case 0xFB: case 0xFC: g = 'u'; break;
      case 0xF1: g = 'n'; break;
      case 0xE7: g = 'c'; break;
      case 0xC1: case 0xC0: case 0xC2: case 0xC4: case 0xC3: g = 'A'; break;
      case 0xC9: case 0xC8: case 0xCA: case 0xCB: g = 'E'; break;
      case 0xCD: case 0xCC: case 0xCE: case 0xCF: g = 'I'; break;
      case 0xD3: case 0xD2: case 0xD4: case 0xD6: case 0xD5: g = 'O'; break;
      case 0xDA: case 0xD9: case 0xDB: case 0xDC: g = 'U'; break;
      case 0xD1: g = 'N'; break;
      case 0xC7: g = 'C'; break;
      case 0xBF: case 0xA1: continue;    // ¿ ¡ are dropped
      case 0xB0: g = (char)0xF8; break;  // °
      case 0x3C0: g = (char)0xE3; break; // π (font glyph)
      case 0x2019: case 0x2018: g = '\''; break;
      case 0x201C: case 0x201D: case 0x201E: case 0xAB: case 0xBB: g = '"'; break;
      case 0x2013: case 0x2014: case 0x2022: g = '-'; break;
      case 0xA0: g = ' '; break;           // non-breaking space
      case 0x2026: out += F("..."); continue;
      default: g = '?';
    }
    out += g;
  }
  return out;
}
