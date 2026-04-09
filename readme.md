# Stranger Things Lights

An Arduino/ESP32 project that recreates the iconic **Stranger Things** light scene: 26 WS2811 LEDs arranged on an alphabet board, controllable from any device on the same network via a built-in web interface.

## Screenshots

| Main | History | Settings | WiFi |
|:---:|:---:|:---:|:---:|
| ![Main](images/index.png) | ![History](images/history.png) | ![Settings](images/settings.png) | ![WiFi](images/wifi.png) |

---

## Requirements

### Arduino Libraries

The following libraries must be installed manually via the Arduino Library Manager:

| Library | Version |
|---|---|
| FastLED | 3.10.3 |
| ArduinoJson | 7.4.2 |

The following libraries are bundled with the ESP32 core and require no separate installation:

| Library | Purpose |
|---|---|
| `WiFi` | STA and AP WiFi connectivity |
| `WebServer` | HTTP server on port 80 |
| `Preferences` | Persistent key-value storage in NVS flash |
| `ESPmDNS` | mDNS hostname (`strangertext.local`) |
| `LittleFS` | Filesystem for serving web files |

### IDE Plugin

The **arduino-littlefs-upload** plugin is required to upload web files to LittleFS:

1. Download the `.vsix` file from the [releases page](https://github.com/earlephilhower/arduino-littlefs-upload/releases)
2. Copy it to `C:\Users\<username>\.arduinoIDE\plugins\` (create the folder if it does not exist)
3. Restart Arduino IDE

---

## Build and Deploy

### 1. Editing the front-end

The HTML files in `data/` are **auto-generated** — do not edit them directly.
Edit the source files in `websources/` instead:

| File | Description |
|---|---|
| `websources/index.html` | Main page — message input, send button, history |
| `websources/config.html` | Timing parameter configuration |
| `websources/wifi.html` | WiFi configuration |
| `websources/style.css` | Shared stylesheet |
| `websources/ash.js` | Floating particle background animation |

After editing, run the build script. It inlines CSS and JS into each HTML file, producing self-contained pages with no external asset requests (better performance on the ESP32 web server):

```bash
python build_web.py
```

Output is written to `data/`.

### 2. Upload to ESP32

From Arduino IDE:
1. **Sketch → Upload** to flash the firmware
2. **Ctrl+Shift+P → Upload LittleFS to Pico/ESP8266/ESP32** to upload the web files

### 3. Automated deploy with `deploy.py`

`deploy.py` automates the entire pipeline in a single command:

```bash
python deploy.py
```

Steps executed in order:
1. `build_web.py` — generates self-contained HTML files in `data/`
2. `arduino-cli compile` — compiles the sketch
3. `arduino-cli upload` — flashes the firmware to the ESP32
4. `mklittlefs` — packages `data/` into a LittleFS binary image
5. `esptool` — flashes the LittleFS image to the correct partition

**Configuration** — edit the block at the top of `deploy.py` before first use:

```python
PORT             = "COM6"        # serial port of the ESP32 (check Device Manager)
FQBN             = "esp32:esp32:esp32c3"  # board identifier — change for other ESP32 variants
PARTITION_SCHEME = "default"     # must match the Partition Scheme selected in Arduino IDE
CHIP             = "esp32c3"     # chip name passed to esptool (esp32, esp32c3, esp32s3, ...)
```

To find the correct `FQBN` for your board:

```bash
arduino-cli board listall esp32
```

To find the serial port while the ESP32 is connected:

```bash
arduino-cli board list
```

---

## REST API

All endpoints respond with `Content-Type: application/json`.

### Text

#### `POST /api/text`
Sends a message to be displayed on the board.

**Body (JSON):**
```json
{ "text": "HELLO" }
```

**Response:**
```json
{ "status": "Message sent" }
```

The response is sent immediately. Display runs in the background and may take several seconds depending on message length and timing parameters.

---

### Configuration

#### `GET /api/config`
Returns the current timing configuration.

**Response:**
```json
{
  "wmin": 450,  "wmax": 550,
  "smin": 630,  "smax": 770,
  "emin": 72,   "emax": 88,
  "bcmin": 10,  "bcmax": 20,
  "bmin": 1,    "bmax": 6,
  "bdmin": 90,  "bdmax": 120
}
```

#### `POST /api/config`
Saves timing parameters to persistent storage (Preferences).

**Body (form-encoded):**

| Parameter | Description |
|---|---|
| `wmin` / `wmax` | LED on-time range per letter (ms) |
| `smin` / `smax` | Pause range for spaces / newlines (ms) |
| `emin` / `emax` | LED off-time range between letters (ms) |
| `bcmin` / `bcmax` | Range for number of random blink cycles before writing |
| `bmin` / `bmax` | Min/max number of LEDs lit per blink cycle |
| `bdmin` / `bdmax` | Duration range of each blink cycle (ms) |

**Response:**
```json
{ "status": "OK" }
```

---

### WiFi

#### `GET /api/wifi/status`
Returns the currently connected SSID.

```json
{ "ssid": "MyNetwork" }
```

#### `GET /api/wifi/scan`
Scans for available networks (deduplicated).

```json
{ "networks": ["Network1", "Network2", "Network3"] }
```

#### `POST /api/wifi`
Attempts to connect to a network. If the attempt fails, the previous connection is restored. On success, credentials are saved to persistent storage.

**Body (form-encoded):** `ssid=MyNetwork&pass=MyPassword`

**Response:**
```json
{ "status": "Testing connection" }
```

#### `POST /api/wifi/reset`
Clears saved WiFi credentials and activates Access Point mode.

**Response:**
```json
{ "status": "AP mode activated" }
```

---

## How It Works

### Hardware

The board contains 26 WS2811 LEDs wired in series to GPIO pin 4, physically arranged in an S-shaped path over the alphabet letters in this order:

```
A B C D E F G H
Q P O N M L K J
I R S T U V W X Y Z
```

Each letter has a fixed color defined in `letterColors[26]`. On startup, `buildLetterMap()` builds a lookup table `letterToLed[26]` that maps each alphabetical index (A=0, B=1, …) to the corresponding physical LED index.

### Boot sequence

On power-up the ESP32:
1. Mounts LittleFS and loads the web files
2. Loads timing configuration from Preferences
3. Initialises the LED strip (all off)
4. Attempts WiFi connection with saved credentials (15-second timeout)
   - On success: starts mDNS as `strangertext.local`
   - On failure or no saved credentials: starts Access Point `Stranger-Text` (password: `UpsideDown`)
5. Starts the web server on port 80

### Message display pipeline

When a `POST /api/text` request arrives:

1. **Immediate response** — the server replies with `{"status":"Message sent"}` before starting display, preventing client timeout
2. **Random blink** (`randomBlink`) — random groups of LEDs (between `bmin` and `bmax` at a time) are rapidly switched on and off for a random number of cycles in the range `[bcmin, bcmax]`. The delay between each cycle is also randomised in the range `[bdmin, bdmax]` ms, making the surge feel irregular and organic. A final pause of `bdmax` ms follows before writing begins
3. **Letter-by-letter writing** (`writeText`) — the text is processed character by character:
   - UTF-8 accented characters are normalised to their base letter (e.g. `è` → `E`)
   - Lowercase letters are converted to uppercase
   - Non-alphabetic characters are ignored, except spaces and newlines which insert a timed pause
4. **Flicker effect** (`flickerLed`) — before each letter lights up fully, 3–6 rapid flashes are fired at random brightness (60–220 out of 255), with random on-times of 15–60 ms and off-times of 10–35 ms. The LED then holds at full color for a random duration in `[wmin, wmax]` ms, then switches off for `[emin, emax]` ms before the next letter

### Randomised timing

All timing delays (on-time, off-time, space pause) use a configurable min–max range instead of a fixed value. A random value within the range is drawn for each letter, making the writing rhythm irregular and more organic — consistent with the aesthetic of the show.

### Web interface

Three pages are served directly by the ESP32 from LittleFS:

- **`/` → index.html** — textarea to compose a message, send button, scrollable history of the last 50 messages (stored in browser localStorage)
- **`/config.html`** — form to adjust all timing and blink parameters, saved persistently on the device
- **`/wifi.html`** — network selection (with automatic scan), credential input, and reset to Access Point

### Serial debug

Serial debug output (115200 baud) is controlled by a define in `stranger_things_lights.ino`:

```cpp
#define DEBUG 1    // enabled
//#define DEBUG 1  // disabled
```
