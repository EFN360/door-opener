/*
  Tür-Öffner mit Tastenfeld + WLAN-Webseite (ESP32)

  Ablauf:
    - Tastenfeld: Zahlen eintippen, mit # bestätigen, mit * alles löschen
    - Handy: Webseite vom ESP32 öffnen, Code eingeben, auf "Öffnen" tippen
    - Code richtig: grüne LED 5 Sekunden an + 2x piep
    - Code falsch:  rote LED 5 Sekunden an
    - Webseite: nach 3 falschen Codes 30 Sekunden gesperrt
    - Powerbank fast leer: beide LEDs blinken + 3x piep (alle 50 Sekunden)

  Bibliothek (einmal installieren): "Keypad" von Mark Stanley, Alexander Brevig
  (WiFi, WebServer und ESPmDNS sind beim ESP32 schon dabei)

  ANSCHLUSS: genau wie vorher (siehe tuer_oeffner.ino)

  SO BENUTZT DU DIE WEBSEITE:
    1. WLAN_NAME (und falls nötig WLAN_PASSWORT) unten eintragen
       - ESP32 kann nur 2,4 GHz WLAN, kein 5 GHz
       - offenes WLAN ohne Passwort: WLAN_PASSWORT leer lassen ("")
    2. Hochladen, Seriellen Monitor öffnen (115200)
    3. Dort steht "WLAN verbunden. IP-Adresse: ..."
    4. Handy muss im SELBEN WLAN sein. Im Handy-Browser die IP eintippen,
       z.B. http://192.168.1.50 (oder http://tuer.local, geht nicht bei jedem Handy)
*/

#include <Keypad.h>
#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>

// ===== Einstellungen =====
const char* WLAN_NAME = "Wokwi-GUEST";  // <- morgen den Namen vom Firmen-WLAN eintragen
const char* WLAN_PASSWORT = "";         // <- leer = offenes WLAN

const char PASSWORT[] = "1234";
const unsigned long LED_DAUER_MS = 5000;        // LED 5 Sekunden an
const float WARN_SPANNUNG = 4.6;                // Volt, darunter kommt die Warnung
const unsigned long MESS_INTERVALL_MS = 2000;   // alle 2 Sekunden messen
const unsigned long WARN_INTERVALL_MS = 50000;  // Warnung alle 50 Sekunden
const unsigned long WLAN_PRUEF_MS = 10000;      // WLAN alle 10 Sekunden prüfen
const int WEB_MAX_FALSCH = 3;                   // so viele falsche Codes erlaubt
const unsigned long WEB_SPERRE_MS = 30000;      // danach 30 Sekunden gesperrt

// ===== Pins =====
const int PIN_LED_GRUEN = 18;
const int PIN_LED_ROT = 19;
const int PIN_BUZZER = 23;
const int PIN_MESSUNG = 35;

// ===== Tastenfeld =====
const byte ZEILEN = 4;
const byte SPALTEN = 4;
char tasten[ZEILEN][SPALTEN] = {
  {'1', '2', '3', 'A'},
  {'4', '5', '6', 'B'},
  {'7', '8', '9', 'C'},
  {'*', '0', '#', 'D'}
};
byte zeilenPins[ZEILEN] = {27, 25, 32, 4};
byte spaltenPins[SPALTEN] = {22, 21, 17, 16};
Keypad tastenfeld = Keypad(makeKeymap(tasten), zeilenPins, spaltenPins, ZEILEN, SPALTEN);

// ===== Variablen =====
WebServer server(80);
String eingabe = "";
unsigned long ledAusZeit = 0;
unsigned long letzteMessung = 0;
unsigned long letzteWarnung = 0;
unsigned long letzteWlanPruefung = 0;
int zaehlerNiedrig = 0;
bool akkuNiedrig = false;
bool wlanWarVerbunden = false;
int webFalsch = 0;
unsigned long webGesperrtBis = 0;

// Piepen: geht mit aktivem und mit passivem Buzzer
void piep(int dauerMs, int frequenz = 2000) {
  unsigned long halb = 500000UL / frequenz;  // halbe Schwingung in Mikrosekunden
  unsigned long ende = millis() + dauerMs;
  while (millis() < ende) {
    digitalWrite(PIN_BUZZER, HIGH);
    delayMicroseconds(halb);
    digitalWrite(PIN_BUZZER, LOW);
    delayMicroseconds(halb);
  }
}

// Spannung vom 5V-Pin messen (Teiler 10k/10k halbiert die Spannung)
float leseSpannung() {
  long summe = 0;
  for (int i = 0; i < 16; i++) {
    summe += analogReadMilliVolts(PIN_MESSUNG);
    delay(2);
  }
  float millivolt = summe / 16.0;
  return millivolt * 2.0 / 1000.0;
}

void ledsAus() {
  digitalWrite(PIN_LED_GRUEN, LOW);
  digitalWrite(PIN_LED_ROT, LOW);
}

// Prüft einen Code (vom Tastenfeld ODER von der Webseite).
// Richtig: grüne LED + 2x piep, falsch: rote LED. Gibt true zurück, wenn richtig.
// (Später kommt hier das Relais dazu.)
bool pruefeCode(const String& code) {
  ledsAus();
  bool richtig = (code == PASSWORT);
  if (richtig) {
    Serial.println("Code richtig");
    digitalWrite(PIN_LED_GRUEN, HIGH);
    piep(150);
    delay(100);
    piep(150);
  } else {
    Serial.println("Code falsch");
    digitalWrite(PIN_LED_ROT, HIGH);
  }
  ledAusZeit = millis() + LED_DAUER_MS;
  return richtig;
}

// ===== Webseite =====
String baueSeite(const String& meldung, bool ok) {
  String s = F("<!DOCTYPE html><html lang='de'><head><meta charset='utf-8'>"
               "<meta name='viewport' content='width=device-width,initial-scale=1'>"
               "<title>T&uuml;r</title><style>"
               "body{font-family:sans-serif;text-align:center;margin:0;padding:24px}"
               "input,button{font-size:22px;padding:14px;width:100%;max-width:320px;"
               "box-sizing:border-box;margin:8px 0}"
               ".ok{color:#1a7f37;font-size:22px}.fehler{color:#c62828;font-size:22px}"
               "</style></head><body><h1>T&uuml;r &ouml;ffnen</h1>"
               "<form method='POST' action='/open'>"
               "<input type='password' name='code' inputmode='numeric' "
               "placeholder='Code' autocomplete='off'><br>"
               "<button type='submit'>&Ouml;ffnen</button></form>");
  if (meldung.length() > 0) {
    s += "<p class='";
    s += ok ? "ok" : "fehler";
    s += "'>";
    s += meldung;
    s += "</p>";
  }
  s += "</body></html>";
  return s;
}

void seiteStart() {
  server.send(200, "text/html; charset=utf-8", baueSeite("", true));
}

void seiteOeffnen() {
  unsigned long jetzt = millis();

  // gesperrt nach zu vielen falschen Codes?
  if (webGesperrtBis != 0 && jetzt < webGesperrtBis) {
    int rest = (webGesperrtBis - jetzt) / 1000 + 1;
    String text = String("Zu viele falsche Codes. Bitte ") + String(rest) + " Sekunden warten.";
    server.send(200, "text/html; charset=utf-8", baueSeite(text, false));
    return;
  }

  String code = server.arg("code");
  Serial.println("Code von der Webseite bekommen");
  if (code.length() <= 12 && pruefeCode(code)) {
    webFalsch = 0;
    webGesperrtBis = 0;
    server.send(200, "text/html; charset=utf-8", baueSeite("T&uuml;r ge&ouml;ffnet!", true));
  } else {
    if (code.length() > 12) pruefeCode("");  // zu lang = falsch (rote LED)
    webFalsch++;
    if (webFalsch >= WEB_MAX_FALSCH) {
      webGesperrtBis = millis() + WEB_SPERRE_MS;
      webFalsch = 0;
    }
    server.send(200, "text/html; charset=utf-8", baueSeite("Falscher Code.", false));
  }
}

// ===== WLAN =====
void wlanPruefen() {
  if (WiFi.status() == WL_CONNECTED) {
    if (!wlanWarVerbunden) {
      wlanWarVerbunden = true;
      Serial.print("WLAN verbunden. IP-Adresse: ");
      Serial.println(WiFi.localIP());
      if (MDNS.begin("tuer")) {
        Serial.println("Auch erreichbar unter: http://tuer.local");
      }
    }
  } else {
    if (wlanWarVerbunden) {
      wlanWarVerbunden = false;
      Serial.println("WLAN-Verbindung weg");
    }
    WiFi.reconnect();  // nochmal versuchen
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_LED_GRUEN, OUTPUT);
  pinMode(PIN_LED_ROT, OUTPUT);
  pinMode(PIN_BUZZER, OUTPUT);
  analogSetPinAttenuation(PIN_MESSUNG, ADC_11db);
  ledsAus();
  digitalWrite(PIN_BUZZER, LOW);

  // WLAN starten
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  if (strlen(WLAN_PASSWORT) == 0) {
    WiFi.begin(WLAN_NAME);
  } else {
    WiFi.begin(WLAN_NAME, WLAN_PASSWORT);
  }
  Serial.print("Verbinde mit WLAN ");
  Serial.print(WLAN_NAME);
  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < 15000) {
    delay(300);
    Serial.print(".");
  }
  Serial.println();
  wlanPruefen();
  if (!wlanWarVerbunden) {
    Serial.println("Kein WLAN (noch). Das Tastenfeld geht trotzdem, ich versuche es weiter.");
  }

  // Webserver starten
  server.on("/", HTTP_GET, seiteStart);
  server.on("/open", HTTP_POST, seiteOeffnen);
  server.begin();

  Serial.println("Bereit. Code eingeben, mit # bestaetigen.");
}

void loop() {
  unsigned long jetzt = millis();

  // Webseite bedienen
  server.handleClient();

  // WLAN regelmäßig prüfen
  if (jetzt - letzteWlanPruefung >= WLAN_PRUEF_MS) {
    letzteWlanPruefung = jetzt;
    wlanPruefen();
  }

  // LEDs nach 5 Sekunden wieder ausschalten
  if (ledAusZeit != 0 && jetzt >= ledAusZeit) {
    ledsAus();
    ledAusZeit = 0;
  }

  // Tastenfeld lesen
  char taste = tastenfeld.getKey();
  if (taste) {
    Serial.print("Taste: ");
    Serial.println(taste);
    if (taste == '#') {
      pruefeCode(eingabe);
      eingabe = "";
    } else if (taste == '*') {
      eingabe = "";
      Serial.println("Eingabe geloescht");
    } else if (eingabe.length() < 12) {
      eingabe += taste;
    }
  }

  // Powerbank-Spannung messen
  if (jetzt - letzteMessung >= MESS_INTERVALL_MS) {
    letzteMessung = jetzt;
    float spannung = leseSpannung();
    Serial.print("Spannung: ");
    Serial.print(spannung);
    Serial.println(" V");
    if (spannung < WARN_SPANNUNG) {
      if (zaehlerNiedrig < 3) zaehlerNiedrig++;
    } else {
      zaehlerNiedrig = 0;  // ein guter Wert setzt alles zurück
    }
    akkuNiedrig = (zaehlerNiedrig >= 3);  // erst nach 3x niedrig hintereinander
  }

  // Warnung: beide LEDs blinken + 3x piep
  if (akkuNiedrig && ledAusZeit == 0 && jetzt - letzteWarnung >= WARN_INTERVALL_MS) {
    letzteWarnung = jetzt;
    for (int i = 0; i < 3; i++) {
      digitalWrite(PIN_LED_GRUEN, HIGH);
      digitalWrite(PIN_LED_ROT, HIGH);
      piep(150);
      ledsAus();
      delay(150);
    }
  }
}
