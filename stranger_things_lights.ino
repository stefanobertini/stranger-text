#include <WiFi.h>
#include <WebServer.h>
#include <FastLED.h>
#include <Preferences.h>
#include <ESPmDNS.h>
#include <LittleFS.h>
#include <ArduinoJson.h>

// ---------------- CONFIG ----------------
#define NUM_LEDS 26
#define DATA_PIN 4
#define LED_TYPE WS2811
#define COLOR_ORDER RGB

#define WRITE_DELAY_MIN    400
#define WRITE_DELAY_MAX    500
#define SPACE_DELAY_MIN    630
#define SPACE_DELAY_MAX    770
#define ERASE_DELAY_MIN    72
#define ERASE_DELAY_MAX    88

#define BLINK_COUNT_MIN    8
#define BLINK_COUNT_MAX    15
#define BLINK_MIN_LEDS     1
#define BLINK_MAX_LEDS     6
#define BLINK_DELAY_MIN    80
#define BLINK_DELAY_MAX    120

#define MDNS_NAME "strangertext"

//#define DEBUG 1
// ----------------------------------------

CRGB leds[NUM_LEDS];
WebServer server(80);
Preferences prefs;

// WiFi AP
const char* ap_ssid = "Stranger-Text";
const char* ap_password = "UpsideDown";

const char physicalOrder[] = "ABCDEFGHQPONMLKJIRSTUVWXYZ";
uint8_t letterToLed[26];

// Colori lettere A-Z
CRGB letterColors[26] = {
  CRGB::Orange, CRGB::Green, CRGB::Blue, CRGB::White, CRGB::Orange,
  CRGB::Yellow, CRGB::Red, CRGB::Blue, CRGB::Green, CRGB::White,
  CRGB::Orange, CRGB::Green, CRGB::Red, CRGB::Blue, CRGB::Yellow,
  CRGB::Orange, CRGB::Red, CRGB::Blue, CRGB::Orange, CRGB::Yellow,
  CRGB::Green, CRGB::White, CRGB::Red, CRGB::Orange, CRGB::Blue,
  CRGB::Yellow
};

uint16_t writeDelayMin;
uint16_t writeDelayMax;
uint16_t spaceDelayMin;
uint16_t spaceDelayMax;
uint16_t eraseDelayMin;
uint16_t eraseDelayMax;

uint8_t  blinkCountMin;
uint8_t  blinkCountMax;
uint8_t  blinkMinLeds;
uint8_t  blinkMaxLeds;
uint16_t blinkDelayMin;
uint16_t blinkDelayMax;

String wifiSsid = "";
String wifiPass = "";

// ---------------- SETUP / LOOP ----------------

void setup() {

  Serial.begin(115200);

  Serial.println("***********");

  Serial.println("LittleFS start");
  if (!LittleFS.begin(true)) {
    Serial.println("LittleFS Error");
    return;
  }

  File f = LittleFS.open("/index.html", "r");
  if (!f) Serial.println("index.html not found!");

  Serial.println("Config loading");
  loadConfig();

  buildLetterMap();

  Serial.println("FastLED init");
  FastLED.addLeds<WS2811, DATA_PIN, RGB>(leds, NUM_LEDS);
  FastLED.clear();
  FastLED.show();

  Serial.println("WiFi connect");
  setupWiFi();

  Serial.println("Server setup");
  setupWebServer();

  Serial.println("Started");

}



void loop() {
  server.handleClient();
}
