#pragma once
// A source of the scrolling text: one row of SOURCES in text.ino.
// (In a header so the Arduino prototypes of text.ino can use it.)
#include <Arduino.h>
#include "I18n.h"

struct ScrollSource {
  TextId title;              // shown by the separator
  String (*text)();          // the part's text; empty: skipped
  boolean (*firstLoad)();    // true once its first download after boot answered or failed
};
