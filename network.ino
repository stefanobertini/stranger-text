void setupWiFi() {

  if (loadWifiConfig()) {
    if (!connectToWiFi(wifiSsid, wifiPass)) {
      writeText ("AP AP");
      startAP();
    }
  } else {
    writeText ("AP AP");
    startAP();
  }

  if (WiFi.status() == WL_CONNECTED) {
    startMDNS();
    writeText ("WIFI");
  }

  WiFi.setSleep(false);
}

void setupWebServer() {
  server.on("/api/text", HTTP_POST, handleApiText);
  server.on("/api/wifi/scan",   HTTP_GET,  handleWifiScan);
  server.on("/api/wifi/status", HTTP_GET,  handleWifiStatus);
  server.on("/api/wifi/reset",  HTTP_POST, handleApiWiFiReset);
  server.on("/api/wifi",        HTTP_POST, handleApiWiFi);
  server.on("/api/config", HTTP_POST, handleApiConfig);
  server.on("/api/config", HTTP_GET,  handleApiConfigGet);

  // Reindirizzamento root alla pagina principale
  server.on("/", HTTP_GET, []() {
    server.sendHeader("Location", "/index.html");
    server.send(302);
  });

  server.serveStatic("/", LittleFS, "/");

  server.begin();
}


void startAP() { 
  WiFi.disconnect();
  WiFi.mode(WIFI_AP);
  WiFi.softAP(ap_ssid, "");
  Serial.print("Access Point active: ");
  Serial.println(ap_ssid);
}

bool connectToWiFi(String ssid, String pass) {

  WiFi.disconnect(true);
  delay(300);

  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid.c_str(), pass.c_str());

  Serial.print("Connecting to SSID: ");
  Serial.println(ssid);
  Serial.println(pass);

  unsigned long start = millis();
  const unsigned long timeout = 15000; // 15s

  while (WiFi.status() != WL_CONNECTED) {
    delay(300);
    if (millis() - start > timeout) {
      Serial.println("Connection timeout");
      WiFi.disconnect(true);
      return false;
    }
  }
  Serial.println("Connected.");

  IPAddress ip;
  ip = WiFi.localIP();
  Serial.print("Local ip is: ");
  Serial.println(ip);

  return true;
}

void startMDNS() {
  Serial.println("MDNS start");
  if (!MDNS.begin(MDNS_NAME)) {
    Serial.println("Error starting mDNS");
  } else {
    Serial.print("mDNS active: http://");
    Serial.print(MDNS_NAME);
    Serial.println(".local");
  }
}

void sendJson(int code, const String& body) {
  server.sendHeader("Connection", "keep-alive");
  server.sendHeader("Keep-Alive", "timeout=10, max=50");
  server.send(code, "application/json", body);
}

void sendFile(const char* path, const char* contentType) {
  File file = LittleFS.open(path, "r");
  if (!file) {
    server.send(404, "text/plain", "File not found");
    return;
  }
  server.streamFile(file, contentType);
  file.close();
}