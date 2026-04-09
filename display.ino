void buildLetterMap() {
  for (int i = 0; i < 26; i++) {
    char c = physicalOrder[i];
    letterToLed[c - 'A'] = i;
  }
}

void randomBlink() {

  #if DEBUG == 1
    Serial.println("randomBlink");
  #endif

  int cycles = random(blinkCountMin, blinkCountMax + 1);
  for (int i = 0; i < cycles; i++) {
    FastLED.clear();

    int count = random(blinkMinLeds, blinkMaxLeds + 1);
    for (int j = 0; j < count; j++) {
      int idx = random(NUM_LEDS);
      leds[idx] = letterColors[idx];
    }

    FastLED.show();
    delay(varyDelay(blinkDelayMin, blinkDelayMax));
  }

  FastLED.clear();
  FastLED.show();
  delay(800);
}

uint16_t varyDelay(uint16_t mn, uint16_t mx) {
  if (mn >= mx) return mn;
  return random(mn, mx + 1);
}

void flickerLed(int ledIndex) {
  CRGB color = letterColors[ledIndex];

  // Fase 1: avvio a freddo — flash fiochi e brevi, pause lunghe
  int coldCount = random(2, 4);
  for (int i = 0; i < coldCount; i++) {
    leds[ledIndex] = color;
    leds[ledIndex].nscale8(random(20, 75));
    FastLED.show();
    delay(random(8, 28));

    leds[ledIndex] = CRGB::Black;
    FastLED.show();
    delay(random(50, 110));
  }

  // Fase 2: riscaldamento — luminosità cresce, pause si accorciano
  int warmCount = random(2, 5);
  for (int i = 0; i < warmCount; i++) {
    uint8_t brightness = constrain(85 + i * 38 + random(0, 40) - 20, 65, 235);
    leds[ledIndex] = color;
    leds[ledIndex].nscale8(brightness);
    FastLED.show();
    delay(random(18, 55));

    leds[ledIndex] = CRGB::Black;
    FastLED.show();
    delay(random(6, 22));
  }

  // Accensione stabile al colore pieno
  leds[ledIndex] = color;
  FastLED.show();
  delay(varyDelay(writeDelayMin, writeDelayMax));

  // Spegnimento
  leds[ledIndex] = CRGB::Black;
  FastLED.show();
  delay(varyDelay(eraseDelayMin, eraseDelayMax));
}

void writeText(String text) {

  #if DEBUG == 1
    Serial.println("writeText");
  #endif

  for (int i = 0; i < text.length(); i++) {
    unsigned char c = (unsigned char)text.charAt(i);

    #if DEBUG == 1
      Serial.print("writeText-received: ");
      Serial.println((char)c);
    #endif

    // 1. GESTIONE ACCENTATE (UTF-8 a due byte)
    if (c == 0xC3 && i + 1 < text.length()) {
      i++; // Salta al byte di dati
      unsigned char nextC = (unsigned char)text.charAt(i);

      // Mappa i byte comuni (sia minuscoli che maiuscoli)
      if (nextC >= 0x80 && nextC <= 0x85) c = 'A';      // À-Å
      else if (nextC >= 0xA0 && nextC <= 0xA5) c = 'A'; // à-å
      else if (nextC >= 0x88 && nextC <= 0x8B) c = 'E'; // È-Ë
      else if (nextC >= 0xA8 && nextC <= 0xAB) c = 'E'; // è-ë
      else if (nextC >= 0x8C && nextC <= 0x8F) c = 'I'; // Ì-Ï
      else if (nextC >= 0xAC && nextC <= 0xAF) c = 'I'; // ì-ï
      else if (nextC >= 0x92 && nextC <= 0x96) c = 'O'; // Ò-Ö
      else if (nextC >= 0xB2 && nextC <= 0xB6) c = 'O'; // ò-ö
      else if (nextC >= 0x99 && nextC <= 0x9C) c = 'U'; // Ù-Ü
      else if (nextC >= 0xB9 && nextC <= 0xBC) c = 'U'; // ù-ü
      else continue; // Altri caratteri strani vengono saltati
    }

    // Convertiamo in maiuscolo per la logica dei LED
    if (c >= 'a' && c <= 'z') c -= 32;

    if (c >= 'A' && c <= 'Z') {
      #if DEBUG == 1
        Serial.print("writeText-processed: ");
        Serial.println((char)c);
      #endif
      flickerLed(letterToLed[c - 'A']);
    }
    else if (c == ' ' || c == '\n') {

      #if DEBUG == 1
        Serial.println("writeText: space");
      #endif

      delay(varyDelay(spaceDelayMin, spaceDelayMax));
    }
  }
}

void handleApiText() {

  #if DEBUG == 1
    Serial.println("handleApiText");
  #endif

  sendJson(200, "{\"status\":\"Message sent\"}");

  StaticJsonDocument<200> doc;
  deserializeJson(doc, server.arg("plain"));

  String text = doc["text"];

  randomBlink();
  writeText(text);

}
