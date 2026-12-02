/*
  Tür-Öffner Test (ESP32 + Tastenfeld + 2 LEDs + Buzzer)

  Ablauf:
    - Zahlen eintippen, mit # bestätigen, mit * alles löschen
    - Passwort richtig: grüne LED 5 Sekunden an + 2x piep
    - Passwort falsch:  rote LED 5 Sekunden an
    - Powerbank fast leer: beide LEDs blinken + 3x piep (alle 50 Sekunden)

  Bibliothek (einmal installieren):
    Arduino IDE -> Sketch -> Bibliothek einbinden -> Bibliotheken verwalten
    -> "Keypad" von Mark Stanley, Alexander Brevig suchen und installieren

  Board in der Arduino IDE: "WEMOS D1 MINI ESP32"
    (wenn das Hochladen nicht klappt: "ESP32 Dev Module" probieren)

  ANSCHLUSS (GPIO-Nummern stehen auf der Rückseite vom ESP32, z.B. "IO18"):

    Tastenfeld (8 Kabel, so stecken lassen wie beim Lernprogramm getestet):
      Zeilen  1 bis 4 (1 2 3 A / 4 5 6 B / 7 8 9 C / * 0 # D): IO27, IO25, IO32, IO4
      Spalten 1 bis 4 (1 4 7 * / 2 5 8 0 / 3 6 9 # / A B C D): IO22, IO21, IO17, IO16

    Grüne LED:  IO18 -> 220 Ohm Widerstand -> langes Bein (+), kurzes Bein -> GND
    Rote LED:   IO19 -> 220 Ohm Widerstand -> langes Bein (+), kurzes Bein -> GND

    Buzzer:     "-" -> GND,  "S" -> IO23,  mittlerer Pin -> 3.3V

    Powerbank-Messung (Spannungsteiler):
      UCC (5V-Pin) -> 10k Widerstand -> Punkt A -> 10k Widerstand -> GND
      Punkt A -> IO35
      (Achtung: IO35 NIE direkt an 5V, nur über den Teiler!)

    Strom: Powerbank (USB-A) -> USB-Kabel -> USB-C Buchse vom ESP32
*/

#include <Keypad.h>

// ===== Einstellungen =====
const char PASSWORT[] = "1234";
const unsigned long LED_DAUER_MS = 5000;        // LED 5 Sekunden an
const float WARN_SPANNUNG = 4.6;                // Volt, darunter kommt die Warnung
const unsigned long MESS_INTERVALL_MS = 2000;   // alle 2 Sekunden messen
const unsigned long WARN_INTERVALL_MS = 50000;  // Warnung alle 50 Sekunden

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
String eingabe = "";
unsigned long ledAusZeit = 0;
unsigned long letzteMessung = 0;
unsigned long letzteWarnung = 0;
int zaehlerNiedrig = 0;
bool akkuNiedrig = false;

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

void pruefePasswort() {
  ledsAus();
  if (eingabe == PASSWORT) {
    Serial.println("Passwort richtig");
    digitalWrite(PIN_LED_GRUEN, HIGH);
    piep(150);
    delay(100);
    piep(150);
  } else {
    Serial.println("Passwort falsch");
    digitalWrite(PIN_LED_ROT, HIGH);
  }
  ledAusZeit = millis() + LED_DAUER_MS;
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_LED_GRUEN, OUTPUT);
  pinMode(PIN_LED_ROT, OUTPUT);
  pinMode(PIN_BUZZER, OUTPUT);
  analogSetPinAttenuation(PIN_MESSUNG, ADC_11db);
  ledsAus();
  digitalWrite(PIN_BUZZER, LOW);
  Serial.println("Bereit. Passwort eingeben, mit # bestaetigen.");
}

void loop() {
  unsigned long jetzt = millis();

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
      pruefePasswort();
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
