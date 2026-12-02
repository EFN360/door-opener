/*
  Tastenfeld lernen (ohne Bibliothek)

  Das Programm fragt nacheinander alle 16 Tasten ab und merkt sich,
  welche zwei Löcher vom Tastenfeld dabei verbunden werden.
  Am Ende steht eine Liste im Seriellen Monitor (115200).

  Anschluss wie bisher:
    Loch 1 -> IO27, Loch 2 -> IO25, Loch 3 -> IO32, Loch 4 -> IO4
    Loch 5 -> IO22, Loch 6 -> IO21, Loch 7 -> IO17, Loch 8 -> IO16

  Bedienung:
    - Wenn "Druecke Taste X" steht, die Taste X einmal drücken und loslassen
    - Passiert bei einer Taste nichts, im Seriellen Monitor oben in das Feld
      irgendein Zeichen eintippen und Enter drücken -> Taste wird übersprungen
*/

const int pins[8] = {27, 25, 32, 4, 22, 21, 17, 16};
const char namen[16] = {'1', '2', '3', 'A', '4', '5', '6', 'B',
                        '7', '8', '9', 'C', '*', '0', '#', 'D'};
int ergA[16];
int ergB[16];
int aktuell = 0;
bool gefragt = false;
unsigned long frageZeit = 0;
const unsigned long WARTEZEIT_MS = 10000;  // nach 10 Sekunden ohne Tastendruck geht es weiter

// Sucht zwei verbundene Löcher. Gibt true zurück, wenn eine Taste gedrückt ist.
bool leseKontakt(int &a, int &b) {
  a = -1;
  b = -1;
  for (int i = 0; i < 8; i++) {
    for (int k = 0; k < 8; k++) pinMode(pins[k], INPUT_PULLUP);
    pinMode(pins[i], OUTPUT);
    digitalWrite(pins[i], LOW);
    delayMicroseconds(100);
    for (int j = i + 1; j < 8; j++) {
      if (digitalRead(pins[j]) == LOW && a == -1) {
        a = i;
        b = j;
      }
    }
  }
  for (int k = 0; k < 8; k++) pinMode(pins[k], INPUT_PULLUP);
  return a != -1;
}

void setup() {
  Serial.begin(115200);
  delay(800);
  Serial.println();
  Serial.println("=== Tastenfeld lernen ===");
}

void loop() {
  if (aktuell == 16) {
    Serial.println();
    Serial.println("=== FERTIG. Bitte dieses Foto schicken: ===");
    for (int n = 0; n < 16; n++) {
      Serial.print("Taste ");
      Serial.print(namen[n]);
      Serial.print(" = ");
      if (ergA[n] == 0) {
        Serial.println("nicht erkannt");
      } else {
        Serial.print("Loch ");
        Serial.print(ergA[n]);
        Serial.print(" + Loch ");
        Serial.println(ergB[n]);
      }
    }
    aktuell = 17;
  }
  if (aktuell >= 16) {
    delay(200);
    return;
  }

  if (!gefragt) {
    Serial.print("Druecke Taste ");
    Serial.println(namen[aktuell]);
    gefragt = true;
    frageZeit = millis();
  }

  int a, b;
  if (leseKontakt(a, b)) {
    delay(40);
    int a2, b2;
    if (leseKontakt(a2, b2) && a2 == a && b2 == b) {
      ergA[aktuell] = a + 1;
      ergB[aktuell] = b + 1;
      Serial.print("  gemerkt: Loch ");
      Serial.print(a + 1);
      Serial.print(" + Loch ");
      Serial.println(b + 1);
      while (leseKontakt(a2, b2)) delay(20);  // warten bis losgelassen
      delay(150);
      aktuell++;
      gefragt = false;
    }
  }

  if (Serial.available() || (gefragt && millis() - frageZeit > WARTEZEIT_MS)) {
    while (Serial.available()) Serial.read();
    ergA[aktuell] = 0;
    ergB[aktuell] = 0;
    Serial.println("  uebersprungen");
    aktuell++;
    gefragt = false;
  }
  delay(10);
}
