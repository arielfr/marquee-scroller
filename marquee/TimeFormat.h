#pragma once
// Local time from NTP + POSIX time zone rules (replaces the TimeZoneDB API).
//
// The ESP8266 keeps UTC in sync with NTP on its own (configTime). The selected
// zone is applied as a POSIX TZ rule (setTZ/configTime), so daylight saving changes happen
// automatically. TimeLib (hour(), minute(), weekday()...) is fed local time
// through setSyncProvider(ntpLocalTime).

#include <Arduino.h>
#include <TimeLib.h>

#define DEFAULT_TIME_ZONE "montevideo"

// Starts NTP sync and hooks TimeLib to it. Call once WiFi is connected.
void startNtpClock();
// Applies the zone with the given id (falls back to DEFAULT_TIME_ZONE). Returns the id applied.
String applyTimeZone(const String& id);
// True once the clock has been synced at least once (before that the time is meaningless).
bool clockIsSet();
// TimeLib sync provider: current local time as epoch seconds, or 0 while NTP has not answered.
time_t ntpLocalTime();

// Writes the <option> list for the web form (given zone id selected) in small pieces through emit().
void writeTimeZoneOptions(const String& selectedId, void (*emit)(const String&));
// Human readable name of the zone (e.g. "Montevideo").
String timeZoneLabel(const String& id);

// Spanish names used on the display and the web page.
String dayName();
String monthName();
String amPm();
String zeroPad(int number);
