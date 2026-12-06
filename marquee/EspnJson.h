#pragma once
// Reading ESPN's public site API (football and Formula 1) while it streams in: the answers
// are 8-45 KB and are never kept, only what a listener copies out of them.
//
//   PathListener  keeps the path to the value being read (key of each object, position in
//                 each array), with the keys a parser cares about turned into small codes.
//   JsonFeeder    feeds JsonStreamingParser, fixing its "\uXXXX" escapes.
//   fetch()       GETs a URL over plain HTTP and feeds the answer to a listener a few bytes
//                 at a time, until the listener says it has enough (EspnFetch.cpp).
#include <Arduino.h>
#include <JsonListener.h>
#include <JsonStreamingParser.h>

// JsonStreamingParser drops every byte below 0x1f inside a string, comparing a plain char:
// with a signed char that would be every byte of a UTF-8 "é". The ESP8266's char is unsigned
// (host tests must build with -funsigned-char).
static_assert((char)0xE9 > 0, "char must be unsigned for JsonStreamingParser and UTF-8 names");

namespace espn {

static const int8_t PATH_KEPT = 10;  // levels of the JSON path that are remembered
// JsonStreamingParser keeps its nesting in a 20 place stack without checking it: reading
// stops well before (ESPN's answers go 12 levels deep).
static const int8_t PATH_LIMIT = 16;
static const uint8_t K_OTHER = 0;  // any key that is not in the parser's list

// Copies text into a buffer of size bytes, without the spaces around it (ESPN sends "Boca ")
// and cut where a UTF-8 character starts, never in the middle of one.
void copyText(char* dst, size_t size, const char* src);
uint32_t toU32(const char* text);
uint8_t toU8(const char* text);  // "2", "2.0" -> 2 (0..255)
bool isTrue(const char* text);
// "2026-12-07T01:00Z" or "2026-12-07T01:00:00Z" -> UTC epoch (0 when it is not a date).
uint32_t parseUtc(const char* s);

// Keeps the path to the value being read so a parser can tell
// "events[0].competitions[0].competitors[1].team.id" from the many other "id" of the answer.
// keyNames: the keys the parser looks at, "\0" between them and "\0\0" at the end (PROGMEM);
// the first one gets code 1, the next 2 and so on. Any other key is K_OTHER.
class PathListener : public JsonListener {
  public:
    bool done = false;  // read enough: the rest of the answer is not needed
    bool bad = false;   // nested too deep for JsonStreamingParser

    explicit PathListener(PGM_P keyNames) : keys(keyNames) {}
    virtual ~PathListener() {}
    void whitespace(char) override {}
    void startDocument() override {}
    void endDocument() override {}
    void key(String name) override;
    void value(String text) override;
    void startObject() override { push(false); }
    void startArray() override { push(true); }
    void endObject() override { pop(); }
    void endArray() override { pop(); }

  protected:
    struct Level {
      uint8_t key;    // objects: key being read
      uint8_t index;  // arrays: position being read (up to 255)
      bool array;
    };
    Level path[PATH_KEPT];
    int8_t depth = -1;  // level of the object or array being read (0 = the whole answer)

    uint8_t keyAt(int8_t level) const { return path[level].array ? K_OTHER : path[level].key; }
    int indexAt(int8_t level) const { return path[level].array ? path[level].index : -1; }

    virtual void onValue(const char* text) = 0;
    virtual void onStart() {}  // an object or array starts at path[depth]
    virtual void onEnd() {}    // the object or array at path[depth] ends

  private:
    PGM_P keys;
    void push(bool array);
    void pop();
    void nextItem();
};

// Feeds JsonStreamingParser one byte at a time, turning "\uXXXX" escapes into UTF-8 first.
class JsonFeeder {
  public:
    explicit JsonFeeder(JsonListener* listener) { parser.setListener(listener); }
    void put(char c);

  private:
    JsonStreamingParser parser;
    bool inString = false;
    bool escaped = false;
    uint8_t hexLeft = 0;
    uint32_t code = 0;
    uint32_t high = 0;  // first half of a surrogate pair
    void codepoint(uint32_t cp);
};

// GETs url and reads the answer into listener, a few bytes at a time, until it says it has
// enough (then the connection is closed: the rest is never downloaded), the answer ends,
// maxBytes were read or the deadline passed. true when the listener got what it needed;
// otherwise error says why. tag and what only go to the serial log ("[football] match: ...").
bool fetch(const String& url, PathListener& listener, uint32_t maxBytes, const char* tag, const char* what,
           String& error);

}  // namespace espn
