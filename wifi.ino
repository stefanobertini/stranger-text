void handleApiWiFiReset() {

  #if DEBUG == 1
    Serial.println("handleApiWiFiReset");
  #endif

  prefs.begin("wifi", false);
  prefs.remove("ssid");
  prefs.remove("pass");
  prefs.end();

  wifiSsid = "";
  wifiPass = "";

  sendJson(200, "{\"status\":\"AP mode activated\"}");

  startAP();
}

bool loadWifiConfig() {
  prefs.begin("wifi", true);
  wifiSsid = prefs.getString("ssid", "");
  wifiPass = prefs.getString("pass", "");
  prefs.end();
  return wifiSsid.length() > 0;
}

void saveWiFiCredentials(String ssid, String pass) {
  prefs.begin("wifi", false);
  prefs.putString("ssid", ssid);
  prefs.putString("pass", pass);
  prefs.end();
}

void handleWifiScan() {

  #if DEBUG == 1
    Serial.println("handleWifiScan");
  #endif

  int n = WiFi.scanNetworks();
  StaticJsonDocument<1024> doc;
  JsonArray arr = doc.createNestedArray("networks");

  for (int i = 0; i < n; i++) {
    String currentSSID = WiFi.SSID(i);
    bool found = false;
    for (JsonVariant v : arr) {
      if (v.as<String>() == currentSSID) { found = true; break; }
    }
    if (!found) arr.add(currentSSID);
  }

  String out;
  serializeJson(doc, out);
  sendJson(200, out);
}

void handleWifiStatus() {

  #if DEBUG == 1
    Serial.println("handleWifiStatus");
  #endif

  sendJson(200, "{\"ssid\":\"" + wifiSsid + "\"}");
}

void handleApiWiFi() {

  #if DEBUG == 1
    Serial.println("handleApiWiFi");
  #endif

  if (!server.hasArg("ssid")) {
    sendJson(400, "{\"error\":\"Missing SSID\"}");
    return;
  }

  String newSsid = server.arg("ssid");
  String newPass = server.arg("pass");

  if (newSsid.isEmpty()) {
    sendJson(400, "{\"error\":\"Empty SSID\"}");
    return;
  }

  sendJson(200, "{\"status\":\"Testing connection\"}");

  if (!connectToWiFi(newSsid, newPass)) {
    connectToWiFi(wifiSsid, wifiPass);
    return;
  }

  // Connessione riuscita → salva
  prefs.begin("wifi", false);
  prefs.putString("ssid", newSsid);
  prefs.putString("pass", newPass);
  prefs.end();

  wifiSsid = newSsid;
  wifiPass = newPass;
}

