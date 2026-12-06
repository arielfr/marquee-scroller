#pragma once
// The matches of one football (soccer) team, from ESPN's public site API.
//
// The API is not official (no key, no documentation) but it is the one ESPN's own web site
// uses and it answers over plain HTTP, so no TLS memory is needed. Three requests:
//
//   all/teams/{id}/schedule?fixture=true   next matches of the team in every competition,
//                                          sorted by date, the one being played first.
//                                          ~250 KB in all (~9 KB per match): it is read a
//                                          few bytes at a time and the connection is closed
//                                          after the first FB_MAX_FIXTURES matches.
//   all/scoreboard/{eventId}               one match: state, clock, score, goals (~8 KB).
//                                          Still answers after the match ended (a finished
//                                          match drops out of the schedule).
//   {league}/teams                         the teams of a league, for the web page picker
//                                          (25-45 KB, streamed, nothing kept).
//
// Base URL: http://site.api.espn.com/apis/site/v2/sports/soccer/
// ESPN rejects ranges of dates ("dates=A-B", since September 2026) and may refuse clients
// that pretend to be a browser: the User-Agent is "marquee-scroller".
#include <Arduino.h>

#define FB_MAX_FIXTURES 2   // next matches kept
#define FB_NAME_MAX 28      // bytes kept of a team or player name (UTF-8, cut on a character)
#define FB_ABBR_MAX 6       // "CABJ"
#define FB_LEAGUE_MAX 24    // league slug: "arg.1", "conmebol.libertadores"
#define FB_LEAGUE_NAME_MAX 40  // league name: "Argentine Liga Profesional de Fútbol"
#define FB_MAX_GOALS 12     // goals kept of a match

// Leagues of the team picker of the web page: "slug|name" per line (PROGMEM).
static const char FB_LEAGUES[] PROGMEM =
  "arg.1|Argentina - Liga Profesional\n"
  "arg.2|Argentina - Primera Nacional\n"
  "esp.1|España - LALIGA\n"
  "esp.2|España - LALIGA 2\n"
  "eng.1|Inglaterra - Premier League\n"
  "eng.2|Inglaterra - Championship\n";

// Where a match is (ESPN status.type.state)
enum FbState : uint8_t { FB_PRE, FB_IN, FB_POST };

// What the match is doing (ESPN status.type.name). Names that are not listed fall back on the
// state: pre -> FB_SCHEDULED, in -> FB_PLAYING, post + completed -> FB_FINAL,
// post + not completed -> FB_SUSPENDED.
enum FbPhase : uint8_t {
  FB_SCHEDULED,    // STATUS_SCHEDULED
  FB_POSTPONED,    // STATUS_POSTPONED, STATUS_DELAYED, STATUS_CANCELED
  FB_FIRST_HALF,   // STATUS_FIRST_HALF
  FB_HALFTIME,     // STATUS_HALFTIME
  FB_SECOND_HALF,  // STATUS_SECOND_HALF
  FB_EXTRA_TIME,   // STATUS_END_OF_REGULATION, STATUS_OVERTIME, STATUS_*EXTRA_TIME*, STATUS_SHOOTOUT...
  FB_PLAYING,      // any other "in"
  FB_FINAL,        // STATUS_FULL_TIME, STATUS_FINAL
  FB_FINAL_AET,    // STATUS_FINAL_AET: won in extra time
  FB_FINAL_PEN,    // STATUS_FINAL_PEN: decided on penalties (shootout scores below)
  FB_SUSPENDED,    // STATUS_SUSPENDED, STATUS_ABANDONED, or post and not completed
};

struct FbTeam {
  uint32_t id = 0;
  char name[FB_NAME_MAX] = "";   // shortDisplayName: "Boca Juniors", "Man United"
  char abbr[FB_ABBR_MAX] = "";   // abbreviation: "CABJ"
  uint8_t score = 0;
  uint8_t shootout = 0;          // penalties scored in the shootout (FB_FINAL_PEN)
  bool winner = false;           // ESPN's "winner" (penalties included)
};

struct FbGoal {
  uint32_t teamId = 0;           // team that gets the goal (also for own goals)
  char clock[8] = "";            // "23'", "90'+4'"
  char scorer[FB_NAME_MAX] = ""; // "Miguel Merentiel" ("" when ESPN does not say)
  bool penalty = false;
  bool ownGoal = false;
};

// The goals of a match, in the order they were scored. Only the followed match has them
// (updateMatch()), and only while it is being played: apart from FbMatch so the next matches
// do not keep room for them (~0.5 KB each: the RAM the news download needs).
struct FbGoals {
  uint8_t count = 0;
  FbGoal list[FB_MAX_GOALS];
};

struct FbMatch {
  uint32_t id = 0;               // ESPN event id; 0 = empty
  uint32_t kickoff = 0;          // UTC epoch
  char league[FB_LEAGUE_MAX] = "";          // slug: "arg.1"
  char leagueName[FB_LEAGUE_NAME_MAX] = ""; // short name of the competition when ESPN gives one
  FbState state = FB_PRE;
  FbPhase phase = FB_SCHEDULED;
  char clock[10] = "";           // "67'", "45'+2'", "HT", "FT" (ESPN shortDetail while in play)
  FbTeam home;
  FbTeam away;

  // The team with this id in the match (nullptr when it does not play it) and its rival.
  const FbTeam* team(uint32_t teamId) const;
  const FbTeam* rival(uint32_t teamId) const;
  bool finished() const { return phase == FB_FINAL || phase == FB_FINAL_AET || phase == FB_FINAL_PEN; }
};

class FootballClient {
  public:
    // Next matches of the team in any competition (the one being played first). Blocks for
    // ~0.5-2 s. On failure the previous list is kept and false is returned.
    bool updateFixtures(uint32_t teamId);
    uint8_t fixtureCount() const { return fixtures; }
    const FbMatch& fixture(int i) const { return next[i]; }
    uint32_t fixturesUpdated() const { return fixturesAt; }  // UTC epoch of the last good download

    // One match by its event id: state, clock and score written into out, its goals into
    // goals (nullptr: not kept). Both are left as they were on failure. Blocks for ~0.3 s.
    bool updateMatch(uint32_t eventId, FbMatch& out, FbGoals* goals);

    // Teams of a league ("arg.1"), in ESPN's (alphabetical) order, for the web page: onTeam is
    // called for each one while the list is read; nothing is kept. false when it failed.
    typedef void (*TeamCallback)(uint32_t id, const char* name, void* context);
    bool listTeams(const String& league, TeamCallback onTeam, void* context);

    const String& getError() const { return error; }  // "" after a good request

  private:
    FbMatch next[FB_MAX_FIXTURES];
    uint8_t fixtures = 0;
    uint32_t fixturesAt = 0;
    String error;
};
