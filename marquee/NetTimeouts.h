#pragma once

// Limits for outgoing HTTP requests, so a server that accepts the connection
// but never answers can't freeze the clock (display, web server and OTA).
#define HTTP_TIMEOUT_MS        8000UL   // connect / wait for first byte / single read
#define HTTP_READ_DEADLINE_MS 15000UL   // whole response body
