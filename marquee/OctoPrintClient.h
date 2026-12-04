/** The MIT License (MIT)

Copyright (c) 2018 David Payne

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
*/

#pragma once
#include <ESP8266WiFi.h>
#include "NetTimeouts.h"
#include <ArduinoJson.h>
#include "JsonText.h"
#include <base64.h>

class OctoPrintClient {

private:
  char myServer[64];
  int myPort = 80;
  String myApiKey = "";
  String encodedAuth = "";

  void resetPrintData();
  boolean validate();


  typedef struct {
    String fileName;
    String progressCompletion;
    String state;
    String error;
  } PrinterStruct;

  PrinterStruct printerData;

  
public:
  OctoPrintClient(String ApiKey, String server, int port, String user, String pass);
  void getPrinterJobResults();
  void updateOctoPrintClient(String ApiKey, String server, int port, String user, String pass);

  String getFileName();
  String getProgressCompletion();
  String getState();
  boolean isPrinting();
  boolean isOperational();
  String getError();
};
