/*
  Door Opener - Combined version (ESP32 + keypad + LEDs + buzzer + relay)

  One sketch, two ways to open the door:

  - PHONE: open the local web page and tap the big "Open door" button.
  - KEYPAD: type a code on the 4x4 keypad and confirm with '#'.

  Codes the keypad accepts:
  - FIXED_CODE (default "2222") always works - great for testing.
  - the one-time code shown on the web page (press "New code" to change it).

  LED behavior:
  - IDLE (locked / not spinning) : red LED SOLID on, green off.
  - WRONG code on the keypad   : red LED BLINKS for a moment, then back to solid red.
  - RIGHT code / tap-open      : green LED on (red off) for a few seconds, relay trips.

  Relay ("tongling" module, IN on IO26) trips for DOOR_OPEN_TIME_MS, then auto-releases.

  Config: edit only the values in the "===== SETTINGS =====" block below.
  Every option is clearly named and in the order you're most likely to use it.
*/

#include <Keypad.h>
#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>

// ======================= SETTINGS =======================
// ---- WiFi (your network) ----
const char* WIFI_NAME = "";                // example: "MyHomeWifi"  (2.4 GHz only)
const char* WIFI_PASSWORD = "";            // leave "" if the WiFi has no password

// ---- Code the keypad always accepts (testing) ----
const char* FIXED_CODE = "2222";           // "" disables the fixed code

// ---- Optional PIN asked on the web page ----
const char* PAGE_PIN = "";                 // "" = one-tap open, no PIN asked on the page

// ---- Timing ----
const unsigned long DOOR_OPEN_TIME_MS = 5000;   // relay trips / motor spins for 5 s, then releases
const unsigned long GREEN_ON_MS = 5000;         // how long the green LED stays on after opening
const int BLINK_COUNT = 6;                      // red blinks (on/off) on a wrong code

// ---- Security / lockout ----
const int MAX_WRONG_TRIES = 3;                  // wrong codes allowed before a lockout
const unsigned long LOCKOUT_MS = 30000;         // how long the keypad/page is blocked (30 s)

// ---- One-time code ----
const unsigned long CODE_TTL_MS = 60000;        // a generated code is valid for 60 s
const int CODE_LENGTH = 4;                      // how many digits a generated code has

// ======================= PINS =======================
// Names are printed on the back of the ESP32 (e.g. "IO18"). Order of use.
const int PIN_LED_GREEN = 18;   // green LED -> 220 ohm -> long leg (+), short leg to GND
const int PIN_LED_RED = 19;     // red LED   -> 220 ohm -> long leg (+), short leg to GND
const int PIN_BUZZER = 23;      // buzzer: '-' to GND, 'S' to this pin, middle to 3.3V
const int PIN_RELAY = 26;       // relay "tongling": VCC->board VCC (~5V), GND->GND, IN->IO26

// Relay trigger level. true = active HIGH (IN high energizes), false = active LOW.
// Many cheap relay modules are ACTIVE LOW -> change to false if it does not trigger.
const bool RELAY_ACTIVE_HIGH = true;

// ---- Keypad rows / columns (matches the membrane keypad) ----
const byte KEYPAD_ROWS = 4;
const byte KEYPAD_COLS = 4;
char keymap[KEYPAD_ROWS][KEYPAD_COLS] = {
  {'1', '2', '3', 'A'},
  {'4', '5', '6', 'B'},
  {'7', '8', '9', 'C'},
  {'*', '0', '#', 'D'}
};
byte rowPins[KEYPAD_ROWS] = {27, 25, 32, 4};      // row 1-4
// Original layout: col 1 (1 4 7 *) -> IO22, col 4 (A B C D) -> IO16.
byte colPins[KEYPAD_COLS] = {22, 21, 17, 16};
Keypad keypad = Keypad(makeKeymap(keymap), rowPins, colPins, KEYPAD_ROWS, KEYPAD_COLS);

// ======================= VARIABLES =======================
WebServer server(80);

// LED states
const int LED_IDLE = 0;    // red solid (locked)
const int LED_OPEN = 1;    // green on (opened) for GREEN_ON_MS
const int LED_BLINK = 2;   // red blinking (wrong code)
int ledState = LED_IDLE;
unsigned long greenOffAt = 0;
int blinkRemaining = 0;
unsigned long lastBlinkAt = 0;

// Relay
unsigned long relayOffAt = 0;

// Keypad / lockout
String keypadInput = "";
String oneTimeCode = "";
unsigned long codeGeneratedAt = 0;
unsigned long inputLockedUntil = 0;
int wrongTries = 0;

// ======================= HELPERS =======================

// Short beep. Works with active or passive buzzer.
void beep(int ms) {
  digitalWrite(PIN_BUZZER, HIGH);
  delay(ms);
  digitalWrite(PIN_BUZZER, LOW);
}

void relayActive() {
  digitalWrite(PIN_RELAY, RELAY_ACTIVE_HIGH ? HIGH : LOW);
}

void relayInactive() {
  digitalWrite(PIN_RELAY, RELAY_ACTIVE_HIGH ? LOW : HIGH);
}

// Called continuously: keeps the LEDs in the correct state.
void updateLeds() {
  unsigned long now = millis();
  switch (ledState) {
    case LED_OPEN:
      digitalWrite(PIN_LED_GREEN, HIGH);
      digitalWrite(PIN_LED_RED, LOW);
      if (now >= greenOffAt) {
        ledState = LED_IDLE;
      }
      break;
    case LED_BLINK:
      if (now - lastBlinkAt >= 180) {
        lastBlinkAt = now;
        blinkRemaining--;
        digitalWrite(PIN_LED_GREEN, LOW);
        digitalWrite(PIN_LED_RED, (blinkRemaining % 2 == 0) ? HIGH : LOW);
        if (blinkRemaining <= 0) {
          ledState = LED_IDLE;
        }
      }
      break;
    case LED_IDLE:
    default:
      digitalWrite(PIN_LED_GREEN, LOW);
      digitalWrite(PIN_LED_RED, HIGH);   // solid red = locked / idle
      break;
  }
}

// Opens the door: green LED + 2 beeps + relay trips for DOOR_OPEN_TIME_MS.
void openDoor(bool fromWeb) {
  wrongTries = 0;
  inputLockedUntil = 0;

  ledState = LED_OPEN;
  greenOffAt = millis() + GREEN_ON_MS;

  beep(120);
  delay(100);
  beep(120);

  relayActive();
  relayOffAt = millis() + DOOR_OPEN_TIME_MS;

  Serial.println("Door opened (" + String(fromWeb ? "web" : "keypad")
                 + "), relay ON for " + String(DOOR_OPEN_TIME_MS) + " ms.");
}

// Wrong code: red blinks a few times, then back to solid (idle) red.
void rejectCode(bool fromWeb) {
  wrongTries++;
  if (wrongTries >= MAX_WRONG_TRIES) {
    wrongTries = 0;
    inputLockedUntil = millis() + LOCKOUT_MS;
    Serial.println("Lockout for " + String(LOCKOUT_MS) + " ms.");
  }
  ledState = LED_BLINK;
  blinkRemaining = BLINK_COUNT * 2;
  lastBlinkAt = millis();
  Serial.println("Wrong code (" + String(fromWeb ? "web" : "keypad") + ").");
}

// Check a code that came from the KEYPAD.
void checkKeypadCode() {
  bool okFixed = (strlen(FIXED_CODE) > 0) && (keypadInput == FIXED_CODE);
  bool okWeb = (millis() - codeGeneratedAt) < CODE_TTL_MS
               && keypadInput == oneTimeCode
               && oneTimeCode.length() > 0;
  if (keypadInput.length() > 0 && (okFixed || okWeb)) {
    openDoor(false);
  } else {
    rejectCode(false);
  }
  keypadInput = "";
}

// ======================= WEB PAGES =======================

String buildPage(String message, bool isError) {
  bool locked = (inputLockedUntil != 0 && millis() < inputLockedUntil);

  String s = F("<!DOCTYPE html><html lang='en'><head><meta charset='utf-8'>"
               "<meta name='viewport' content='width=device-width,initial-scale=1'>"
               "<title>Door Opener</title><style>"
               "body{font-family:sans-serif;text-align:center;margin:0;padding:24px}"
               "input,button{font-size:22px;padding:14px;width:100%;max-width:320px;"
               "box-sizing:border-box;margin:8px 0}"
               ".open{font-size:26px;font-weight:bold;background:#1a7f37;color:#fff;"
               "border:none;border-radius:10px;cursor:pointer}"
               ".code{font-size:48px;font-weight:bold;letter-spacing:6px;color:#1a7f37}"
               ".msg{font-size:20px}.err{color:#c62828}.ok{color:#1a7f37}"
               "</style></head><body><h1>Door Opener</h1>");

  if (locked) {
    int wait = (inputLockedUntil - millis()) / 1000 + 1;
    s += "<p class='msg err'>Locked. Try again in " + String(wait) + " s.</p>";
  } else {
    // Tap-to-open button (with optional page PIN).
    s += "<form method='POST' action='/open'>";
    if (strlen(PAGE_PIN) > 0) {
      s += "<input type='password' name='pin' inputmode='numeric' "
           "placeholder='PIN' autocomplete='off'><br>";
    }
    s += "<button class='open' type='submit'>Open door</button></form>";

    // One-time code for the keypad.
    s += "<hr><p>Or type this code on the keypad:</p>"
         "<p class='code'>" + oneTimeCode + "</p>"
         "<form method='POST' action='/new'>"
         "<button type='submit'>New code</button></form>";
  }

  if (message.length() > 0) {
    s += "<p class='msg " + String(isError ? "err" : "ok") + "'>" + message + "</p>";
  }
  s += "</body></html>";
  return s;
}

void handleRoot() {
  if (oneTimeCode.length() == 0) {
    oneTimeCode = "";
    for (int i = 0; i < CODE_LENGTH; i++) oneTimeCode += String(random(0, 10));
    codeGeneratedAt = millis();
  }
  server.send(200, "text/html; charset=utf-8", buildPage("", false));
}

void handleNew() {
  oneTimeCode = "";
  for (int i = 0; i < CODE_LENGTH; i++) oneTimeCode += String(random(0, 10));
  codeGeneratedAt = millis();
  server.send(200, "text/html; charset=utf-8", buildPage("New code generated.", false));
}

void handleOpen() {
  unsigned long now = millis();

  if (inputLockedUntil != 0 && now < inputLockedUntil) {
    server.send(200, "text/html; charset=utf-8", buildPage("Locked.", true));
    return;
  }

  if (strlen(PAGE_PIN) > 0 && server.arg("pin") != PAGE_PIN) {
    rejectCode(true);
    server.send(200, "text/html; charset=utf-8", buildPage("Wrong PIN.", true));
    return;
  }

  openDoor(true);
  server.send(200, "text/html; charset=utf-8", buildPage("Door opened!", false));
}

// ======================= SETUP =======================
void setup() {
  Serial.begin(115200);

  pinMode(PIN_LED_GREEN, OUTPUT);
  pinMode(PIN_LED_RED, OUTPUT);
  pinMode(PIN_BUZZER, OUTPUT);
  pinMode(PIN_RELAY, OUTPUT);
  relayInactive();

  randomSeed(esp_random());

  // ---- WiFi ----
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  if (strlen(WIFI_PASSWORD) == 0) {
    WiFi.begin(WIFI_NAME);
  } else {
    WiFi.begin(WIFI_NAME, WIFI_PASSWORD);
  }
  Serial.print("Connecting to WiFi: ");
  Serial.print(WIFI_NAME);
  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < 15000) {
    delay(300);
    Serial.print(".");
  }
  Serial.println();
  if (WiFi.status() == WL_CONNECTED) {
    Serial.print("WiFi connected. IP: http://");
    Serial.println(WiFi.localIP());
    if (MDNS.begin("door")) {
      Serial.println("Also at: http://door.local");
    }
  } else {
    Serial.println("No WiFi yet. Keypad still works; web page won't work until connected.");
  }

  // ---- Web server ----
  server.on("/", HTTP_GET, handleRoot);
  server.on("/open", HTTP_POST, handleOpen);
  server.on("/new", HTTP_POST, handleNew);
  server.begin();

  ledState = LED_IDLE;
  Serial.println("Ready. Fixed code " + String(strlen(FIXED_CODE) > 0 ? FIXED_CODE : "(none)")
                 + " + keypad #, or tap 'Open door' on the page.");
}

// ======================= LOOP =======================
void loop() {
  server.handleClient();
  updateLeds();

  // Auto-release the relay after DOOR_OPEN_TIME_MS.
  if (relayOffAt != 0 && millis() >= relayOffAt) {
    relayInactive();
    relayOffAt = 0;
    Serial.println("Relay released (motor stopped / locked again).");
  }

  // ---- Keypad (blocked during lockout only) ----
  if (inputLockedUntil == 0 || millis() >= inputLockedUntil) {
    char key = keypad.getKey();
    if (key) {
      Serial.print("Key: ");
      Serial.println(key);
      if (key == '#') {
        checkKeypadCode();
      } else if (key == '*') {
        keypadInput = "";
        Serial.println("Input cleared.");
      } else if (keypadInput.length() < 12) {
        keypadInput += key;
      }
    }
  }
}
