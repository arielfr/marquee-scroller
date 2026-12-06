#include "FootballClient.h"
#include <time.h>
#include <new>
#include "EspnJson.h"

using espn::copyText;
using espn::isTrue;
using espn::parseUtc;
using espn::PathListener;
using espn::toU32;
using espn::toU8;

#define FB_BASE_URL "http://site.api.espn.com/apis/site/v2/sports/soccer/"

// Most bytes read of each answer. The schedule is closed long before (after FB_MAX_FIXTURES
// matches, ~20 KB), a match is ~8-12 KB and a league's team list 24-44 KB.
static const uint32_t SCHEDULE_MAX_BYTES = 60000;
static const uint32_t MATCH_MAX_BYTES = 48000;
static const uint32_t TEAMS_MAX_BYTES = 80000;

static const uint8_t TEAM_LIST_NAME_MAX = 48;  // full names for the web page ("Brighton & Hove Albion")

// ---------------------------------------------------------------- small helpers

const FbTeam* FbMatch::team(uint32_t teamId) const {
  if (teamId == 0) return nullptr;
  if (home.id == teamId) return &home;
  if (away.id == teamId) return &away;
  return nullptr;
}

const FbTeam* FbMatch::rival(uint32_t teamId) const {
  if (teamId == 0) return nullptr;
  if (home.id == teamId) return &away;
  if (away.id == teamId) return &home;
  return nullptr;
}

// Phase from status.type.name; PHASE_UNKNOWN when the name is not known (decided by the state).
static const uint8_t PHASE_UNKNOWN = 0xFF;

static uint8_t phaseOfName(const char* name) {
  if (strncmp_P(name, PSTR("STATUS_"), 7) != 0) return PHASE_UNKNOWN;
  const char* n = name + 7;
  if (!strcmp_P(n, PSTR("SCHEDULED"))) return FB_SCHEDULED;
  if (!strcmp_P(n, PSTR("POSTPONED")) || !strcmp_P(n, PSTR("DELAYED")) || !strcmp_P(n, PSTR("CANCELED"))) return FB_POSTPONED;
  if (!strcmp_P(n, PSTR("FIRST_HALF"))) return FB_FIRST_HALF;
  if (!strcmp_P(n, PSTR("HALFTIME"))) return FB_HALFTIME;
  if (!strcmp_P(n, PSTR("SECOND_HALF"))) return FB_SECOND_HALF;
  if (!strcmp_P(n, PSTR("FULL_TIME")) || !strcmp_P(n, PSTR("FINAL"))) return FB_FINAL;
  if (!strcmp_P(n, PSTR("FINAL_AET"))) return FB_FINAL_AET;
  if (!strcmp_P(n, PSTR("FINAL_PEN"))) return FB_FINAL_PEN;
  if (!strcmp_P(n, PSTR("SUSPENDED")) || !strcmp_P(n, PSTR("ABANDONED"))) return FB_SUSPENDED;
  size_t len = strlen(n);
  if (!strcmp_P(n, PSTR("END_OF_REGULATION")) || !strcmp_P(n, PSTR("OVERTIME")) || !strcmp_P(n, PSTR("SHOOTOUT")) ||
      strstr_P(n, PSTR("EXTRA")) || (len > 3 && !strcmp_P(n + len - 3, PSTR("_ET")))) {
    return FB_EXTRA_TIME;  // END_OF_EXTRATIME, FIRST_HALF_EXTRA_TIME, HALFTIME_ET...
  }
  return PHASE_UNKNOWN;
}

// ---------------------------------------------------------------- JSON path

// The keys the parsers look at; any other key is K_OTHER. Same order as KEY_NAMES.
enum Key : uint8_t {
  K_OTHER, K_EVENTS, K_ID, K_DATE, K_LEAGUE, K_SLUG, K_SHORT_NAME, K_ABBREVIATION, K_NAME,
  K_COMPETITIONS, K_STATUS, K_TYPE, K_STATE, K_COMPLETED, K_SHORT_DETAIL, K_COMPETITORS,
  K_HOME_AWAY, K_WINNER, K_SHOOTOUT_SCORE, K_SCORE, K_VALUE, K_DISPLAY_VALUE, K_TEAM,
  K_SHORT_DISPLAY_NAME, K_DISPLAY_NAME, K_DETAILS, K_SCORING_PLAY, K_SHOOTOUT, K_PENALTY_KICK,
  K_OWN_GOAL, K_CLOCK, K_ATHLETES, K_SPORTS, K_LEAGUES, K_TEAMS
};
static const char KEY_NAMES[] PROGMEM =
  "events\0id\0date\0league\0slug\0shortName\0abbreviation\0name\0"
  "competitions\0status\0type\0state\0completed\0shortDetail\0competitors\0"
  "homeAway\0winner\0shootoutScore\0score\0value\0displayValue\0team\0"
  "shortDisplayName\0displayName\0details\0scoringPlay\0shootout\0penaltyKick\0"
  "ownGoal\0clock\0athletesInvolved\0sports\0leagues\0teams\0";

// One ESPN event (a match) whose object is path[base]; the same layout in the schedule
// (events[i]) and in the scoreboard of one match (the whole answer). In the schedule the
// score is an object {value, displayValue}, in the scoreboard a string: both are read.
class EventListener : public PathListener {
  public:
    EventListener() : PathListener(KEY_NAMES) {}

  protected:
    int8_t base = 0;
    FbMatch* match = nullptr;
    FbGoals* goals = nullptr;  // nullptr: the goals are not kept (the schedule)

    // Each subclass says when path[base] is one of its events.
    virtual bool inEvent() const = 0;

    void onValue(const char* text) override {
      if (!inEvent()) return;
      int8_t d = depth - base;
      uint8_t k0 = keyAt(base);
      if (d == 0) {
        if (k0 == K_ID) match->id = toU32(text);
        else if (k0 == K_DATE) match->kickoff = parseUtc(text);
      } else if (d == 1 && k0 == K_LEAGUE) {
        leagueValue(keyAt(base + 1), text);
      } else if (d == 2 && k0 == K_STATUS && keyAt(base + 1) == K_TYPE) {
        statusValue(keyAt(base + 2), text);
      } else if (d >= 4 && k0 == K_COMPETITIONS && indexAt(base + 1) == 0) {
        uint8_t k2 = keyAt(base + 2);
        if (d == 4 && k2 == K_STATUS && keyAt(base + 3) == K_TYPE) {
          statusValue(keyAt(base + 4), text);
        } else if (k2 == K_COMPETITORS) {
          competitorValue(d, text);
        } else if (k2 == K_DETAILS) {
          detailValue(d, text);
        }
      }
    }

    void onStart() override {
      if (!inEvent()) return;
      if (depth == base) {
        memset((void*)match, 0, sizeof(*match));  // every default of FbMatch is 0 (no temporary on the stack)
        if (goals) goals->count = 0;
        leaguePriority = 0;
        phaseName = PHASE_UNKNOWN;
        completed = false;
      } else if (depth == base + 4 && inCompetition(K_COMPETITORS)) {
        memset((void*)&side, 0, sizeof(side));
        homeAway = 0;
      } else if (depth == base + 4 && inCompetition(K_DETAILS)) {
        memset((void*)&goal, 0, sizeof(goal));
        scoring = shootout = false;
      }
    }

    void onEnd() override {
      if (!inEvent()) return;
      if (depth == base) {
        finishEvent();
      } else if (depth == base + 4 && inCompetition(K_COMPETITORS)) {
        // "homeAway" says which; the order of the array is the fallback (home first)
        bool home = homeAway ? homeAway == 'h' : indexAt(base + 3) == 0;
        (home ? match->home : match->away) = side;
      } else if (depth == base + 4 && inCompetition(K_DETAILS)) {
        // Shoot-out kicks are scoring plays too ("Penalty - Scored" at 120'): not goals.
        if (goals && scoring && !shootout && goals->count < FB_MAX_GOALS) {
          goals->list[goals->count++] = goal;
        }
      }
    }

  private:
    FbTeam side;        // competitor being read
    char homeAway = 0;  // 'h', 'a' or 0 while unknown
    FbGoal goal;        // detail being read
    bool scoring = false;
    bool shootout = false;
    uint8_t leaguePriority = 0;
    uint8_t phaseName = PHASE_UNKNOWN;
    bool completed = false;

    // path[base + 2] is competitions[0], reading its key "list" (competitors or details)
    bool inCompetition(uint8_t list) const {
      return keyAt(base) == K_COMPETITIONS && indexAt(base + 1) == 0 && keyAt(base + 2) == list;
    }

    // The short name of the competition: "Argentine LPF", "Premier League", "CONMEBOL Recopa"
    // (shortName; else abbreviation; else the full name, cut).
    void leagueValue(uint8_t k, const char* text) {
      if (k == K_SLUG) {
        copyText(match->league, sizeof(match->league), text);
        return;
      }
      uint8_t priority = k == K_SHORT_NAME ? 3 : k == K_ABBREVIATION ? 2 : k == K_NAME ? 1 : 0;
      if (priority > leaguePriority && *text) {
        leaguePriority = priority;
        copyText(match->leagueName, sizeof(match->leagueName), text);
      }
    }

    void statusValue(uint8_t k, const char* text) {
      if (k == K_NAME) {
        phaseName = phaseOfName(text);
      } else if (k == K_STATE) {
        match->state = !strcmp_P(text, PSTR("in")) ? FB_IN : !strcmp_P(text, PSTR("post")) ? FB_POST : FB_PRE;
      } else if (k == K_COMPLETED) {
        completed = isTrue(text);
      } else if (k == K_SHORT_DETAIL) {
        copyText(match->clock, sizeof(match->clock), text);
      }
    }

    // path[base + 4] is competitors[j]
    void competitorValue(int8_t d, const char* text) {
      int8_t c = base + 4;
      uint8_t k = keyAt(c);
      if (d == 4) {
        if (k == K_ID) side.id = toU32(text);
        else if (k == K_HOME_AWAY) homeAway = text[0];
        else if (k == K_WINNER) side.winner = isTrue(text);
        else if (k == K_SHOOTOUT_SCORE) side.shootout = toU8(text);
        else if (k == K_SCORE) side.score = toU8(text);  // scoreboard: "2"
      } else if (d == 5 && k == K_SCORE) {
        uint8_t k1 = keyAt(c + 1);
        if (k1 == K_VALUE || k1 == K_DISPLAY_VALUE) side.score = toU8(text);  // schedule: {value, displayValue}
      } else if (d == 5 && k == K_TEAM) {
        uint8_t k1 = keyAt(c + 1);
        if (k1 == K_ID) {
          if (side.id == 0) side.id = toU32(text);
        } else if (k1 == K_SHORT_DISPLAY_NAME) {
          copyText(side.name, sizeof(side.name), text);
        } else if (k1 == K_DISPLAY_NAME && side.name[0] == 0) {
          copyText(side.name, sizeof(side.name), text);  // only until shortDisplayName comes
        } else if (k1 == K_ABBREVIATION) {
          copyText(side.abbr, sizeof(side.abbr), text);
        }
      }
    }

    // path[base + 4] is details[k]
    void detailValue(int8_t d, const char* text) {
      int8_t t = base + 4;
      uint8_t k = keyAt(t);
      if (d == 4) {
        if (k == K_SCORING_PLAY) scoring = isTrue(text);
        else if (k == K_SHOOTOUT) shootout = isTrue(text);
        else if (k == K_PENALTY_KICK) goal.penalty = isTrue(text);
        else if (k == K_OWN_GOAL) goal.ownGoal = isTrue(text);
      } else if (d == 5 && k == K_CLOCK && keyAt(t + 1) == K_DISPLAY_VALUE) {
        copyText(goal.clock, sizeof(goal.clock), text);
      } else if (d == 5 && k == K_TEAM && keyAt(t + 1) == K_ID) {
        goal.teamId = toU32(text);
      } else if (d == 6 && k == K_ATHLETES && indexAt(t + 1) == 0 && keyAt(t + 2) == K_DISPLAY_NAME) {
        copyText(goal.scorer, sizeof(goal.scorer), text);
      }
    }

    void finishEvent() {
      if (phaseName != PHASE_UNKNOWN) {
        match->phase = (FbPhase)phaseName;
      } else if (match->state == FB_PRE) {
        match->phase = FB_SCHEDULED;
      } else if (match->state == FB_IN) {
        match->phase = FB_PLAYING;
      } else {
        match->phase = completed ? FB_FINAL : FB_SUSPENDED;
      }
      if (match->state == FB_PRE) {
        match->clock[0] = 0;  // before the match it is a date in US time ("12/6 - 8:00 PM EST")
      }
    }
};

// all/teams/{id}/schedule: { ..., "team": {...}, "events": [ event, event, ... ], ... }
class ScheduleListener : public EventListener {
  public:
    FbMatch list[FB_MAX_FIXTURES];
    uint8_t count = 0;

    ScheduleListener() {
      base = 2;
      match = &list[0];
    }

  protected:
    bool inEvent() const override {
      return depth >= 2 && keyAt(0) == K_EVENTS && indexAt(1) < FB_MAX_FIXTURES;
    }
    void onStart() override {
      if (depth == 2 && inEvent()) match = &list[indexAt(1)];
      EventListener::onStart();
    }
    void onEnd() override {
      EventListener::onEnd();
      if (depth == 2 && inEvent()) {
        count = indexAt(1) + 1;
        if (count >= FB_MAX_FIXTURES) done = true;
      } else if (depth == 1 && keyAt(0) == K_EVENTS) {
        done = true;  // fewer events than FB_MAX_FIXTURES
      }
    }
};

// all/scoreboard/{eventId}: the event object is the whole answer.
class MatchListener : public EventListener {
  public:
    FbMatch result;
    FbGoals resultGoals;

    MatchListener() {
      base = 0;
      match = &result;
      goals = &resultGoals;
    }

  protected:
    bool inEvent() const override { return depth >= 0; }
    void onEnd() override {
      EventListener::onEnd();
      if (depth == 0) done = true;
    }
};

// {league}/teams: { "sports": [ { "leagues": [ { "teams": [ { "team": {...} }, ... ] } ] } ] }
class TeamsListener : public PathListener {
  public:
    TeamsListener() : PathListener(KEY_NAMES) {}

    FootballClient::TeamCallback callback = nullptr;
    void* context = nullptr;
    uint16_t count = 0;

  protected:
    void onValue(const char* text) override {
      if (depth != 7 || !inTeam()) return;
      uint8_t k = keyAt(7);
      if (k == K_ID) id = toU32(text);
      else if (k == K_DISPLAY_NAME) copyText(name, sizeof(name), text);
    }
    void onStart() override {
      if (depth == 7 && inTeam()) {
        id = 0;
        name[0] = 0;
      }
    }
    void onEnd() override {
      if (depth == 7 && inTeam()) {
        if (id != 0) {
          count++;
          if (callback) callback(id, name, context);
        }
      } else if (depth == 5 && inTeams()) {
        done = true;  // the list of the first league ended
      }
    }

  private:
    uint32_t id = 0;
    char name[TEAM_LIST_NAME_MAX] = "";

    bool inTeams() const {
      return keyAt(0) == K_SPORTS && indexAt(1) == 0 && keyAt(2) == K_LEAGUES && indexAt(3) == 0 && keyAt(4) == K_TEAMS;
    }
    bool inTeam() const { return inTeams() && keyAt(6) == K_TEAM; }
};

// ---------------------------------------------------------------- download

// GETs FB_BASE_URL + path into listener (espn::fetch).
static bool fetchJson(const String& path, PathListener& listener, uint32_t maxBytes, const char* what, String& error) {
  String url;
  url.reserve(sizeof(FB_BASE_URL) + path.length());
  url = F(FB_BASE_URL);
  url += path;
  return espn::fetch(url, listener, maxBytes, "football", what, error);
}

// ---------------------------------------------------------------- requests

bool FootballClient::updateFixtures(uint32_t teamId) {
  if (teamId == 0) {
    error = F("no team");
    return false;
  }
  ScheduleListener* listener = new (std::nothrow) ScheduleListener();  // ~1.5 KB
  if (!listener) {
    error = F("memory");
    return false;
  }
  String path;
  path.reserve(48);
  path = F("all/teams/");
  path += teamId;
  path += F("/schedule?fixture=true");
  bool ok = fetchJson(path, *listener, SCHEDULE_MAX_BYTES, "schedule", error);
  if (ok) {
    fixtures = listener->count;
    for (uint8_t i = 0; i < fixtures; i++) {
      next[i] = listener->list[i];
    }
    fixturesAt = time(nullptr);
    for (uint8_t i = 0; i < fixtures; i++) {
      const FbMatch& m = next[i];
      Serial.printf_P(PSTR("[football] %u %s %s-%s %u-%u phase %u at %u\n"), m.id, m.league, m.home.abbr, m.away.abbr,
                      m.home.score, m.away.score, m.phase, m.kickoff);
    }
  }
  delete listener;
  return ok;
}

bool FootballClient::updateMatch(uint32_t eventId, FbMatch& out, FbGoals* goals) {
  if (eventId == 0) {
    error = F("no match");
    return false;
  }
  MatchListener* listener = new (std::nothrow) MatchListener();  // ~0.7 KB
  if (!listener) {
    error = F("memory");
    return false;
  }
  String path;
  path.reserve(32);
  path = F("all/scoreboard/");
  path += eventId;
  bool ok = fetchJson(path, *listener, MATCH_MAX_BYTES, "match", error);
  FbMatch& m = listener->result;
  if (ok && m.id != eventId) {
    ok = false;
    error = F("wrong match");
    Serial.printf_P(PSTR("[football] match: asked %u, got %u\n"), eventId, m.id);
  }
  if (ok) {
    // The scoreboard of one match does not say the league: keep what the schedule said.
    if (out.id == eventId && m.league[0] == 0) {
      memcpy(m.league, out.league, sizeof(m.league));
      memcpy(m.leagueName, out.leagueName, sizeof(m.leagueName));
    }
    out = m;
    if (goals) *goals = listener->resultGoals;
    Serial.printf_P(PSTR("[football] match %u: %s %u-%u %s, phase %u, %s, %u goals\n"), m.id, m.home.abbr, m.home.score,
                    m.away.score, m.away.abbr, m.phase, m.clock, listener->resultGoals.count);
  }
  delete listener;
  return ok;
}

// One of the slugs of FB_LEAGUES ("slug|name" lines): only those go into the URL.
static bool knownLeague(const char* slug) {
  const char* line = FB_LEAGUES;
  while (pgm_read_byte(line)) {
    const char* s = slug;
    const char* p = line;
    while (*s && (char)pgm_read_byte(p) == *s) {
      s++;
      p++;
    }
    if (*s == 0 && p != line && pgm_read_byte(p) == '|') return true;
    while (pgm_read_byte(line) && pgm_read_byte(line) != '\n') line++;  // next line
    if (pgm_read_byte(line)) line++;
  }
  return false;
}

bool FootballClient::listTeams(const String& league, TeamCallback onTeam, void* context) {
  if (!knownLeague(league.c_str())) {
    error = F("league");
    return false;
  }
  TeamsListener* listener = new (std::nothrow) TeamsListener();
  if (!listener) {
    error = F("memory");
    return false;
  }
  listener->callback = onTeam;
  listener->context = context;
  String path = league + F("/teams");
  bool ok = fetchJson(path, *listener, TEAMS_MAX_BYTES, "teams", error);
  if (ok && listener->count == 0) {
    ok = false;
    error = F("no teams");
  }
  if (ok) {
    Serial.printf_P(PSTR("[football] %s: %u teams\n"), league.c_str(), listener->count);
  }
  delete listener;
  return ok;
}
