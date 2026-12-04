#include "TimeFormat.h"
#include <time.h>
#include "I18n.h"

namespace {

// Anything before 2024-01-01 means NTP has not answered yet.
const time_t MIN_VALID_UTC = 1704067200;

struct TimeZoneOption {
  char id[14];
  char utc[7];      // standard UTC offset shown in the web form, e.g. "-03:00"
  char label[56];   // UTF-8 city names shown in the web form
  char posix[40];   // POSIX TZ rule (sign is inverted: "UYT3" = UTC-3)
};

// One entry per time zone, sorted by offset. Same offset with different daylight
// saving rules gets its own entry (e.g. Santiago vs Caracas).
// Kept in flash. Zone names use letters ("UYT3") rather than the quoted "<-03>3" form,
// which older cores (2.5.x) could not parse.
// Rules follow current tzdata: Paraguay is permanent -03 since 2024, Mexico has no DST
// since 2022, Iran since 2022, Fiji since 2022.
const TimeZoneOption TIME_ZONES[] PROGMEM = {
  {"baker",        "-12:00", "Isla Baker",                                     "BIT12"},
  {"pago_pago",    "-11:00", "Pago Pago, Samoa Americana",                     "SST11"},
  {"hawaii",       "-10:00", "Hawái",                                          "HST10"},
  {"marquesas",    "-09:30", "Islas Marquesas",                                "MART9:30"},
  {"alaska",       "-09:00", "Alaska",                                         "AKST9AKDT,M3.2.0,M11.1.0"},
  {"los_angeles",  "-08:00", "Los Ángeles, Vancouver, Tijuana",                "PST8PDT,M3.2.0,M11.1.0"},
  {"denver",       "-07:00", "Denver, Edmonton",                               "MST7MDT,M3.2.0,M11.1.0"},
  {"phoenix",      "-07:00", "Phoenix (Arizona)",                              "MST7"},
  {"chicago",      "-06:00", "Chicago, Winnipeg",                              "CST6CDT,M3.2.0,M11.1.0"},
  {"mexico_city",  "-06:00", "Ciudad de México, Guatemala, San José",          "CST6"},
  {"new_york",     "-05:00", "Nueva York, Toronto, Miami",                     "EST5EDT,M3.2.0,M11.1.0"},
  {"bogota",       "-05:00", "Bogotá, Lima, Quito, Panamá",                    "COT5"},
  {"halifax",      "-04:00", "Halifax",                                        "AST4ADT,M3.2.0,M11.1.0"},
  {"caracas",      "-04:00", "Caracas, La Paz, Manaos, Santo Domingo",         "VET4"},
  {"santiago",     "-04:00", "Santiago de Chile",                              "CLT4CLST,M9.1.6/24,M4.1.6/24"},
  {"newfoundland", "-03:30", "Terranova",                                      "NST3:30NDT,M3.2.0,M11.1.0"},
  {"montevideo",   "-03:00", "Montevideo, Buenos Aires, São Paulo, Asunción",  "UYT3"},
  {"noronha",      "-02:00", "Fernando de Noronha",                            "FNT2"},
  {"azores",       "-01:00", "Azores",                                         "AZOT1AZOST,M3.5.0/0,M10.5.0/1"},
  {"cape_verde",   "-01:00", "Cabo Verde",                                     "CVT1"},
  {"utc",          "+00:00", "UTC, Reikiavik",                                 "UTC0"},
  {"london",       "+00:00", "Londres, Lisboa, Dublín",                        "GMT0BST,M3.5.0/1,M10.5.0"},
  {"madrid",       "+01:00", "Madrid, París, Berlín, Roma",                    "CET-1CEST,M3.5.0,M10.5.0/3"},
  {"lagos",        "+01:00", "Lagos, Kinsasa",                                 "WAT-1"},
  {"athens",       "+02:00", "Atenas, Helsinki, Kiev",                         "EET-2EEST,M3.5.0/3,M10.5.0/4"},
  {"johannesburg", "+02:00", "Johannesburgo, Harare",                          "SAST-2"},
  {"moscow",       "+03:00", "Moscú, Estambul, Riad",                          "MSK-3"},
  {"tehran",       "+03:30", "Teherán",                                        "IRST-3:30"},
  {"dubai",        "+04:00", "Dubái, Bakú",                                    "GST-4"},
  {"kabul",        "+04:30", "Kabul",                                          "AFT-4:30"},
  {"karachi",      "+05:00", "Karachi, Taskent",                               "PKT-5"},
  {"india",        "+05:30", "India",                                          "IST-5:30"},
  {"kathmandu",    "+05:45", "Katmandú",                                       "NPT-5:45"},
  {"dhaka",        "+06:00", "Daca",                                           "BDT-6"},
  {"yangon",       "+06:30", "Rangún",                                         "MMT-6:30"},
  {"bangkok",      "+07:00", "Bangkok, Yakarta, Hanói",                        "ICT-7"},
  {"beijing",      "+08:00", "Pekín, Hong Kong, Singapur, Perth",              "CST-8"},
  {"tokyo",        "+09:00", "Tokio, Seúl",                                    "JST-9"},
  {"darwin",       "+09:30", "Darwin",                                         "ACST-9:30"},
  {"adelaide",     "+09:30", "Adelaida",                                       "ACST-9:30ACDT,M10.1.0,M4.1.0/3"},
  {"brisbane",     "+10:00", "Brisbane",                                       "AEST-10"},
  {"sydney",       "+10:00", "Sídney, Melbourne",                              "AEST-10AEDT,M10.1.0,M4.1.0/3"},
  {"solomon",      "+11:00", "Islas Salomón, Nueva Caledonia",                 "SBT-11"},
  {"fiji",         "+12:00", "Fiyi",                                           "FJT-12"},
  {"auckland",     "+12:00", "Auckland",                                       "NZST-12NZDT,M9.5.0,M4.1.0/3"},
  {"tonga",        "+13:00", "Tonga",                                          "TOT-13"},
  {"kiritimati",   "+14:00", "Kiritimati",                                     "LINT-14"},
};
// English labels, same order as TIME_ZONES, packed and NUL separated.
const char TZ_LABELS_EN[] PROGMEM =
  "Baker Island\0"
  "Pago Pago, American Samoa\0"
  "Hawaii\0"
  "Marquesas Islands\0"
  "Alaska\0"
  "Los Angeles, Vancouver, Tijuana\0"
  "Denver, Edmonton\0"
  "Phoenix (Arizona)\0"
  "Chicago, Winnipeg\0"
  "Mexico City, Guatemala, San José\0"
  "New York, Toronto, Miami\0"
  "Bogotá, Lima, Quito, Panama\0"
  "Halifax\0"
  "Caracas, La Paz, Manaus, Santo Domingo\0"
  "Santiago (Chile)\0"
  "Newfoundland\0"
  "Montevideo, Buenos Aires, São Paulo, Asunción\0"
  "Fernando de Noronha\0"
  "Azores\0"
  "Cape Verde\0"
  "UTC, Reykjavik\0"
  "London, Lisbon, Dublin\0"
  "Madrid, Paris, Berlin, Rome\0"
  "Lagos, Kinshasa\0"
  "Athens, Helsinki, Kyiv\0"
  "Johannesburg, Harare\0"
  "Moscow, Istanbul, Riyadh\0"
  "Tehran\0"
  "Dubai, Baku\0"
  "Kabul\0"
  "Karachi, Tashkent\0"
  "India\0"
  "Kathmandu\0"
  "Dhaka\0"
  "Yangon\0"
  "Bangkok, Jakarta, Hanoi\0"
  "Beijing, Hong Kong, Singapore, Perth\0"
  "Tokyo, Seoul\0"
  "Darwin\0"
  "Adelaide\0"
  "Brisbane\0"
  "Sydney, Melbourne\0"
  "Solomon Islands, New Caledonia\0"
  "Fiji\0"
  "Auckland\0"
  "Tonga\0"
  "Kiritimati\0";

const int TIME_ZONE_COUNT = sizeof(TIME_ZONES) / sizeof(TIME_ZONES[0]);

// Copies the zone with this id out of flash. Returns false if it doesn't exist.
bool loadZone(const String& id, TimeZoneOption& out) {
  for (int i = 0; i < TIME_ZONE_COUNT; i++) {
    memcpy_P(&out, &TIME_ZONES[i], sizeof(TimeZoneOption));
    if (id == out.id) {
      return true;
    }
  }
  return false;
}

// POSIX rule of the selected zone, reused when (re)starting NTP.
char currentPosix[40] = "UYT3";

}  // namespace

void startNtpClock() {
  // Pass the zone rule itself: configTime(offset, dst, ...) would replace it with a fixed offset.
  configTime(currentPosix, "pool.ntp.org", "time.google.com", "time.cloudflare.com");
  setSyncProvider(ntpLocalTime);
  setSyncInterval(60);  // re-read local time every minute so DST changes show up right away

  // Give NTP a few seconds on boot so the first screen already has the right time.
  unsigned long start = millis();
  while (time(nullptr) < MIN_VALID_UTC && millis() - start < 10000) {
    delay(100);
  }
  setTime(ntpLocalTime());  // no-op if still 0; TimeLib keeps retrying through the provider
}

String applyTimeZone(const String& id) {
  TimeZoneOption zone;
  if (!loadZone(id, zone)) {
    loadZone(DEFAULT_TIME_ZONE, zone);
  }
  strncpy(currentPosix, zone.posix, sizeof(currentPosix) - 1);
  setTZ(currentPosix);
  if (clockIsSet()) {
    setTime(ntpLocalTime());  // show the new zone immediately, not at the next sync
  }
  return String(zone.id);
}

bool clockIsSet() {
  return timeStatus() != timeNotSet;
}

time_t ntpLocalTime() {
  time_t utc = time(nullptr);
  if (utc < MIN_VALID_UTC) {
    return 0;  // TimeLib treats 0 as "sync failed" and tries again later
  }
  struct tm local;
  localtime_r(&utc, &local);
  tmElements_t elements;
  elements.Second = local.tm_sec;
  elements.Minute = local.tm_min;
  elements.Hour = local.tm_hour;
  elements.Wday = local.tm_wday + 1;
  elements.Day = local.tm_mday;
  elements.Month = local.tm_mon + 1;
  elements.Year = local.tm_year + 1900 - 1970;
  return makeTime(elements);
}

void writeTimeZoneOptions(const String& selectedId, void (*emit)(const String&)) {
  // The full list is ~4 KB of HTML: hand it out in ~512 byte pieces instead of one big String.
  const unsigned int CHUNK = 512;
  String options;
  options.reserve(CHUNK + 128);
  TimeZoneOption zone;
  for (int i = 0; i < TIME_ZONE_COUNT; i++) {
    memcpy_P(&zone, &TIME_ZONES[i], sizeof(TimeZoneOption));
    options += "<option value='";
    options += zone.id;
    options += "'";
    if (selectedId == zone.id) {
      options += " selected";
    }
    options += ">";
    if (uiLang == LANG_EN) {
      PGM_P label = TZ_LABELS_EN;
      for (int k = 0; k < i; k++) label += strlen_P(label) + 1;
      options += FPSTR(label);
    } else {
      options += zone.label;
    }
    options += " (UTC";
    options += zone.utc;
    options += ")</option>";
    if (options.length() >= CHUNK) {
      emit(options);
      options = "";
    }
  }
  if (options.length() > 0) {
    emit(options);
  }
}

String timeZoneLabel(const String& id) {
  TimeZoneOption zone;
  if (!loadZone(id, zone)) {
    loadZone(DEFAULT_TIME_ZONE, zone);
  }
  return String(zone.label);
}

String amPm() {
  return isPM() ? "PM" : "AM";
}

String zeroPad(int number) {
  if (number < 10) {
    return "0" + String(number);
  }
  return String(number);
}
