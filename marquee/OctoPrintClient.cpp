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

#include "OctoPrintClient.h"

OctoPrintClient::OctoPrintClient(String ApiKey, String server, int port, String user, String pass) {
  updateOctoPrintClient(ApiKey, server, port, user, pass);
}

void OctoPrintClient::updateOctoPrintClient(String ApiKey, String server, int port, String user, String pass) {
  server.toCharArray(myServer, 100);
  myApiKey = ApiKey;
  myPort = port;
  encodedAuth = "";
  if (user != "") {
    String userpass = user + F(":") + pass;
    base64 b64;
    encodedAuth = b64.encode(userpass, true);
  }
}

boolean OctoPrintClient::validate() {
  boolean rtnValue = false;
  printerData.error = "";
  if (String(myServer) == "") {
    printerData.error += "Server address is required; ";
  }
  if (myApiKey == "") {
    printerData.error += "ApiKey is required; ";
  }
  if (printerData.error == "") {
    rtnValue = true;
  }
  return rtnValue;
}

void OctoPrintClient::getPrinterJobResults() {
  if (!validate()) {
    return;
  }
  WiFiClient printClient;
  printClient.setTimeout(HTTP_TIMEOUT_MS);
  String apiGetData = "GET /api/job HTTP/1.1";

  Serial.println(F("Getting Octoprint Data"));
  Serial.println(apiGetData);
  if (printClient.connect(myServer, myPort)) {  //starts client connection, checks for connection
    printClient.println(apiGetData);
    printClient.println("Host: " + String(myServer) + F(":") + String(myPort));
    printClient.println("X-Api-Key: " + myApiKey);
    if (encodedAuth != "") {
      printClient.print("Authorization: ");
      printClient.println("Basic " + encodedAuth);
    }
    printClient.println("User-Agent: ArduinoWiFi/1.1");
    printClient.println("Connection: close");
    if (printClient.println() == 0) {
      Serial.println(F("OctoPrint Connection failed."));
      resetPrintData();
      printerData.error = "Octoprint Connection Failed";
      return;
    }
  } 
  else {
    Serial.println(String(F("Connection for OctoPrint data failed: ")) + String(myServer) + F(":") + String(myPort)); //error message if no client connect
    Serial.println();
    resetPrintData();
      printerData.error = "Connection for OctoPrint data failed: " + String(myServer) + F(":") + String(myPort);
    return;
  }

  // Check HTTP status
  char status[32] = {0};
  printClient.readBytesUntil('\r', status, sizeof(status));
  if (strcmp(status, "HTTP/1.1 200 OK") != 0) {
    Serial.print(F("Unexpected response: "));
    Serial.println(status);
    resetPrintData();
    printerData.error = String(status);
    return;
  }

  // Skip HTTP headers
  char endOfHeaders[] = "\r\n\r\n";
  if (!printClient.find(endOfHeaders)) {
    Serial.println(F("Invalid response"));
    resetPrintData();
    printerData.error = "Invalid response";
    return;
  }

  // Parse JSON object
  JsonDocument root;
  DeserializationError parseError = deserializeJson(root, printClient);
  if (parseError) {
    Serial.println(String(F("OctoPrint Data Parsing failed: ")) + String(parseError.c_str()));
    resetPrintData();
    printerData.error = "OctoPrint Data Parsing failed";
    return;
  }
  
  printerData.fileName = jsonText(root["job"]["file"]["name"]);
  printerData.progressCompletion = jsonText(root["progress"]["completion"]);
  printerData.state = jsonText(root["state"]);

  if (isPrinting()) {
    Serial.println(String(F("Status: ")) + printerData.state + F(" ") + printerData.fileName + F("(") + printerData.progressCompletion + F("%)"));
  } else if (isOperational()) {
    Serial.println(String(F("Status: ")) + printerData.state);
  } else {
    Serial.println(F("Printer Not Opperational"));
  }
  
  printClient.stop(); //stop client
}

// Reset all PrinterData
void OctoPrintClient::resetPrintData() {
  printerData.fileName = "";
  printerData.progressCompletion = "";
  printerData.state = "";
  printerData.error = "";
}

String OctoPrintClient::getFileName() {
  return printerData.fileName;
}

String OctoPrintClient::getProgressCompletion() {
  return String(printerData.progressCompletion.toInt());
}

String OctoPrintClient::getState() {
  return printerData.state;
}

boolean OctoPrintClient::isPrinting() {
  boolean printing = false;
  if (printerData.state == "Printing") {
    printing = true;
  }
  return printing;
}

boolean OctoPrintClient::isOperational() {
  boolean operational = false;
  if (printerData.state == "Operational") {
    operational = true;
  }
  return operational;
}

String OctoPrintClient::getError() {
  return printerData.error;
}
