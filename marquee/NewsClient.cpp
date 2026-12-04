#include "NewsClient.h"
#include <ESP8266WiFi.h>
#include <WiFiClientSecureBearSSL.h>
#include <ESP8266HTTPClient.h>
#include <time.h>
#include <umm_malloc/umm_malloc.h>
#include <umm_malloc/umm_malloc_cfg.h>
#include "I18n.h"
#include "NetTimeouts.h"
#include <utility>

static const uint32_t CLOCK_VALID_AFTER = 1600000000UL;  // before this NTP has not answered yet
static const uint32_t MAX_AGE = 7UL * 86400UL;           // older items are leftovers, never shown
// The HTTPS connection takes ~31 KB: a 16.7 KB receive buffer (one block) plus BearSSL's
// state and stack. Below these numbers the clock could run out of memory and reset.
static const uint32_t MIN_FREE_HEAP = 32000;
static const uint32_t MIN_FREE_BLOCK = 20000;

// Step of the download, kept in RTC memory: if the clock crashes, the next boot can tell
// where (see readLastCrash() in marquee.ino).
static void markPhase(uint32_t phase) {
  ESP.rtcUserMemoryWrite(8, &phase, sizeof(phase));
}

void NewsClient::configure(const Config& config) {
  cfg = config;
  cfg.windowHours = constrain(cfg.windowHours, 1, 48);
  cfg.maxItems = constrain(cfg.maxItems, 1, NEWS_MAX_ITEMS);
}

String NewsClient::getTitle(int index) const {
  return (index >= 0 && index < itemCount) ? items[index].title : String();
}

uint32_t NewsClient::getPublished(int index) const {
  return (index >= 0 && index < itemCount) ? items[index].published : 0;
}

static String hostOf(const String& url) {
  int start = url.indexOf(F("://"));
  start = start < 0 ? 0 : start + 3;
  int end = url.indexOf('/', start);
  return url.substring(start, end < 0 ? url.length() : end);
}

// ---------------------------------------------------------------- download

void NewsClient::update() {
  lastStats = Stats();
  lastStats.heapBefore = ESP.getFreeHeap();
  lastStats.blockBefore = ESP.getMaxFreeBlockSize();
  uint32_t start = millis();

  if (cfg.url.length() == 0) {
    lastStats.error = F("no URL");
    return;
  }
  if (lastStats.heapBefore < MIN_FREE_HEAP || lastStats.blockBefore < MIN_FREE_BLOCK) {
    // Not enough room for the HTTPS connection: keep the current headlines, try next time.
    lastStats.error = F("memory");
    Serial.printf("[news] poca memoria (%u libre, bloque %u): se reintenta despues\n",
                  lastStats.heapBefore, lastStats.blockBefore);
    return;
  }

  // Memory for the headlines is reserved once, before the TLS buffers exist, and reused on
  // every update: strings allocated while the connection is open would end up in the middle
  // of the heap and, once TLS frees its 31 KB, leave no block big enough for the next time.
  for (int i = 0; i < cfg.maxItems; i++) {
    items[i].title.reserve(NEWS_TITLE_MAX);
  }

  uint32_t oomBefore = umm_get_oom_count();
  nowUtc = time(nullptr);
  Serial.println(String(F("[news] ")) + cfg.url);

  {
    BearSSL::WiFiClientSecure client;
    client.setInsecure();  // public headlines only: no secrets travel, and there is no room for a CA store
    client.setBufferSizes(16709, 512);  // a full TLS record in (no news site accepts MFLN), small requests out
    client.setTimeout(HTTP_TIMEOUT_MS);
    String host = hostOf(cfg.url);
    if (host != sessionHost) {
      session = BearSSL::Session();  // another server: start over
      sessionHost = host;
    } else {
      lastStats.resumed = true;
    }
    client.setSession(&session);

    HTTPClient http;
    http.setTimeout(HTTP_TIMEOUT_MS);
    http.useHTTP10(true);  // no chunked transfer: the body is the plain XML up to the end
    http.setReuse(false);
    http.setFollowRedirects(HTTPC_FORCE_FOLLOW_REDIRECTS);
    http.setUserAgent(F("Mozilla/5.0 (compatible; marquee-scroller)"));
    markPhase(1);  // connect + TLS handshake
    if (!http.begin(client, cfg.url)) {
      lastStats.error = F("URL");
    } else {
      int code = http.GET();
      lastStats.connectMs = millis() - start;
      lastStats.httpCode = code;
      lastStats.heapMin = ESP.getFreeHeap();
      if (code != HTTP_CODE_OK) {
        // (the error text is written once the connection is closed, see below)
      } else {
        markPhase(2);  // reading
        itemCount = 0;
        for (auto& item : items) {
          item.title = "";  // keeps the reserved memory
          item.published = 0;
        }
        resetParser();
        WiFiClient* stream = http.getStreamPtr();
        uint8_t buff[256];
        uint32_t readStart = millis();
        lastStats.stop = "end";
        while (stream->connected() || stream->available()) {
          if (millis() - readStart > HTTP_READ_DEADLINE_MS) {
            lastStats.stop = "timeout";
            break;
          }
          if (lastStats.bytes >= cfg.maxBytes) {
            lastStats.stop = "bytes";
            break;
          }
          size_t size = stream->available();
          if (size) {
            int c = stream->readBytes(buff, size > sizeof(buff) ? sizeof(buff) : size);
            for (int i = 0; i < c && !stopReading; i++) {
              parse((char)buff[i]);
            }
            lastStats.bytes += c;
            uint32_t freeNow = ESP.getFreeHeap();
            if (freeNow < lastStats.heapMin) lastStats.heapMin = freeNow;
            if (stopReading) {
              break;  // lastStats.stop was set by finishItem()
            }
          } else {
            delay(1);
          }
        }
      }
      markPhase(3);  // closing
      // Close the TLS connection ourselves: HTTPClient::end() would first read (and decrypt)
      // everything still arriving, i.e. download a good part of the rest of the feed.
      client.stop();
      http.end();
      if (lastStats.httpCode != HTTP_CODE_OK) {
        int code = lastStats.httpCode;
        lastStats.error = code < 0 ? HTTPClient::errorToString(code) : String(F("HTTP ")) + code;
      }
    }
  }
  markPhase(0);

  if (lastStats.httpCode == HTTP_CODE_OK) {
    // Newest first.
    for (int i = 1; i < itemCount; i++) {
      for (int j = i; j > 0 && items[j].published > items[j - 1].published; j--) {
        std::swap(items[j], items[j - 1]);  // moves the buffers, no new allocation
      }
    }
    // Only those inside the window; when there are none, the newest ones (if allowed).
    if (nowUtc > CLOCK_VALID_AFTER) {
      uint32_t limit = nowUtc - (uint32_t)cfg.windowHours * 3600UL;
      if (lastStats.itemsInWindow > 0 || !cfg.widenIfEmpty) {
        while (itemCount > 0 && items[itemCount - 1].published < limit) {
          itemCount--;
          items[itemCount].title = "";
        }
      } else if (itemCount > 0) {
        lastStats.widened = true;
      }
    }
  }

  lastStats.totalMs = millis() - start;
  lastStats.oom = umm_get_oom_count() - oomBefore;
  Serial.printf("[news] HTTP %d, %u bytes (%s), %u items (%u en ventana), %u guardados, conexion %u ms, total %u ms, heap %u -> min %u\n",
                lastStats.httpCode, lastStats.bytes, lastStats.stop, lastStats.itemsSeen, lastStats.itemsInWindow,
                itemCount, lastStats.connectMs, lastStats.totalMs, lastStats.heapBefore, lastStats.heapMin);
}

// ---------------------------------------------------------------- tag scanner

void NewsClient::resetParser() {
  state = TEXT;
  inItem = false;
  stopReading = false;
  tagLen = 0;
  cdataBrackets = 0;
  capture = nullptr;
  rawTitle[0] = rawDate[0] = 0;
}

void NewsClient::startCapture(char* buffer, uint16_t size) {
  capture = buffer;
  captureMax = size - 1;
  captureLen = 0;
  buffer[0] = 0;
}

static inline void append(char* buffer, uint16_t& len, uint16_t max, char c) {
  if (buffer && len < max) {
    buffer[len++] = c;
    buffer[len] = 0;
  }
}

void NewsClient::parse(char c) {
  switch (state) {
    case TEXT:
      if (c == '<') {
        state = TAG;
        tagNameDone = false;
        tagLen = 0;
      } else {
        append(capture, captureLen, captureMax, c);
      }
      break;

    case TAG:
      if (c == '>') {
        tagName[tagLen] = 0;
        state = TEXT;
        handleTag();
      } else if (!tagNameDone) {
        if (c == ' ' || c == '\t' || c == '\n' || c == '\r' || (c == '/' && tagLen > 0)) {
          tagNameDone = true;
        } else if (tagLen < sizeof(tagName) - 1) {
          tagName[tagLen++] = c;
          if (tagLen == 8 && memcmp(tagName, "![CDATA[", 8) == 0) {
            state = CDATA;  // raw text up to "]]>", '<' and '>' included
            cdataBrackets = 0;
          }
        }
      }
      break;

    case CDATA:
      if (c == ']') {
        cdataBrackets++;
      } else if (c == '>' && cdataBrackets >= 2) {
        for (uint8_t i = 2; i < cdataBrackets; i++) append(capture, captureLen, captureMax, ']');
        cdataBrackets = 0;
        state = TEXT;
      } else {
        for (uint8_t i = 0; i < cdataBrackets; i++) append(capture, captureLen, captureMax, ']');
        cdataBrackets = 0;
        append(capture, captureLen, captureMax, c);
      }
      break;
  }
}

// &amp; &lt; &gt; &quot; &apos; &#NN; &#xNN; -> characters (UTF-8), in place.
static void decodeEntities(char* s) {
  char* out = s;
  while (*s) {
    if (*s != '&') {
      *out++ = *s++;
      continue;
    }
    char* semi = strchr(s, ';');
    if (!semi || semi - s > 8) {
      *out++ = *s++;
      continue;
    }
    uint32_t cp = 0;
    if (strncmp(s, "&amp;", 5) == 0) cp = '&';
    else if (strncmp(s, "&lt;", 4) == 0) cp = '<';
    else if (strncmp(s, "&gt;", 4) == 0) cp = '>';
    else if (strncmp(s, "&quot;", 6) == 0) cp = '"';
    else if (strncmp(s, "&apos;", 6) == 0) cp = '\'';
    else if (strncmp(s, "&nbsp;", 6) == 0) cp = ' ';
    else if (s[1] == '#') cp = (s[2] == 'x' || s[2] == 'X') ? strtoul(s + 3, nullptr, 16) : strtoul(s + 2, nullptr, 10);
    if (cp == 0) {
      *out++ = *s++;
      continue;
    }
    if (cp < 0x80) {
      *out++ = cp;
    } else if (cp < 0x800) {
      *out++ = 0xC0 | (cp >> 6);
      *out++ = 0x80 | (cp & 0x3F);
    } else if (cp < 0x10000) {
      *out++ = 0xE0 | (cp >> 12);
      *out++ = 0x80 | ((cp >> 6) & 0x3F);
      *out++ = 0x80 | (cp & 0x3F);
    }  // characters beyond the BMP (emoji) are dropped
    s = semi + 1;
  }
  *out = 0;
}

// Decodes entities, turns line breaks into spaces and trims, in place.
static void tidy(char* s) {
  decodeEntities(s);
  char* out = s;
  bool space = true;  // drops leading spaces and collapses runs
  for (char* p = s; *p; p++) {
    char c = (*p == '\n' || *p == '\r' || *p == '\t') ? ' ' : *p;
    if (c == ' ' && space) continue;
    space = c == ' ';
    *out++ = c;
  }
  if (out > s && out[-1] == ' ') out--;
  *out = 0;
}

// Cuts the text to less than max bytes without splitting a UTF-8 character.
// A longer headline is cut at the last space and ends in "...", so no word is left halfway.
static void fitUtf8(char* s, size_t max) {
  size_t len = strlen(s);
  if (len < max) {
    return;
  }
  len = max - 4;  // room for "..." and the end of the string
  while (len > 0 && (s[len] & 0xC0) == 0x80) len--;  // continuation byte: back to the start
  size_t space = len;
  while (space > 0 && s[space] != ' ') space--;
  if (space > len / 2) {
    len = space;  // (a very long word: cut it anyway)
  }
  while (len > 0 && (s[len - 1] == ' ' || s[len - 1] == ',' || s[len - 1] == ':')) len--;
  strcpy(s + len, "...");
}

void NewsClient::handleTag() {
  if (strcmp(tagName, "item") == 0 || strcmp(tagName, "entry") == 0) {
    inItem = true;
    rawTitle[0] = rawDate[0] = 0;
    capture = nullptr;
  } else if (strcmp(tagName, "/item") == 0 || strcmp(tagName, "/entry") == 0) {
    capture = nullptr;
    if (inItem) {
      finishItem();
    }
    inItem = false;
  } else if (!inItem) {
    return;
  } else if (strcmp(tagName, "title") == 0) {
    startCapture(rawTitle, sizeof(rawTitle));
  } else if (strcmp(tagName, "pubDate") == 0 || strcmp(tagName, "dc:date") == 0 ||
             strcmp(tagName, "published") == 0 || strcmp(tagName, "updated") == 0) {
    if (rawDate[0] == 0) {
      startCapture(rawDate, sizeof(rawDate));
    }
  } else if (tagName[0] == '/') {
    capture = nullptr;
  }
}

// Days from 1970-01-01 (H. Hinnant's days_from_civil).
static long daysFromCivil(int year, int month, int day) {
  int y = year - (month <= 2);
  int era = y / 400;
  int yoe = y - era * 400;
  int doy = (153 * (month + (month > 2 ? -3 : 9)) + 2) / 5 + day - 1;
  int doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return (long)era * 146097 + doe - 719468;
}

// "+0300", "-03:00", "GMT", "EST"... -> seconds east of UTC.
static long zoneOffset(const char* zone) {
  if (zone[0] == '+' || zone[0] == '-') {
    int hh = 0, mm = 0;
    if (strlen(zone) >= 6 && zone[3] == ':') {
      sscanf(zone + 1, "%2d:%2d", &hh, &mm);
    } else {
      sscanf(zone + 1, "%2d%2d", &hh, &mm);
    }
    long offset = hh * 3600L + mm * 60L;
    return zone[0] == '-' ? -offset : offset;
  }
  if (strcmp(zone, "EST") == 0) return -5 * 3600L;
  if (strcmp(zone, "EDT") == 0) return -4 * 3600L;
  if (strcmp(zone, "CST") == 0) return -6 * 3600L;
  if (strcmp(zone, "CDT") == 0) return -5 * 3600L;
  if (strcmp(zone, "PST") == 0) return -8 * 3600L;
  if (strcmp(zone, "PDT") == 0) return -7 * 3600L;
  return 0;  // GMT, UT, UTC, Z or unknown
}

// RSS "Thu, 03 Dec 2026 19:31:43 -0300" or ISO 8601 "2026-12-03T19:31:43-03:00" (RDF, Atom)
// -> UTC epoch seconds (0 when it can't be read).
static uint32_t parseDate(const char* text) {
  while (*text == ' ') text++;
  int year, month, day, hh, mm, ss = 0;
  long offset = 0;
  if (isdigit(text[0]) && text[4] == '-') {
    if (sscanf(text, "%4d-%2d-%2dT%2d:%2d:%2d", &year, &month, &day, &hh, &mm, &ss) < 5) {
      return 0;
    }
    const char* zone = text + 16;  // after "YYYY-MM-DDTHH:MM"
    while (*zone && *zone != 'Z' && *zone != '+' && *zone != '-') zone++;
    offset = zoneOffset(zone);
  } else {
    static const char months[] = "JanFebMarAprMayJunJulAugSepOctNovDec";
    const char* p = strchr(text, ',');
    p = p ? p + 1 : text;
    char mon[4] = {0};
    char zone[8] = {0};
    if (sscanf(p, " %d %3s %d %d:%d:%d %7s", &day, mon, &year, &hh, &mm, &ss, zone) < 5) {
      return 0;
    }
    const char* found = mon[0] ? strstr(months, mon) : nullptr;
    if (!found) {
      return 0;
    }
    month = (found - months) / 3 + 1;
    offset = zoneOffset(zone);
  }
  if (year < 2000 || month < 1 || month > 12 || day < 1 || day > 31) {
    return 0;
  }
  return (uint32_t)(daysFromCivil(year, month, day) * 86400L + hh * 3600L + mm * 60L + ss - offset);
}

// Plain lowercase text without accents, to compare words ("Fútbol" -> "futbol").
static String folded(const String& text) {
  String out = forDisplay(text);
  out.toLowerCase();
  return out;
}

bool NewsClient::excluded(const String& title) const {
  if (cfg.exclude.length() == 0) {
    return false;
  }
  String text = folded(title);
  int start = 0;
  while (start < (int)cfg.exclude.length()) {
    int comma = cfg.exclude.indexOf(',', start);
    if (comma < 0) comma = cfg.exclude.length();
    String word = folded(cfg.exclude.substring(start, comma));
    word.trim();
    if (word.length() > 0 && text.indexOf(word) >= 0) {
      return true;
    }
    start = comma + 1;
  }
  return false;
}

void NewsClient::finishItem() {
  lastStats.itemsSeen++;
  uint32_t published = parseDate(rawDate);
  bool clockValid = nowUtc > CLOCK_VALID_AFTER;
  if (clockValid) {
    if (published == 0 || published > nowUtc + 3600UL || published + MAX_AGE < nowUtc) {
      return;  // no date, from the future, or a leftover from long ago
    }
    bool inWindow = published + (uint32_t)cfg.windowHours * 3600UL >= nowUtc;
    if (inWindow) {
      lastStats.itemsInWindow++;
    } else if (cfg.sorted && (lastStats.itemsInWindow > 0 || !cfg.widenIfEmpty)) {
      stopReading = true;  // newest first: everything after this is older still
      lastStats.stop = "old";
      return;
    }
  }

  // Is there room, or is it newer than the oldest one kept?
  int slot = -1;
  if (itemCount < cfg.maxItems) {
    slot = itemCount;
  } else {
    int oldest = 0;
    for (int i = 1; i < itemCount; i++) {
      if (items[i].published < items[oldest].published) oldest = i;
    }
    if (published <= items[oldest].published) {
      return;
    }
    slot = oldest;
  }

  tidy(rawTitle);
  fitUtf8(rawTitle, NEWS_TITLE_MAX);  // fits the reserved memory: no reallocation
  if (rawTitle[0] == 0) {
    return;
  }
  for (int i = 0; i < itemCount; i++) {
    if (items[i].title == rawTitle) {
      return;  // same story twice
    }
  }
  if (excluded(rawTitle)) {
    return;
  }
  items[slot].title = rawTitle;  // copied into the reserved buffer
  items[slot].published = published;
  if (slot == itemCount) {
    itemCount++;
  }
  if (cfg.sorted && itemCount >= cfg.maxItems) {
    stopReading = true;  // newest first: we already have the N newest
    lastStats.stop = "enough";
  }
}
