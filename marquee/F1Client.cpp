#include "F1Client.h"
#include <time.h>
#include <new>
#include "EspnJson.h"

using espn::copyText;
using espn::isTrue;
using espn::parseUtc;
using espn::PathListener;
using espn::toU32;
using espn::toU8;

#define F1_BASE_URL "http://site.api.espn.com/apis/site/v2/sports/racing/f1/"

// Most bytes read of each answer: the calendar comes first in the scoreboard (~6 KB, the
// rest is not read), a weekend is 35-45 KB and the drivers are read from its race, the last
// session.
static const uint32_t CALENDAR_MAX_BYTES = 20000;
static const uint32_t WEEKEND_MAX_BYTES = 64000;
static const uint32_t DRIVERS_MAX_BYTES = 64000;

static const uint32_t CALENDAR_KEEP_AFTER_S = 24 * 3600UL;  // a GP stays this long after its end
static const uint8_t DRIVER_LIST_NAME_MAX = 32;              // "Andrea Kimi Antonelli"

// ---------------------------------------------------------------- JSON path

// The keys the parsers look at; any other key is K_OTHER. Same order as KEY_NAMES.
enum Key : uint8_t {
  K_OTHER, K_LEAGUES, K_CALENDAR, K_START_DATE, K_END_DATE, K_EVENT, K_REF, K_EVENTS, K_ID,
  K_SHORT_NAME, K_CIRCUIT, K_ADDRESS, K_CITY, K_COMPETITIONS, K_DATE, K_TYPE, K_ABBREVIATION,
  K_STATUS, K_PERIOD, K_STATE, K_COMPLETED, K_COMPETITORS, K_ORDER, K_ATHLETE, K_DISPLAY_NAME
};
static const char KEY_NAMES[] PROGMEM =
  "leagues\0calendar\0startDate\0endDate\0event\0$ref\0events\0id\0"
  "shortName\0circuit\0address\0city\0competitions\0date\0type\0abbreviation\0"
  "status\0period\0state\0completed\0competitors\0order\0athlete\0displayName\0";

// "SS", "SR", "Qual", "Race" -> F1Kind; F1_KINDS for the practice sessions.
static uint8_t kindOf(const char* abbreviation) {
  if (!strcmp_P(abbreviation, PSTR("Race"))) return F1_RACE;
  if (!strcmp_P(abbreviation, PSTR("Qual"))) return F1_QUALI;
  if (!strcmp_P(abbreviation, PSTR("SR"))) return F1_SPRINT;
  if (!strcmp_P(abbreviation, PSTR("SS"))) return F1_SPRINT_QUALI;
  return F1_KINDS;
}

// "I. Hadjar" -> "Hadjar"; "Hadjar" stays.
static void copySurname(char* dst, size_t size, const char* shortName) {
  const char* dot = strstr_P(shortName, PSTR(". "));
  copyText(dst, size, dot ? dot + 2 : shortName);
}

// ".../leagues/f1/events/600057427?lang=en" -> 600057427
static uint32_t eventIdOfRef(const char* ref) {
  const char* p = strstr_P(ref, PSTR("/events/"));
  return p ? toU32(p + 8) : 0;
}

// scoreboard: { "leagues": [ { ..., "calendar": [ { "label", "startDate", "endDate",
// "event": { "$ref" } }, ... ] } ], "events": [...] }. Reading stops when "leagues" ends.
class CalendarListener : public PathListener {
  public:
    F1CalendarGp list[F1_CAL_KEEP];
    uint8_t count = 0;
    uint32_t now = 0;
    bool sawCalendar = false;

    CalendarListener() : PathListener(KEY_NAMES) {}

  protected:
    void onValue(const char* text) override {
      if (!inEntry()) return;
      if (depth == 4) {
        uint8_t k = keyAt(4);
        if (k == K_START_DATE) entry.start = parseUtc(text);
        else if (k == K_END_DATE) entry.end = parseUtc(text);
      } else if (depth == 5 && keyAt(4) == K_EVENT && keyAt(5) == K_REF) {
        entry.id = eventIdOfRef(text);
      }
    }
    void onStart() override {
      if (depth == 4 && inEntry()) {
        entry = F1CalendarGp();
      } else if (depth == 3 && keyAt(0) == K_LEAGUES && indexAt(1) == 0 && keyAt(2) == K_CALENDAR) {
        sawCalendar = true;
      }
    }
    void onEnd() override {
      if (depth == 4 && inEntry()) {
        // ESPN lists the calendar in date order; kept only when it has not been over for a day
        if (entry.id != 0 && entry.end != 0 && entry.end + CALENDAR_KEEP_AFTER_S > now && count < F1_CAL_KEEP) {
          list[count++] = entry;
        }
      } else if (depth == 1 && keyAt(0) == K_LEAGUES) {
        done = true;  // the events after it are not needed
      }
    }

  private:
    F1CalendarGp entry;

    bool inEntry() const {
      return depth >= 4 && keyAt(0) == K_LEAGUES && indexAt(1) == 0 && keyAt(2) == K_CALENDAR;
    }
};

// scoreboard/{eventId}: the event object is the whole answer.
//   id, shortName, circuit { id, address { city } },
//   competitions [ { date, type { abbreviation }, status { period, type { state, completed } },
//                    competitors [ { id, order, athlete { shortName, displayName } } ] } ]
// The sessions are read one by one into a scratch session and copied to their place when
// they end (the type of a session may come after its drivers).
class WeekendListener : public PathListener {
  public:
    F1Weekend result;
    uint32_t driverId = 0;

    WeekendListener() : PathListener(KEY_NAMES) { memset((void*)&result, 0, sizeof(result)); }

  protected:
    void onValue(const char* text) override {
      if (depth == 0) {
        uint8_t k = keyAt(0);
        if (k == K_ID) result.id = toU32(text);
        else if (k == K_SHORT_NAME) copyText(result.espnName, sizeof(result.espnName), text);
        return;
      }
      uint8_t k0 = keyAt(0);
      if (k0 == K_CIRCUIT) {
        if (depth == 1 && keyAt(1) == K_ID) result.circuitId = toU32(text);
        else if (depth == 2 && keyAt(1) == K_ADDRESS && keyAt(2) == K_CITY) copyText(result.city, sizeof(result.city), text);
        return;
      }
      if (k0 != K_COMPETITIONS || depth < 2) return;
      uint8_t k2 = keyAt(2);
      if (depth == 2) {
        if (k2 == K_DATE) session.start = parseUtc(text);
      } else if (depth == 3 && k2 == K_TYPE && keyAt(3) == K_ABBREVIATION) {
        kind = kindOf(text);
      } else if (k2 == K_STATUS) {
        if (depth == 3 && keyAt(3) == K_PERIOD) {
          session.lap = toU8(text);
        } else if (depth == 4 && keyAt(3) == K_TYPE) {
          uint8_t k4 = keyAt(4);
          if (k4 == K_STATE) {
            session.state = !strcmp_P(text, PSTR("in")) ? F1_IN : !strcmp_P(text, PSTR("post")) ? F1_POST : F1_PRE;
          } else if (k4 == K_COMPLETED) {
            session.completed = isTrue(text);
          }
        }
      } else if (k2 == K_COMPETITORS && depth >= 4) {
        uint8_t k4 = keyAt(4);
        if (depth == 4) {
          if (k4 == K_ID) id = toU32(text);
          else if (k4 == K_ORDER) order = toU8(text);
        } else if (depth == 5 && k4 == K_ATHLETE && keyAt(5) == K_SHORT_NAME) {
          copySurname(surname, sizeof(surname), text);
        }
      }
    }

    void onStart() override {
      if (keyAt(0) != K_COMPETITIONS) return;
      if (depth == 2) {
        memset((void*)&session, 0, sizeof(session));
        session.state = F1_PRE;
        kind = F1_KINDS;
      } else if (depth == 4 && keyAt(2) == K_COMPETITORS) {
        id = 0;
        order = 0;
        surname[0] = 0;
      }
    }

    void onEnd() override {
      if (depth == 0) {
        done = true;
        return;
      }
      if (keyAt(0) != K_COMPETITIONS) return;
      if (depth == 4 && keyAt(2) == K_COMPETITORS) {
        // "order" is the position; before a session starts ESPN leaves it out
        if (order >= 1 && order <= F1_TOP) {
          memcpy(session.top[order - 1], surname, F1_NAME_MAX);
        }
        if (id != 0 && id == driverId) {
          session.driverPos = order;
          memcpy(result.driverName, surname, F1_NAME_MAX);
        }
      } else if (depth == 2 && kind < F1_KINDS) {
        if (session.state == F1_PRE) {
          session.lap = 0;
          session.driverPos = 0;
        }
        result.session[kind] = session;
      }
    }

  private:
    F1Session session;     // competition being read
    uint8_t kind = F1_KINDS;
    uint32_t id = 0;       // competitor being read
    uint8_t order = 0;
    char surname[F1_NAME_MAX];
};

// scoreboard/{eventId} (base 0) or scoreboard (events[0], base 2): the competitors of the
// race, each with its id and full name. Not those of the first practice, where reserve
// drivers often stand in. ESPN lists the race's drivers before it is run, and writes the
// type of a session before its competitors (the drivers of a session whose type is not
// known yet are skipped).
class DriversListener : public PathListener {
  public:
    F1Client::DriverCallback callback = nullptr;
    void* context = nullptr;
    int8_t base = 0;
    uint8_t count = 0;

    DriversListener() : PathListener(KEY_NAMES) {}

  protected:
    void onValue(const char* text) override {
      if (!inSession()) return;
      int8_t d = depth - base;
      if (d == 3 && keyAt(base + 2) == K_TYPE && keyAt(base + 3) == K_ABBREVIATION) {
        race = kindOf(text) == F1_RACE;
        return;
      }
      if (!race || !inDriver()) return;
      uint8_t k = keyAt(base + 4);
      if (d == 4 && k == K_ID) {
        id = toU32(text);
      } else if (d == 5 && k == K_ATHLETE && keyAt(base + 5) == K_DISPLAY_NAME) {
        copyText(name, sizeof(name), text);
      }
    }
    void onStart() override {
      if (depth == base + 2 && inSession()) {
        race = false;
      } else if (depth == base + 4 && race && inDriver()) {
        id = 0;
        name[0] = 0;
      }
    }
    void onEnd() override {
      if (depth == base + 4 && race && inDriver()) {
        if (id != 0 && name[0]) {
          count++;
          if (callback) callback(id, name, context);
        }
      } else if (depth == base + 2 && race && inSession()) {
        done = true;  // every driver of the race was listed
      } else if (depth == base + 1 && inSession()) {
        done = true;  // the sessions ended without a race
      }
    }

  private:
    uint32_t id = 0;
    char name[DRIVER_LIST_NAME_MAX];
    bool race = false;  // the session being read is the race

    bool inEvent() const { return base == 0 || (keyAt(0) == K_EVENTS && indexAt(1) == 0); }
    // path[base + 1] is the list of sessions (competitions)
    bool inSession() const { return depth >= base + 1 && inEvent() && keyAt(base) == K_COMPETITIONS; }
    bool inDriver() const { return depth >= base + 4 && inSession() && keyAt(base + 2) == K_COMPETITORS; }
};

// ---------------------------------------------------------------- download

// GETs F1_BASE_URL + path into listener (espn::fetch).
static bool fetchJson(const String& path, PathListener& listener, uint32_t maxBytes, const char* what, String& error) {
  String url;
  url.reserve(sizeof(F1_BASE_URL) + path.length());
  url = F(F1_BASE_URL);
  url += path;
  return espn::fetch(url, listener, maxBytes, "f1", what, error);
}

bool F1Client::updateCalendar(uint32_t now) {
  CalendarListener* listener = new (std::nothrow) CalendarListener();
  if (!listener) {
    error = F("memory");
    return false;
  }
  listener->now = now;
  bool ok = fetchJson(F("scoreboard"), *listener, CALENDAR_MAX_BYTES, "calendar", error);
  if (ok && !listener->sawCalendar) {
    ok = false;
    error = F("no calendar");
  }
  if (ok) {
    gps = listener->count;
    for (uint8_t i = 0; i < gps; i++) {
      calendar[i] = listener->list[i];
      Serial.printf_P(PSTR("[f1] calendar: GP %u from %u to %u\n"), calendar[i].id, calendar[i].start, calendar[i].end);
    }
    if (gps == 0) {
      Serial.println(F("[f1] calendar: season over"));
    }
    calendarAt = now;
  }
  delete listener;
  return ok;
}

bool F1Client::updateWeekend(uint32_t eventId, uint32_t driverId, F1Weekend& out) {
  if (eventId == 0) {
    error = F("no GP");
    return false;
  }
  WeekendListener* listener = new (std::nothrow) WeekendListener();  // ~0.5 KB
  if (!listener) {
    error = F("memory");
    return false;
  }
  listener->driverId = driverId;
  String path;
  path.reserve(24);
  path = F("scoreboard/");
  path += eventId;
  bool ok = fetchJson(path, *listener, WEEKEND_MAX_BYTES, "weekend", error);
  F1Weekend& w = listener->result;
  if (ok && w.id != eventId) {
    ok = false;
    error = F("wrong GP");
    Serial.printf_P(PSTR("[f1] weekend: asked %u, got %u\n"), eventId, w.id);
  }
  if (ok && w.race().state == F1_ABSENT) {
    ok = false;
    error = F("no race");
  }
  if (ok) {
    out = w;
    Serial.printf_P(PSTR("[f1] weekend %u: %s (%u, %s)\n"), w.id, w.espnName, w.circuitId, w.city);
    for (int k = 0; k < F1_KINDS; k++) {
      const F1Session& s = w.session[k];
      if (s.state != F1_ABSENT) {
        Serial.printf_P(PSTR("[f1]   session %d at %u: state %u lap %u, %s %s %s, driver P%u\n"), k, s.start, s.state,
                        s.lap, s.top[0], s.top[1], s.top[2], s.driverPos);
      }
    }
  }
  delete listener;
  return ok;
}

bool F1Client::listDrivers(uint32_t eventId, DriverCallback onDriver, void* context) {
  DriversListener* listener = new (std::nothrow) DriversListener();
  if (!listener) {
    error = F("memory");
    return false;
  }
  listener->callback = onDriver;
  listener->context = context;
  String path = F("scoreboard");
  if (eventId != 0) {
    path += '/';
    path += eventId;
  } else {
    listener->base = 2;  // events[0]
  }
  bool ok = fetchJson(path, *listener, DRIVERS_MAX_BYTES, "drivers", error);
  if (ok && listener->count == 0) {
    ok = false;
    error = F("no drivers");
  }
  if (ok) {
    Serial.printf_P(PSTR("[f1] %u drivers\n"), listener->count);
  }
  delete listener;
  return ok;
}
