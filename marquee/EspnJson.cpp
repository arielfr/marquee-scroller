#include "EspnJson.h"

namespace espn {

// ---------------------------------------------------------------- small helpers

void copyText(char* dst, size_t size, const char* src) {
  while (*src == ' ') src++;
  size_t len = strlen(src);
  if (len > size - 1) {
    len = size - 1;
    while (len > 0 && ((uint8_t)src[len] & 0xC0) == 0x80) len--;  // continuation byte
  }
  while (len > 0 && src[len - 1] == ' ') len--;
  memcpy(dst, src, len);
  dst[len] = 0;
}

uint32_t toU32(const char* text) {
  return strtoul(text, nullptr, 10);
}

uint8_t toU8(const char* text) {
  long v = atol(text);
  return v < 0 ? 0 : v > 255 ? 255 : (uint8_t)v;
}

bool isTrue(const char* text) {
  return strcmp_P(text, PSTR("true")) == 0;
}

static bool readDigits(const char* s, int count, int& out) {
  out = 0;
  for (int i = 0; i < count; i++) {
    if (s[i] < '0' || s[i] > '9') return false;
    out = out * 10 + (s[i] - '0');
  }
  return true;
}

// Days from the civil date as in H. Hinnant's "chrono-compatible low-level date algorithms".
uint32_t parseUtc(const char* s) {
  int y, mo, d, h, mi, sec = 0;
  if (strlen(s) < 16 || !readDigits(s, 4, y) || s[4] != '-' || !readDigits(s + 5, 2, mo) || s[7] != '-' ||
      !readDigits(s + 8, 2, d) || s[10] != 'T' || !readDigits(s + 11, 2, h) || s[13] != ':' ||
      !readDigits(s + 14, 2, mi)) {
    return 0;
  }
  if (s[16] == ':' && !readDigits(s + 17, 2, sec)) return 0;
  if (y < 1970 || mo < 1 || mo > 12 || d < 1 || d > 31 || h > 23 || mi > 59 || sec > 60) return 0;
  y -= mo <= 2;
  int32_t era = y / 400;
  uint32_t yoe = y - era * 400;                                       // [0, 399]
  uint32_t doy = (153 * (mo > 2 ? mo - 3 : mo + 9) + 2) / 5 + d - 1;  // [0, 365]
  uint32_t doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;              // [0, 146096]
  int32_t days = era * 146097 + (int32_t)doe - 719468;
  return (uint32_t)days * 86400UL + h * 3600UL + mi * 60UL + sec;
}

// ---------------------------------------------------------------- JSON path

void PathListener::key(String name) {
  if (depth < 0 || depth >= PATH_KEPT) return;
  uint8_t code = 1;
  PGM_P k = keys;
  path[depth].key = K_OTHER;
  while (pgm_read_byte(k)) {
    if (strcmp_P(name.c_str(), k) == 0) {
      path[depth].key = code;
      return;
    }
    k += strlen_P(k) + 1;
    code++;
  }
}

void PathListener::value(String text) {
  if (!done) onValue(text.c_str());
  nextItem();
}

void PathListener::push(bool array) {
  depth++;
  if (depth >= PATH_LIMIT) {
    bad = true;
    return;
  }
  if (depth < PATH_KEPT) {
    path[depth].key = K_OTHER;
    path[depth].index = 0;
    path[depth].array = array;
  }
  if (!done) onStart();
}

void PathListener::pop() {
  if (!done && depth >= 0) onEnd();
  depth--;
  nextItem();
}

void PathListener::nextItem() {
  if (depth >= 0 && depth < PATH_KEPT && path[depth].array && path[depth].index < 255) path[depth].index++;
}

// ---------------------------------------------------------------- feeder

// "\uXXXX" escapes become UTF-8 before the parser sees them: the library decodes them wrong
// (and anything above 0x7F as a space). ESPN sends plain UTF-8 today.
void JsonFeeder::put(char c) {
  if (hexLeft) {
    int v = (c >= '0' && c <= '9') ? c - '0' : (c >= 'a' && c <= 'f') ? c - 'a' + 10 : (c >= 'A' && c <= 'F') ? c - 'A' + 10 : 0;
    code = (code << 4) | v;
    if (--hexLeft == 0) codepoint(code);
    return;
  }
  if (inString) {
    if (escaped) {
      escaped = false;
      if (c == 'u') {
        hexLeft = 4;
        code = 0;
        return;
      }
      parser.parse('\\');
    } else if (c == '\\') {
      escaped = true;
      return;
    } else if (c == '"') {
      inString = false;
    }
  } else if (c == '"') {
    inString = true;
  }
  high = 0;
  parser.parse(c);
}

void JsonFeeder::codepoint(uint32_t cp) {
  if (cp >= 0xD800 && cp < 0xDC00) {
    high = cp;
    return;
  }
  if (cp >= 0xDC00 && cp < 0xE000) {
    if (!high) return;
    cp = 0x10000 + ((high - 0xD800) << 10) + (cp - 0xDC00);
  }
  high = 0;
  if (cp == '"' || cp == '\\') {
    parser.parse('\\');
    parser.parse((char)cp);
  } else if (cp < 0x20) {
    parser.parse(' ');
  } else if (cp < 0x80) {
    parser.parse((char)cp);
  } else if (cp < 0x800) {
    parser.parse((char)(0xC0 | (cp >> 6)));
    parser.parse((char)(0x80 | (cp & 0x3F)));
  } else if (cp < 0x10000) {
    parser.parse((char)(0xE0 | (cp >> 12)));
    parser.parse((char)(0x80 | ((cp >> 6) & 0x3F)));
    parser.parse((char)(0x80 | (cp & 0x3F)));
  } else {
    parser.parse((char)(0xF0 | (cp >> 18)));
    parser.parse((char)(0x80 | ((cp >> 12) & 0x3F)));
    parser.parse((char)(0x80 | ((cp >> 6) & 0x3F)));
    parser.parse((char)(0x80 | (cp & 0x3F)));
  }
}

}  // namespace espn
