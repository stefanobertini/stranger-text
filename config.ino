void loadConfig() {
  prefs.begin("config", true);

  writeDelayMin = prefs.getUInt("wMin",  WRITE_DELAY_MIN);
  writeDelayMax = prefs.getUInt("wMax",  WRITE_DELAY_MAX);
  spaceDelayMin = prefs.getUInt("sMin",  SPACE_DELAY_MIN);
  spaceDelayMax = prefs.getUInt("sMax",  SPACE_DELAY_MAX);
  eraseDelayMin = prefs.getUInt("eMin",  ERASE_DELAY_MIN);
  eraseDelayMax = prefs.getUInt("eMax",  ERASE_DELAY_MAX);

  blinkCountMin = prefs.getUChar("bcMin", BLINK_COUNT_MIN);
  blinkCountMax = prefs.getUChar("bcMax", BLINK_COUNT_MAX);
  blinkMinLeds  = prefs.getUChar("bMin",  BLINK_MIN_LEDS);
  blinkMaxLeds  = prefs.getUChar("bMax",  BLINK_MAX_LEDS);
  blinkDelayMin = prefs.getUInt("bdMin",  BLINK_DELAY_MIN);
  blinkDelayMax = prefs.getUInt("bdMax",  BLINK_DELAY_MAX);

  prefs.end();
}

void saveConfig() {
  prefs.begin("config", false);

  prefs.putUInt("wMin",  writeDelayMin);
  prefs.putUInt("wMax",  writeDelayMax);
  prefs.putUInt("sMin",  spaceDelayMin);
  prefs.putUInt("sMax",  spaceDelayMax);
  prefs.putUInt("eMin",  eraseDelayMin);
  prefs.putUInt("eMax",  eraseDelayMax);

  prefs.putUChar("bcMin", blinkCountMin);
  prefs.putUChar("bcMax", blinkCountMax);
  prefs.putUChar("bMin",  blinkMinLeds);
  prefs.putUChar("bMax",  blinkMaxLeds);
  prefs.putUInt("bdMin",  blinkDelayMin);
  prefs.putUInt("bdMax",  blinkDelayMax);

  prefs.end();
}

void handleApiConfig() {

  Serial.println("handleApiConfig");
  if (!server.hasArg("wmin")) {
    sendJson(400, "{\"error\":\"Missing parameters\"}");
    return;
  }

  Serial.println("handleApiConfig: reading parameters");
  writeDelayMin = server.arg("wmin").toInt();
  writeDelayMax = server.arg("wmax").toInt();
  spaceDelayMin = server.arg("smin").toInt();
  spaceDelayMax = server.arg("smax").toInt();
  eraseDelayMin = server.arg("emin").toInt();
  eraseDelayMax = server.arg("emax").toInt();

  blinkCountMin = server.arg("bcmin").toInt();
  blinkCountMax = server.arg("bcmax").toInt();
  blinkMinLeds  = server.arg("bmin").toInt();
  blinkMaxLeds  = server.arg("bmax").toInt();
  blinkDelayMin = server.arg("bdmin").toInt();
  blinkDelayMax = server.arg("bdmax").toInt();

  saveConfig();

  sendJson(200, "{\"status\":\"OK\"}");
}

void handleApiConfigGet() {
  StaticJsonDocument<384> doc;
  doc["wmin"]  = writeDelayMin;
  doc["wmax"]  = writeDelayMax;
  doc["smin"]  = spaceDelayMin;
  doc["smax"]  = spaceDelayMax;
  doc["emin"]  = eraseDelayMin;
  doc["emax"]  = eraseDelayMax;
  doc["bcmin"] = blinkCountMin;
  doc["bcmax"] = blinkCountMax;
  doc["bmin"]  = blinkMinLeds;
  doc["bmax"]  = blinkMaxLeds;
  doc["bdmin"] = blinkDelayMin;
  doc["bdmax"] = blinkDelayMax;
  String out;
  serializeJson(doc, out);
  Serial.println("handleApiConfigGet: " + out);
  sendJson(200, out);
}
