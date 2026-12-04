#pragma once
// Headlines straight from a newspaper's RSS (or RDF / Atom) feed.
//
// The feed is read over HTTPS a few bytes at a time and is never kept in memory: a small
// tag scanner picks the title and date of each <item>/<entry> (plain text, entities or
// CDATA) and keeps only the N newest headlines inside the time window. Reading stops as
// soon as nothing newer can come (feeds sorted by date) or after a byte limit (big
// unsorted feeds), and the connection is closed right there.
//
// Memory: the HTTPS connection needs ~31 KB while it is open (no news site accepts the
// small TLS buffers of MFLN), so update() does nothing when that much is not free.
#include <Arduino.h>
#include <BearSSLHelpers.h>

#define NEWS_MAX_ITEMS 5  // headlines kept (fixed: more are not needed and each one takes RAM)
#define NEWS_TITLE_MAX 120  // bytes kept of each headline (UTF-8); longer ones end in "..."

class NewsClient {
  public:
    struct Config {
      String url;                  // https://... feed
      uint8_t windowHours = 3;     // only headlines published in the last N hours
      uint8_t maxItems = NEWS_MAX_ITEMS;  // how many to keep (1..NEWS_MAX_ITEMS)
      bool sorted = false;         // feed is newest first: stop reading once we have enough
      bool widenIfEmpty = true;    // nothing in the window: keep the newest ones anyway
      String exclude;              // comma separated words: headlines containing them are skipped
      uint32_t maxBytes = 150000;  // stop reading after this much (big unsorted feeds)
    };

    // Numbers of the last update (web page and /api/status).
    struct Stats {
      int httpCode = 0;
      uint32_t bytes = 0;
      uint16_t itemsSeen = 0;      // <item>s read
      uint16_t itemsInWindow = 0;  // of those, published inside the window
      uint32_t connectMs = 0;      // DNS + TCP + TLS handshake + request
      uint32_t totalMs = 0;
      uint32_t heapBefore = 0;
      uint32_t blockBefore = 0;
      uint32_t heapMin = 0;        // lowest free heap seen while reading
      uint32_t oom = 0;            // allocations that failed during the update
      bool resumed = false;        // a saved TLS session was offered to the server
      bool widened = false;        // nothing inside the window: showing the newest anyway
      const char* stop = "";       // why reading stopped: end, enough, old, bytes, timeout
      String error;                // "" when the update worked
    };

    void configure(const Config& config);
    const Config& config() const { return cfg; }
    // Downloads the feed and replaces the headlines. Blocks for 0.3 to 4 seconds.
    // When it fails before reading anything, the previous headlines are kept.
    void update();

    uint8_t count() const { return itemCount; }
    String getTitle(int index) const;        // UTF-8
    uint32_t getPublished(int index) const;  // UTC epoch seconds (0 = unknown)
    const Stats& stats() const { return lastStats; }

  private:
    struct Item {
      String title;
      uint32_t published = 0;
    };

    Config cfg;
    Item items[NEWS_MAX_ITEMS];
    uint8_t itemCount = 0;
    Stats lastStats;
    // TLS session of the last server: the next connection to it skips most of the handshake.
    BearSSL::Session session;
    String sessionHost;

    // Tag scanner state
    enum : uint8_t { TEXT, TAG, CDATA } state = TEXT;
    bool tagNameDone = false;
    bool inItem = false;
    bool stopReading = false;
    char tagName[16];
    uint8_t tagLen = 0;
    uint8_t cdataBrackets = 0;
    char* capture = nullptr;
    uint16_t captureMax = 0;
    uint16_t captureLen = 0;
    char rawTitle[400];
    char rawDate[48];
    uint32_t nowUtc = 0;

    void resetParser();
    void parse(char c);
    void handleTag();
    void startCapture(char* buffer, uint16_t size);
    void finishItem();
    bool excluded(const String& title) const;
};
