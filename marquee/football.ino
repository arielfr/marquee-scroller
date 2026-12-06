/**********************************************
  Football: the matches of one team (ESPN, see FootballClient.h) on the display.

  - Fixtures (the team's next matches in every competition) are downloaded once the clock
    is set, when the settings change, every 3 hours and right after the followed match ends.
  - The next match is followed: from 5 minutes before kick-off its state is asked every
    60 s until it is over (given up 4 hours after kick-off). Each answer is compared with
    the previous one, kept in RAM: kick-off, goals, half time, final and suspension are
    announced (each behind its switch, only while the display is on). The first answer after
    a start-up or a team change is only the starting point: nothing old is announced.
    When several things happened between two answers only the latest state is announced,
    except goals: each new one, in order.
  - An announcement is a beep (two notes, unlike the alerts' one), an animation (the team's
    goals, the team's victory) and a text. They wait in a small queue for the text that is
    scrolling to end, so nothing is cut.
  - The scrolling text gets the live score, today's result (until midnight) and the next
    match when it is today or tomorrow.
  - Only the event id and kick-off of the followed match are saved (/fb.txt, once per
    match), so after a restart today's result is asked again (without announcing it).
  Requests happen one per pass of loop(), never while a text scrolls or an animation runs,
  never in the same pass as the weather download, and at least 5 s apart.
***********************************************/

#define FB_FILE "/fb.txt"
const uint32_t FB_FIXTURES_EVERY_S = 3 * 3600UL;  // fixtures again after a good download
const uint32_t FB_FIXTURES_RETRY_S = 15 * 60UL;   // ... and after a failed one
const uint32_t FB_POLL_EVERY_S = 60;              // state of the followed match while it may be played
const uint32_t FB_EARLY_S = 5 * 60UL;             // polling starts this long before kick-off
const uint32_t FB_GIVE_UP_S = 4 * 3600UL;         // still not over this long after kick-off: stop
const uint32_t FB_LIVE_STALE_S = 10 * 60UL;       // a live score older than this is not shown
const uint32_t FB_RESTORE_MAX_S = 30 * 3600UL;    // a saved match older than this is not asked again
const uint32_t FB_GUESS_LENGTH_S = 2 * 3600UL;    // end of a match nobody saw ending: kick-off + 2 h
const unsigned long FB_GAP_MS = 5000;             // at least this long between two requests

// What plays before the text of an announcement
const uint8_t FB_ANIM_NONE = 0, FB_ANIM_GOAL = 1, FB_ANIM_VICTORY = 2;
#define FB_QUEUE 3  // announcements waiting for the end of a scroll (the oldest is dropped)

FootballClient footballClient;

// The match followed: copied from the fixtures, then overwritten by every updateMatch().
// It is the only FbMatch outside the client (~0.2 KB). Its goals are in fbGoals (~0.5 KB),
// which only exists from the first question about the match until it is over: the rest of
// the time that RAM is free for the news download.
FbMatch fbMatch;
FbGoals* fbGoals = nullptr;
boolean fbBaseline = false;  // fbMatch holds the last state seen: the next answer is compared with it
boolean fbDone = false;      // no more polls for fbMatch: ended, suspended, postponed or given up
uint32_t fbLastPoll = 0;     // UTC epoch of the last good answer about fbMatch (0 = never asked)
uint32_t fbNextPoll = 0;     // UTC epoch of the next question about fbMatch
uint32_t fbFixturesDue = 0;  // UTC epoch of the next download of the fixtures (0 = right away)
uint32_t fbTeam = 0;         // team all the above belongs to
uint32_t fbSavedId = 0;      // event id written in /fb.txt
boolean fbRestoreDone = false;
unsigned long fbLastRequestMs = 0;
boolean fbRequested = false;

// Result of the last match that ended, for the rest of that day. Kept apart from fbMatch,
// which moves on to the next match.
struct FbResult {
  uint32_t id = 0;
  uint32_t endedAt = 0;      // UTC epoch (seen ending, or guessed after a restart)
  uint8_t phase = FB_FINAL;  // FB_FINAL, FB_FINAL_AET, FB_FINAL_PEN or FB_SUSPENDED
  boolean teamHome = true;   // the followed team played at home
  uint8_t homeScore = 0, awayScore = 0, homePens = 0, awayPens = 0;
  char home[FB_NAME_MAX] = "";
  char away[FB_NAME_MAX] = "";
};
FbResult fbResult;

// Announcements waiting for the scroll to end (two arrays: no struct in function signatures)
uint8_t fbQueueAnim[FB_QUEUE];
String fbQueueText[FB_QUEUE];
uint8_t fbQueueCount = 0;
int8_t fbTry = -1;  // "Try" button of the web page (0..4), played as soon as possible

//************************************************************
// Texts
//************************************************************

// "Boca Juniors 1-0 Rosario Central": the home team first.
String fbScore(const char* home, uint8_t homeScore, uint8_t awayScore, const char* away) {
  String s;
  s.reserve(strlen(home) + strlen(away) + 10);
  s += home;
  s += ' ';
  s += homeScore;
  s += '-';
  s += awayScore;
  s += ' ';
  s += away;
  return s;
}

String fbMatchScore(const FbMatch& m) {
  return fbScore(m.home.name, m.home.score, m.away.score, m.away.name);
}

// "Rosario Central vs Boca Juniors"
String fbVersus(const FbMatch& m) {
  String s = m.home.name;
  s += TF(D_FB_VS);
  s += m.away.name;
  return s;
}

// "2-1"
String fbPair(uint8_t a, uint8_t b) {
  String s;
  s += a;
  s += '-';
  s += b;
  return s;
}

// Fills {1}, {2}, {3} of a display text.
String fbFill3(TextId id, const String& one, const String& two, const String& three) {
  String text = TF(id);
  text.replace(F("{1}"), one);
  text.replace(F("{2}"), two);
  text.replace(F("{3}"), three);
  return text;
}

// " (alargue)", " (penales 4-2)" or "" after the score of a final.
String fbFinalSuffix(uint8_t phase, uint8_t homePens, uint8_t awayPens) {
  if (phase == FB_FINAL_AET) {
    return TF(D_FB_AET);
  }
  if (phase == FB_FINAL_PEN) {
    return fillText(D_FB_PENS, fbPair(homePens, awayPens));
  }
  return "";
}

// "Boca Juniors ganó 2-1 a Rosario Central (alargue)", "Vélez empató 1-1 con Independiente y
// perdió 1-3 por penales", "Partido suspendido: Boca Juniors 1-0 Rosario Central".
String fbResultText() {
  const FbResult& r = fbResult;
  if (r.phase == FB_SUSPENDED) {
    return fillText(D_FB_SUSPENDED, fbScore(r.home, r.homeScore, r.awayScore, r.away));
  }
  const char* team = r.teamHome ? r.home : r.away;
  const char* rival = r.teamHome ? r.away : r.home;
  uint8_t ts = r.teamHome ? r.homeScore : r.awayScore;
  uint8_t rs = r.teamHome ? r.awayScore : r.homeScore;
  TextId id = ts > rs ? D_FB_WON : ts < rs ? D_FB_LOST : D_FB_DREW;
  String text = fbFill3(id, team, fbPair(ts, rs), rival);
  if (r.phase == FB_FINAL_AET) {
    text += TF(D_FB_AET);
  } else if (r.phase == FB_FINAL_PEN) {
    uint8_t tp = r.teamHome ? r.homePens : r.awayPens;
    uint8_t rp = r.teamHome ? r.awayPens : r.homePens;
    text += fillText(tp > rp ? D_FB_PENS_WON : D_FB_PENS_LOST, fbPair(tp, rp));
  }
  return text;
}

// Local calendar day of a UTC epoch, as a number that is the same for the whole day.
uint32_t fbDayKey(uint32_t utc) {
  time_t t = utc;
  struct tm local;
  localtime_r(&t, &local);
  return (local.tm_year + 1900) * 1000UL + local.tm_yday;
}

// "7/12"
String fbDayMonth(int first, int second) {
  String s;
  s += first;
  s += '/';
  s += second;
  return s;
}

// "Domingo 7/12 22:00" / "Sunday 12/7 10 PM" (web page)
String fbDateText(uint32_t utc) {
  time_t t = utc;
  struct tm local;
  localtime_r(&t, &local);
  String s = TF(dayId(local.tm_wday + 1));
  s += ' ';
  if (uiLang == LANG_EN) {
    s += fbDayMonth(local.tm_mon + 1, local.tm_mday);
  } else {
    s += fbDayMonth(local.tm_mday, local.tm_mon + 1);
  }
  s += ' ';
  s += timeOfDay(utc);
  return s;
}

//************************************************************
// State
//************************************************************

// The live score can be shown: the match is being played and the last answer is recent.
boolean fbLive(uint32_t now) {
  return fbMatch.id != 0 && fbMatch.state == FB_IN && !fbDone && fbLastPoll != 0 && now - fbLastPoll < FB_LIVE_STALE_S;
}

boolean fbResultToday(uint32_t now) {
  return fbResult.id != 0 && fbDayKey(fbResult.endedAt) == fbDayKey(now);
}

// The next match to tell about (nullptr = none): the first fixture of the team that has not
// started, or was postponed. The followed match's own data is newer than the fixture's.
const FbMatch* fbNextMatch() {
  for (int i = 0; i < footballClient.fixtureCount(); i++) {
    const FbMatch* f = &footballClient.fixture(i);
    if (f->team(FOOTBALL_TEAM_ID) == nullptr) {
      continue;  // fixtures of the team chosen before
    }
    if (f->id == fbMatch.id && fbLastPoll != 0) {
      f = &fbMatch;
    }
    if (f->state == FB_PRE || f->phase == FB_POSTPONED) {
      return f;
    }
  }
  return nullptr;
}

void fbClearQueue() {
  for (int i = 0; i < FB_QUEUE; i++) {
    fbQueueText[i] = String();
  }
  fbQueueCount = 0;
}

// Goals kept of the followed match (0 when there is no room for them yet).
uint8_t fbGoalCount() {
  return fbGoals ? fbGoals->count : 0;
}

// Room for the goals, made when the match is asked about (nullptr when there is no memory:
// the goals are then announced without names).
FbGoals* fbNeedGoals() {
  if (fbGoals == nullptr) {
    fbGoals = new (std::nothrow) FbGoals();
  }
  return fbGoals;
}

void fbFreeGoals() {
  delete fbGoals;
  fbGoals = nullptr;
}

// Forgets everything about the team followed before (another one was chosen).
void fbForget() {
  fbMatch.id = 0;
  fbFreeGoals();
  fbBaseline = false;
  fbDone = false;
  fbLastPoll = 0;
  fbNextPoll = 0;
  fbFixturesDue = 0;
  fbResult.id = 0;
  fbClearQueue();
  fbTeam = FOOTBALL_TEAM_ID;
}

// Keeps the result of fbMatch (ended or suspended) for the rest of the day.
void fbKeepResult(uint32_t endedAt) {
  const FbMatch& m = fbMatch;
  fbResult.id = m.id;
  fbResult.endedAt = endedAt;
  fbResult.phase = m.phase;
  fbResult.teamHome = m.home.id == FOOTBALL_TEAM_ID;
  fbResult.homeScore = m.home.score;
  fbResult.awayScore = m.away.score;
  fbResult.homePens = m.home.shootout;
  fbResult.awayPens = m.away.shootout;
  memcpy(fbResult.home, m.home.name, sizeof(fbResult.home));
  memcpy(fbResult.away, m.away.name, sizeof(fbResult.away));
}

// After an answer: is fbMatch over? (seen = it was being followed, so it ended just now)
void fbCheckEnd(uint32_t now, boolean seen) {
  const FbMatch& m = fbMatch;
  if (m.finished() || m.phase == FB_SUSPENDED) {
    uint32_t endedAt = now;
    if (!seen && m.kickoff + FB_GUESS_LENGTH_S < now) {
      endedAt = m.kickoff + FB_GUESS_LENGTH_S;
    }
    fbKeepResult(endedAt);
    fbDone = true;
    fbFreeGoals();
    fbFixturesDue = now;  // the next match
    Serial.printf_P(PSTR("[football] match %u over (phase %u)\n"), m.id, m.phase);
  } else if (m.phase == FB_POSTPONED) {
    fbDone = true;
    fbFreeGoals();
    fbFixturesDue = now;
    Serial.printf_P(PSTR("[football] match %u postponed\n"), m.id);
  }
}

//************************************************************
// Announcements
//************************************************************

void fbEnqueue(uint8_t anim, const String& text) {
  if (!displayOn) {
    return;  // night: followed quietly
  }
  if (fbQueueCount == FB_QUEUE) {  // full: the oldest goes
    for (int i = 1; i < FB_QUEUE; i++) {
      fbQueueAnim[i - 1] = fbQueueAnim[i];
      fbQueueText[i - 1] = fbQueueText[i];
    }
    fbQueueCount--;
  }
  fbQueueAnim[fbQueueCount] = anim;
  fbQueueText[fbQueueCount] = text;
  fbQueueCount++;
  Serial.print(F("[football] announce: "));
  Serial.println(text);
}

// "¡Gol de Boca Juniors! Merentiel 23' (penal) - Boca Juniors 1-0 Rosario Central"
void fbQueueGoal(uint32_t teamId, const char* clock, const char* scorer, boolean penalty, boolean ownGoal,
                 uint8_t homeScore, uint8_t awayScore) {
  const FbMatch& m = fbMatch;
  boolean ours = teamId == FOOTBALL_TEAM_ID;
  String text = fillText(ours ? D_FB_GOAL : D_FB_GOAL_RIVAL, teamId == m.home.id ? m.home.name : m.away.name);
  if (scorer[0]) {
    text += ' ';
    text += scorer;
  }
  if (clock[0]) {
    text += ' ';
    text += clock;
  }
  if (penalty) {
    text += TF(D_FB_PENALTY);
  }
  if (ownGoal) {
    text += TF(D_FB_OWN_GOAL);
  }
  text += F(" - ");
  text += fbScore(m.home.name, homeScore, awayScore, m.away.name);
  fbEnqueue(ours ? FB_ANIM_GOAL : FB_ANIM_NONE, text);
}

// The goals scored since the previous answer, in order. The score says how many there are;
// the list of goals (which may come a little later than the score) says who and when.
void fbAnnounceGoals(uint8_t prevHome, uint8_t prevAway) {
  const FbMatch& m = fbMatch;
  int before = prevHome + prevAway;
  int total = m.home.score + m.away.score;
  if (total <= before) {
    return;  // nothing new (or a goal was cancelled)
  }
  // Goals of each side in the list
  const uint8_t goalCount = fbGoalCount();
  uint8_t listedHome = 0, listedAway = 0;
  for (int i = 0; i < goalCount; i++) {
    if (fbGoals->list[i].teamId == m.home.id) listedHome++;
    else if (fbGoals->list[i].teamId == m.away.id) listedAway++;
  }
  boolean complete = listedHome == m.home.score && listedAway == m.away.score && goalCount == total;
  uint8_t h = 0, a = 0;  // running score along the list
  for (int i = 0; i < goalCount && i < total; i++) {
    const FbGoal& g = fbGoals->list[i];
    if (g.teamId == m.home.id) h++;
    else if (g.teamId == m.away.id) a++;
    if (i >= before) {
      fbQueueGoal(g.teamId, g.clock, g.scorer, g.penalty, g.ownGoal, complete ? h : m.home.score,
                  complete ? a : m.away.score);
    }
  }
  // Goals in the score but not (yet) in the list: by side, without names
  int unlisted = total - max(before, (int)goalCount);
  int extraHome = m.home.score > listedHome ? m.home.score - listedHome : 0;
  for (int i = 0; i < unlisted; i++) {
    boolean home = i < extraHome;
    fbQueueGoal(home ? m.home.id : m.away.id, "", "", false, false, m.home.score, m.away.score);
  }
}

// Compares the new answer (fbMatch) with the previous state and queues what changed.
void fbAnnounceChanges(uint8_t prevPhase, uint8_t prevHome, uint8_t prevAway) {
  const FbMatch& m = fbMatch;
  const uint8_t p = m.phase;
  boolean wasPre = prevPhase == FB_SCHEDULED || prevPhase == FB_POSTPONED;
  boolean wasOver = prevPhase == FB_FINAL || prevPhase == FB_FINAL_AET || prevPhase == FB_FINAL_PEN || prevPhase == FB_SUSPENDED;
  if (wasOver) {
    return;
  }
  if (FOOTBALL_KICKOFF && wasPre && (p == FB_FIRST_HALF || p == FB_PLAYING)) {
    fbEnqueue(FB_ANIM_NONE, fillText(D_FB_KICKOFF, fbScore(m.home.name, 0, 0, m.away.name)));
  }
  if (FOOTBALL_GOALS) {
    fbAnnounceGoals(prevHome, prevAway);
  }
  if (FOOTBALL_HALFTIME && p == FB_HALFTIME && prevPhase != FB_HALFTIME) {
    fbEnqueue(FB_ANIM_NONE, fillText(D_FB_HALFTIME, fbMatchScore(m)));
  }
  if (FOOTBALL_FINAL && m.finished()) {
    const FbTeam* team = m.team(FOOTBALL_TEAM_ID);
    const FbTeam* rival = m.rival(FOOTBALL_TEAM_ID);
    boolean won = team && rival &&
                  (team->score > rival->score ||
                   (team->score == rival->score && p == FB_FINAL_PEN && team->shootout > rival->shootout));
    String text = fillText(D_FB_FINAL, fbMatchScore(m));
    text += fbFinalSuffix(p, m.home.shootout, m.away.shootout);
    fbEnqueue(won ? FB_ANIM_VICTORY : FB_ANIM_NONE, text);
  }
  if (FOOTBALL_FINAL && p == FB_SUSPENDED) {
    fbEnqueue(FB_ANIM_NONE, fillText(D_FB_SUSPENDED, fbMatchScore(m)));
  }
}

// Two short rising notes: not the single note of the forecast alerts.
void fbBeep() {
  tone(BUZZER_PIN, 1568, 70);  // G6
  serviceWait(110);
  tone(BUZZER_PIN, 2349, 120);  // D7
}

void fbShow(uint8_t anim, const String& text) {
  if (FOOTBALL_BEEP) {
    fbBeep();
  }
  if (anim == FB_ANIM_GOAL) {
    playFootballGoal();
  } else if (anim == FB_ANIM_VICTORY) {
    playFootballVictory();
  }
  startScroll(String(F(" ")) + iconText(ICON_BALL) + text + F("  "));
}

// Made-up announcement with the chosen team against "Rival" (web page "Try" buttons).
void fbPlayTry(int which) {
  String team = FOOTBALL_TEAM_NAME != "" ? FOOTBALL_TEAM_NAME : String(F("Boca Juniors"));
  String rival = TF(D_FB_RIVAL);
  switch (which) {
    case 0:
      fbShow(FB_ANIM_NONE, fillText(D_FB_KICKOFF, fbScore(team.c_str(), 0, 0, rival.c_str())));
      break;
    case 1:
      fbShow(FB_ANIM_NONE, fillText(D_FB_HALFTIME, fbScore(team.c_str(), 1, 0, rival.c_str())));
      break;
    case 2: {
      String text = fillText(D_FB_GOAL, team);
      text += F(" 23' - ");
      text += fbScore(team.c_str(), 1, 0, rival.c_str());
      fbShow(FB_ANIM_GOAL, text);
      break;
    }
    case 3:
      fbShow(FB_ANIM_VICTORY, fillText(D_FB_FINAL, fbScore(team.c_str(), 2, 1, rival.c_str())));
      break;
    default: {
      uint32_t at = (time(nullptr) / 3600 + 1) * 3600;  // the next o'clock
      String text = fillText(D_FB_TODAY_AT, timeOfDay(at));
      text += team;
      text += TF(D_FB_VS);
      text += rival;
      fbShow(FB_ANIM_NONE, text);
    }
  }
}

// Called by loop(): plays a "Try" right away (cutting the text, but not the "good night"),
// or the oldest waiting announcement once no text is scrolling. True when it did.
boolean runPendingFootball() {
  if (fbTry >= 0) {
    if (scrolling && offAfterScroll) {
      return false;  // the display is turning off: after that, nothing is shown
    }
    int which = fbTry;
    fbTry = -1;
    if (!displayOn) {
      return false;
    }
    scrolling = false;
    fbPlayTry(which);
    return true;
  }
  if (fbQueueCount == 0 || scrolling) {
    return false;
  }
  if (!displayOn || !FOOTBALL_ENABLED) {
    fbClearQueue();
    return false;
  }
  uint8_t anim = fbQueueAnim[0];
  String text = fbQueueText[0];
  for (int i = 1; i < fbQueueCount; i++) {
    fbQueueAnim[i - 1] = fbQueueAnim[i];
    fbQueueText[i - 1] = fbQueueText[i];
  }
  fbQueueCount--;
  fbQueueText[fbQueueCount] = String();
  fbShow(anim, text);
  return true;
}

void requestFootballTry(int which) {
  fbTry = constrain(which, 0, 4);
}

//************************************************************
// Requests
//************************************************************

void fbStamp() {
  fbLastRequestMs = millis();
  fbRequested = true;
}

// Saves the followed match (/fb.txt) the first time it is asked about.
void fbSaveMatch() {
  if (fbMatch.id == fbSavedId) {
    return;
  }
  File f = LittleFS.open(FB_FILE, "w");
  if (!f) {
    return;
  }
  f.print(fbMatch.id);
  f.print(' ');
  f.println(fbMatch.kickoff);
  f.close();
  fbSavedId = fbMatch.id;
}

// After a restart: asks again about the match saved in /fb.txt if it may have been played
// today, so its result (or its live score) is back. Nothing is announced. True when a
// request was made.
boolean fbRestore(uint32_t now) {
  File f = LittleFS.open(FB_FILE, "r");
  if (!f) {
    return false;
  }
  String line = f.readStringUntil('\n');
  f.close();
  char* rest = nullptr;
  uint32_t id = strtoul(line.c_str(), &rest, 10);
  uint32_t kickoff = strtoul(rest, nullptr, 10);
  fbSavedId = id;
  if (id == 0 || kickoff > now || now - kickoff > FB_RESTORE_MAX_S) {
    return false;
  }
  fbMatch.id = 0;  // (so the empty league is not kept from anything)
  fbMatch.league[0] = 0;
  fbMatch.leagueName[0] = 0;
  fbStamp();
  if (!footballClient.updateMatch(id, fbMatch, fbNeedGoals())) {
    fbMatch.id = 0;
    return true;
  }
  if (fbMatch.team(FOOTBALL_TEAM_ID) == nullptr) {
    fbMatch.id = 0;  // a match of the team chosen before
    return true;
  }
  Serial.printf_P(PSTR("[football] restored match %u\n"), id);
  fbLastPoll = now;
  fbNextPoll = now + FB_POLL_EVERY_S;
  fbBaseline = true;
  fbDone = false;
  fbCheckEnd(now, false);
  return true;
}

// A fixture can be the starting point of the comparisons only when it has not started and its
// kick-off time has not come: then a kick-off seen by the first poll is really new. Otherwise
// (a restart or a team change during the match, or a schedule that is a bit late) the first
// answer is the starting point and nothing is announced from it.
boolean fbFixtureIsStart(const FbMatch& f, uint32_t now) {
  return f.state == FB_PRE && now < f.kickoff;
}

// Picks the match to follow from the fixtures just downloaded.
void fbSelectMatch(uint32_t now) {
  for (int i = 0; i < footballClient.fixtureCount(); i++) {
    const FbMatch& f = footballClient.fixture(i);
    if (f.id == fbMatch.id && fbDone) {
      continue;  // over (the schedule may still list it for a while)
    }
    if (f.finished() || f.phase == FB_SUSPENDED || f.phase == FB_POSTPONED || f.kickoff + FB_GIVE_UP_S < now) {
      continue;
    }
    if (f.id == fbMatch.id) {
      if (fbLastPoll == 0) {
        fbMatch = f;  // not asked about yet: the kick-off time may have changed
        fbFreeGoals();
        fbBaseline = fbFixtureIsStart(f, now);
      } else if (fbMatch.leagueName[0] == 0) {  // restored after a restart: no league
        memcpy(fbMatch.league, f.league, sizeof(fbMatch.league));
        memcpy(fbMatch.leagueName, f.leagueName, sizeof(fbMatch.leagueName));
      }
      return;
    }
    if (fbMatch.id != 0 && !fbDone && fbLastPoll != 0 && fbMatch.state == FB_IN) {
      return;  // a match being played is never dropped
    }
    fbMatch = f;  // a new match
    fbFreeGoals();
    fbBaseline = fbFixtureIsStart(f, now);
    fbDone = false;
    fbLastPoll = 0;
    fbNextPoll = 0;
    Serial.printf_P(PSTR("[football] following match %u at %u\n"), f.id, f.kickoff);
    return;
  }
}

void fbDownloadFixtures(uint32_t now) {
  fbStamp();
  boolean ok = footballClient.updateFixtures(FOOTBALL_TEAM_ID);
  fbFixturesDue = now + (ok ? FB_FIXTURES_EVERY_S : FB_FIXTURES_RETRY_S);
  if (ok) {
    fbSelectMatch(now);
  }
}

// The followed match must be asked about now?
boolean fbPollDue(uint32_t now) {
  if (fbMatch.id == 0 || fbDone || now < fbNextPoll || now + FB_EARLY_S < fbMatch.kickoff) {
    return false;
  }
  if (now > fbMatch.kickoff + FB_GIVE_UP_S) {
    fbDone = true;  // still not over: something unusual (ESPN will say with the fixtures)
    fbFreeGoals();
    fbFixturesDue = now;
    Serial.printf_P(PSTR("[football] match %u: given up\n"), fbMatch.id);
    return false;
  }
  return true;
}

void fbPoll(uint32_t now) {
  uint8_t prevPhase = fbMatch.phase;
  uint8_t prevHome = fbMatch.home.score;
  uint8_t prevAway = fbMatch.away.score;
  boolean seen = fbBaseline;
  fbNextPoll = now + FB_POLL_EVERY_S;
  fbStamp();
  if (!footballClient.updateMatch(fbMatch.id, fbMatch, fbNeedGoals())) {
    return;
  }
  fbLastPoll = now;
  fbSaveMatch();
  if (seen) {
    fbAnnounceChanges(prevPhase, prevHome, prevAway);
  }
  fbBaseline = true;
  fbCheckEnd(now, seen);
}

// Called by loop() on the passes without a text scrolling: at most one request. True when it
// made one.
boolean footballLoop() {
  if (!FOOTBALL_ENABLED || FOOTBALL_TEAM_ID == 0) {
    return false;
  }
  if (fbTeam != FOOTBALL_TEAM_ID) {
    fbForget();
  }
  if (!clockIsSet() || WiFi.status() != WL_CONNECTED || fbQueueCount > 0 || fbTry >= 0) {
    return false;  // (announcements are played first)
  }
  if (fbRequested && millis() - fbLastRequestMs < FB_GAP_MS) {
    return false;
  }
  uint32_t now = time(nullptr);
  if (!fbRestoreDone) {
    fbRestoreDone = true;
    if (fbRestore(now)) {
      return true;
    }
  }
  if (fbPollDue(now)) {
    fbPoll(now);
    return true;
  }
  if (now >= fbFixturesDue) {
    fbDownloadFixtures(now);
    return true;
  }
  return false;
}

// True once the first download of the fixtures after boot was done (answered or failed: a
// failure schedules the retry later), or when football is off. The first text waits for it.
boolean footballFirstLoadDone() {
  if (!FOOTBALL_ENABLED || FOOTBALL_TEAM_ID == 0) {
    return true;
  }
  return fbRestoreDone && time(nullptr) < fbFixturesDue;
}

// The web page saved the settings: the fixtures are downloaded again (and everything about
// the previous team is forgotten when the team changed).
void footballSettingsChanged() {
  if (FOOTBALL_TEAM_ID != fbTeam) {
    fbForget();
  }
  fbFixturesDue = 0;
  if (!FOOTBALL_ENABLED) {
    fbClearQueue();
  }
}

// Next request (UTC epoch), for /api/status.
uint32_t fbNextRequestAt() {
  uint32_t at = fbFixturesDue;
  if (fbMatch.id != 0 && !fbDone) {
    uint32_t poll = max(fbNextPoll, fbMatch.kickoff > FB_EARLY_S ? fbMatch.kickoff - FB_EARLY_S : 0);
    at = min(at, poll);
  }
  return at;
}

//************************************************************
// Display, web page and status
//************************************************************

// Part of the scrolling text: live score, today's result and the next match (today / tomorrow).
String footballScrollText() {
  if (!FOOTBALL_ENABLED || FOOTBALL_TEAM_ID == 0 || !clockIsSet()) {
    return "";
  }
  uint32_t now = time(nullptr);
  String text;
  if (fbLive(now)) {
    text += iconText(ICON_BALL);
    text += fbMatchScore(fbMatch);
    text += ' ';
    if (fbMatch.phase == FB_HALFTIME) {
      text += TF(D_FB_HT_CLOCK);
    } else {
      text += fbMatch.clock;
    }
    text += F("   ");
  }
  if (FOOTBALL_RESULT && fbResultToday(now)) {
    text += iconText(ICON_BALL);
    text += fbResultText();
    text += F("   ");
  }
  const FbMatch* next = FOOTBALL_NEXT ? fbNextMatch() : nullptr;
  if (next != nullptr) {
    uint32_t day = fbDayKey(next->kickoff);
    boolean today = day == fbDayKey(now);
    boolean tomorrow = day == fbDayKey(now + 86400);
    if (today || tomorrow) {
      text += iconText(ICON_BALL);
      if (next->phase == FB_POSTPONED) {
        text += fillText(D_FB_POSTPONED, fbVersus(*next));
      } else {
        text += fillText(today ? D_FB_TODAY_AT : D_FB_TOMORROW_AT, timeOfDay(next->kickoff));
        text += fbVersus(*next);
        if (next->leagueName[0]) {
          text += F(" (");
          text += next->leagueName;
          text += ')';
        }
      }
      text += F("   ");
    }
  }
  return text;
}

// Lines ("\n" between them) for the card of the home page, in UTF-8.
String footballWebSummary() {
  if (FOOTBALL_TEAM_ID == 0) {
    return TF(D_FB_NO_TEAM);
  }
  uint32_t now = time(nullptr);
  String out;
  if (fbLive(now)) {
    String live = fbMatchScore(fbMatch);
    live += ' ';
    live += fbMatch.phase == FB_HALFTIME ? String(TF(D_FB_HT_CLOCK)) : String(fbMatch.clock);
    out += fillText(D_FB_LIVE, live);
    out += '\n';
  }
  if (clockIsSet() && fbResultToday(now)) {
    out += TF(D_FC_TODAY);
    out += fbResultText();
    out += '\n';
  }
  const FbMatch* next = fbNextMatch();
  if (next != nullptr) {
    if (next->phase == FB_POSTPONED) {
      out += fillText(D_FB_POSTPONED, fbVersus(*next));
    } else {
      String line = fbVersus(*next);
      line += F(" · ");
      line += fbDateText(next->kickoff);
      if (next->leagueName[0]) {
        line += F(" · ");
        line += next->leagueName;
      }
      out += fillText(D_FB_NEXT, line);
    }
    out += '\n';
  } else if (!fbLive(now)) {
    out += TF(footballClient.fixturesUpdated() == 0 ? D_FB_WAITING : D_FB_NONE);
    out += '\n';
  }
  if (footballClient.getError() != "") {
    out += TF(T_ERROR_PREFIX);
    out += footballClient.getError();
    out += '\n';
  }
  out.trim();
  return out;
}

static const char FB_PHASES[] PROGMEM =
  "scheduled\0postponed\0first_half\0halftime\0second_half\0extra_time\0playing\0final\0final_aet\0final_pen\0suspended\0";

// ESPN-like name of a phase ("first_half") into buf.
void fbPhaseName(uint8_t phase, char* buf, size_t size) {
  PGM_P p = FB_PHASES;
  for (uint8_t i = 0; i < phase && pgm_read_byte(p); i++) {
    p += strlen_P(p) + 1;
  }
  strncpy_P(buf, p, size - 1);
  buf[size - 1] = 0;
}

void fbTeamJson(JsonObject out, const FbTeam& t) {
  out["id"] = t.id;
  out["name"] = (const char*)t.name;
  out["score"] = t.score;
  if (t.shootout) {
    out["shootout"] = t.shootout;
  }
}

void fbMatchJson(JsonObject out, const FbMatch& m, boolean goals) {
  char phase[12];
  fbPhaseName(m.phase, phase, sizeof(phase));
  out["id"] = m.id;
  out["kickoff"] = m.kickoff;
  out["league"] = (const char*)m.league;
  out["league_name"] = (const char*)m.leagueName;
  out["phase"] = (const char*)phase;
  out["clock"] = (const char*)m.clock;
  fbTeamJson(out["home"].to<JsonObject>(), m.home);
  fbTeamJson(out["away"].to<JsonObject>(), m.away);
  if (goals) {
    const uint8_t goalCount = fbGoalCount();
    JsonArray list = out["goals"].to<JsonArray>();
    for (int i = 0; i < goalCount; i++) {
      JsonObject g = list.add<JsonObject>();
      g["team"] = fbGoals->list[i].teamId;
      g["clock"] = (const char*)fbGoals->list[i].clock;
      g["scorer"] = (const char*)fbGoals->list[i].scorer;
      if (fbGoals->list[i].penalty) g["penalty"] = true;
      if (fbGoals->list[i].ownGoal) g["own_goal"] = true;
    }
  }
}

// "football" of /api/status.
void footballStatusJson(JsonObject out) {
  out["enabled"] = FOOTBALL_ENABLED;
  JsonObject team = out["team"].to<JsonObject>();
  team["id"] = FOOTBALL_TEAM_ID;
  team["name"] = FOOTBALL_TEAM_NAME.c_str();
  team["league"] = FOOTBALL_LEAGUE.c_str();
  if (fbMatch.id != 0) {
    JsonObject match = out["match"].to<JsonObject>();
    fbMatchJson(match, fbMatch, true);
    match["baseline"] = fbBaseline;
    match["done"] = fbDone;
    match["last_poll"] = fbLastPoll;
  }
  JsonArray fixtures = out["fixtures"].to<JsonArray>();
  for (int i = 0; i < footballClient.fixtureCount(); i++) {
    fbMatchJson(fixtures.add<JsonObject>(), footballClient.fixture(i), false);
  }
  out["fixtures_updated"] = footballClient.fixturesUpdated();
  if (fbResult.id != 0) {
    out["result"] = fbResultText().c_str();
    out["result_ended"] = fbResult.endedAt;
  }
  out["error"] = footballClient.getError().c_str();
  out["next_request"] = fbNextRequestAt();
  out["queued"] = fbQueueCount;
}

// conf.txt: a league of FB_LEAGUES ("arg.1"), anything else is replaced by the first one.
boolean fbKnownLeague(const String& slug) {
  PGM_P line = FB_LEAGUES;
  while (pgm_read_byte(line)) {
    if (slug.length() > 0 && strncmp_P(slug.c_str(), line, slug.length()) == 0 &&
        pgm_read_byte(line + slug.length()) == '|') {
      return true;
    }
    while (pgm_read_byte(line) && pgm_read_byte(line) != '\n') line++;
    if (pgm_read_byte(line)) line++;
  }
  return false;
}
