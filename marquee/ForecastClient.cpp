#include "ForecastClient.h"
#include <ESP8266WiFi.h>
#include <ESP8266HTTPClient.h>
#include <ArduinoJson.h>
#include <time.h>
#include "NetTimeouts.h"

static const uint32_t SLOT_S = 900;    // 15 minutes
static const uint32_t HOUR_S = 3600;
static const uint32_t STALE_S = 3 * 3600UL;

// Only digits, sign and decimal point: the coordinates go into the URL as they are.
static String coordinate(const String& text) {
  String out;
  for (unsigned int i = 0; i < text.length(); i++) {
    char c = text.charAt(i);
    if ((c >= '0' && c <= '9') || c == '-' || c == '.') {
      out += c;
    } else if (c == ',') {
      out += '.';
    }
  }
  return out;
}

void ForecastClient::setLocation(const String& lat, const String& lon) {
  latitude = coordinate(lat);
  longitude = coordinate(lon);
}

bool ForecastClient::update() {
  if (latitude.length() == 0 || longitude.length() == 0) {
    error = F("no location");
    return false;
  }
  String url;
  url.reserve(420);
  url = F("http://api.open-meteo.com/v1/forecast?latitude=");
  url += latitude;
  url += F("&longitude=");
  url += longitude;
  url += F("&minutely_15=precipitation"
           "&hourly=precipitation_probability,weather_code,wind_gusts_10m"
           "&daily=weather_code,temperature_2m_max,temperature_2m_min,precipitation_probability_max"
           "&timezone=auto&timeformat=unixtime&forecast_days=3&forecast_hours=13&forecast_minutely_15=10");

  WiFiClient client;
  HTTPClient http;
  http.setTimeout(HTTP_TIMEOUT_MS);
  http.useHTTP10(true);  // plain body, no chunks: parsed straight from the stream
  http.setReuse(false);
  http.setUserAgent(F("marquee-scroller"));
  if (!http.begin(client, url)) {
    error = F("URL");
    return false;
  }
  int code = http.GET();
  if (code != HTTP_CODE_OK) {
    error = code < 0 ? HTTPClient::errorToString(code) : String(F("HTTP ")) + code;
    http.end();
    Serial.println(String(F("[forecast] ")) + error);
    return false;
  }

  JsonDocument filter;
  filter[F("minutely_15")][F("time")] = true;
  filter[F("minutely_15")][F("precipitation")] = true;
  filter[F("hourly")] = true;
  filter[F("daily")] = true;
  filter[F("reason")] = true;
  JsonDocument doc;
  DeserializationError parseError = deserializeJson(doc, http.getStream(), DeserializationOption::Filter(filter));
  http.end();
  if (parseError) {
    error = String(F("JSON ")) + parseError.c_str();
    Serial.println(String(F("[forecast] ")) + error);
    return false;
  }
  if (!doc[F("minutely_15")][F("time")].is<JsonArray>() || !doc[F("hourly")][F("time")].is<JsonArray>()) {
    error = doc[F("reason")].is<const char*>() ? String(doc[F("reason")].as<const char*>()) : String(F("no data"));
    Serial.println(String(F("[forecast] ")) + error);
    return false;
  }

  JsonArrayConst slotTimes = doc[F("minutely_15")][F("time")];
  JsonArrayConst slotRain = doc[F("minutely_15")][F("precipitation")];
  slots = 0;
  for (size_t i = 0; i < slotTimes.size() && slots < FC_SLOTS; i++) {
    slotEnd[slots] = slotTimes[i].as<uint32_t>();
    slotMm[slots] = slotRain[i].as<float>();  // null -> 0
    slots++;
  }

  JsonObjectConst hourly = doc[F("hourly")];
  JsonArrayConst hourTimes = hourly[F("time")];
  hours = 0;
  for (size_t i = 0; i < hourTimes.size() && hours < FC_HOURS; i++) {
    hourEnd[hours] = hourTimes[i].as<uint32_t>();
    hourProb[hours] = hourly[F("precipitation_probability")][i].as<uint8_t>();
    hourCode[hours] = hourly[F("weather_code")][i].as<uint8_t>();
    hourGust[hours] = hourly[F("wind_gusts_10m")][i].as<float>();
    hours++;
  }

  JsonObjectConst daily = doc[F("daily")];
  JsonArrayConst dayTimes = daily[F("time")];
  dayCount = 0;
  for (size_t i = 0; i < dayTimes.size() && dayCount < FC_DAYS; i++) {
    Day& d = days[dayCount++];
    d.start = dayTimes[i].as<uint32_t>();
    d.code = daily[F("weather_code")][i].as<uint8_t>();
    d.high = daily[F("temperature_2m_max")][i].as<float>();
    d.low = daily[F("temperature_2m_min")][i].as<float>();
    d.rainProb = daily[F("precipitation_probability_max")][i].as<uint8_t>();
  }

  error = "";
  updatedAt = time(nullptr);
  Serial.printf_P(PSTR("[forecast] %u pasos de 15 min, %u horas, %u dias\n"), slots, hours, dayCount);
  return true;
}

bool ForecastClient::isFresh(uint32_t nowUtc) const {
  return updatedAt != 0 && nowUtc >= updatedAt && nowUtc - updatedAt < STALE_S;
}

// Probability of rain of the hour that contains time (100 when the hourly data doesn't
// cover it: then the 15 minute data decides alone).
uint8_t ForecastClient::probAt(uint32_t t) const {
  for (int h = 0; h < hours; h++) {
    if (t > hourEnd[h] - HOUR_S && t <= hourEnd[h]) {
      return hourProb[h];
    }
  }
  return 100;
}

bool ForecastClient::wet(int i) const {
  return slotMm[i] >= FC_RAIN_MM && probAt(slotEnd[i]) >= FC_RAIN_PROB;
}

// Index of the 15 minute step that contains now (-1 if none).
static int currentSlot(const uint32_t* ends, uint8_t count, uint32_t now) {
  for (int i = 0; i < count; i++) {
    if (now < ends[i] && now + SLOT_S >= ends[i]) {
      return i;
    }
  }
  return -1;
}

bool ForecastClient::rainComing(uint32_t now, uint32_t& start) const {
  int cur = currentSlot(slotEnd, slots, now);
  if (cur >= 0 && wet(cur)) {
    return false;  // already raining: that is rainStopping()
  }
  for (int i = 0; i < slots; i++) {
    if (slotEnd[i] <= now) {
      continue;  // in the past
    }
    uint32_t from = slotEnd[i] - SLOT_S;
    if (from > now + FC_AHEAD_S) {
      break;
    }
    if (wet(i)) {
      start = from > now ? from : now;
      return true;
    }
  }
  return false;
}

bool ForecastClient::rainStopping(uint32_t now, uint32_t& stop) const {
  int cur = currentSlot(slotEnd, slots, now);
  if (cur < 0 || !wet(cur)) {
    return false;
  }
  for (int i = cur + 1; i < slots; i++) {
    uint32_t from = slotEnd[i] - SLOT_S;
    if (from > now + FC_AHEAD_S) {
      break;
    }
    // dry for at least half an hour (or up to the end of the data)
    if (!wet(i) && (i + 1 >= slots || !wet(i + 1))) {
      stop = from;
      return true;
    }
  }
  return false;
}

bool ForecastClient::storm(uint32_t now, uint32_t& at) const {
  for (int h = 0; h < hours; h++) {
    if (hourEnd[h] <= now) {
      continue;
    }
    uint32_t from = hourEnd[h] - HOUR_S;
    if (from > now + FC_HORIZON_S) {
      break;
    }
    uint8_t c = hourCode[h];
    if (c == 95 || c == 96 || c == 99) {
      at = from > now ? from : now;
      return true;
    }
  }
  return false;
}

bool ForecastClient::gusts(uint32_t now, float minKmh, uint32_t& at, float& kmh) const {
  for (int h = 0; h < hours; h++) {
    if (hourEnd[h] <= now) {
      continue;
    }
    uint32_t from = hourEnd[h] - HOUR_S;
    if (from > now + FC_HORIZON_S) {
      break;
    }
    if (hourGust[h] >= minKmh) {
      at = from > now ? from : now;
      kmh = hourGust[h];
      // the strongest gust of the rest of the period
      for (int k = h + 1; k < hours && hourEnd[k] - HOUR_S <= now + FC_HORIZON_S; k++) {
        if (hourGust[k] > kmh) kmh = hourGust[k];
      }
      return true;
    }
  }
  return false;
}

const ForecastClient::Day* ForecastClient::day(uint32_t now, int offset) const {
  for (int i = 0; i < dayCount; i++) {
    uint32_t end = (i + 1 < dayCount) ? days[i + 1].start : days[i].start + 86400UL;
    if (now >= days[i].start && now < end) {
      int k = i + offset;
      return (k >= 0 && k < dayCount) ? &days[k] : nullptr;
    }
  }
  return nullptr;
}
