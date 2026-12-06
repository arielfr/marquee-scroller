#pragma once
// Formula 1 race weekends, from ESPN's public site API (the same unofficial API as the
// football, EspnJson.h). Base URL: http://site.api.espn.com/apis/site/v2/sports/racing/f1/
//
//   scoreboard            the season's calendar (leagues[0].calendar: one entry per Grand
//                         Prix, with its dates and event id), then the current weekend. Only
//                         the calendar is read (~6 KB): the connection is closed after it.
//   scoreboard/{eventId}  one weekend (~40 KB, streamed): the GP and its sessions (FP1..3,
//                         sprint shootout "SS", sprint "SR", qualifying "Qual", race "Race"),
//                         each with its start, its state and the drivers in order. During the
//                         race status.period is the lap. ESPN gives no end time: a session
//                         ends when its state becomes "post".
//
// Between seasons the calendar is the last season's one, so there is no next GP until ESPN
// publishes the new calendar.
#include <Arduino.h>

#define F1_NAME_MAX 20   // bytes of a driver's surname ("Hülkenberg"), UTF-8
#define F1_GP_MAX 40     // ESPN's short name of the GP ("Etihad Airways Abu Dhabi GP")
#define F1_CITY_MAX 24   // city of the circuit ("Abu Dhabi")
#define F1_TOP 3         // drivers kept of each session: the podium
#define F1_CAL_KEEP 2    // calendar entries kept: this weekend (or the last one) and the next

// The sessions followed, in the order they are driven.
enum F1Kind : uint8_t { F1_SPRINT_QUALI, F1_SPRINT, F1_QUALI, F1_RACE, F1_KINDS };

// F1_ABSENT: the weekend has no such session (no sprint)
enum F1State : uint8_t { F1_ABSENT, F1_PRE, F1_IN, F1_POST };

struct F1Session {
  uint32_t start = 0;       // UTC epoch
  F1State state = F1_ABSENT;
  bool completed = false;   // post and completed (not cancelled)
  uint8_t lap = 0;          // ESPN status.period: the lap during the race (0 = not said)
  uint8_t driverPos = 0;    // position of the followed driver (0 = not classified / unknown)
  char top[F1_TOP][F1_NAME_MAX];  // surnames of P1..P3 ("" = unknown)
};

struct F1Weekend {
  uint32_t id = 0;            // ESPN event id; 0 = none
  uint16_t circuitId = 0;     // ESPN circuit id (744 = Yas Marina)
  char espnName[F1_GP_MAX];   // "Etihad Airways Abu Dhabi GP"
  char city[F1_CITY_MAX];     // "Abu Dhabi"
  char driverName[F1_NAME_MAX];  // surname of the followed driver, as ESPN writes it
  F1Session session[F1_KINDS];

  const F1Session& race() const { return session[F1_RACE]; }
};

// A Grand Prix of the calendar. ESPN's dates there are not the times of the sessions
// (they run ~3 h late): only good to tell which weekend comes next.
struct F1CalendarGp {
  uint32_t id = 0;
  uint32_t start = 0;  // UTC epoch
  uint32_t end = 0;
};

class F1Client {
  public:
    // The calendar: keeps the first F1_CAL_KEEP Grands Prix whose end is less than a day
    // before now (the weekend that just ended stays until its race day is over). Blocks
    // ~0.5 s. On failure the previous ones are kept and false is returned.
    bool updateCalendar(uint32_t now);
    uint8_t calendarCount() const { return gps; }
    const F1CalendarGp& calendarGp(int i) const { return calendar[i]; }
    uint32_t calendarUpdated() const { return calendarAt; }  // UTC epoch of the last good download

    // One weekend, written into out (left as it was on failure). driverId: the driver whose
    // position is kept (0 = none). Blocks ~1-2 s.
    bool updateWeekend(uint32_t eventId, uint32_t driverId, F1Weekend& out);

    // The drivers of a weekend (eventId 0 = the current one), for the web page: onDriver is
    // called for each one while the answer is read (full name: "Franco Colapinto"); nothing
    // is kept. false when it failed.
    typedef void (*DriverCallback)(uint32_t id, const char* name, void* context);
    bool listDrivers(uint32_t eventId, DriverCallback onDriver, void* context);

    const String& getError() const { return error; }  // "" after a good request

  private:
    F1CalendarGp calendar[F1_CAL_KEEP];
    uint8_t gps = 0;
    uint32_t calendarAt = 0;
    String error;
};
