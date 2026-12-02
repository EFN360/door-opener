/*
  Tastenfeld-Test (ohne Bibliothek)

  Zeigt im Seriellen Monitor (115200), welche zwei Löcher vom Tastenfeld
  bei einem Tastendruck verbunden werden. Loch 1 bis 8 = so wie angeschlossen:
    Loch 1 -> IO27, Loch 2 -> IO25, Loch 3 -> IO32, Loch 4 -> IO4
    Loch 5 -> IO22, Loch 6 -> IO21, Loch 7 -> IO17, Loch 8 -> IO16

  Was du sehen solltest (wenn alles richtig steckt):
    Taste 1 -> Loch 1 <-> Loch 5
    Taste 2 -> Loch 1 <-> Loch 6
    Taste 3 -> Loch 1 <-> Loch 7
    Taste A -> Loch 1 <-> Loch 8
    Taste 4 -> Loch 2 <-> Loch 5
    Taste 7 -> Loch 3 <-> Loch 5
    Taste * -> Loch 4 <-> Loch 5
*/

const int pins[8] = {27, 25, 32, 4, 22, 21, 17, 16};
int letzteA = -1;
int letzteB = -1;

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println("Tastenfeld-Test: druecke eine Taste");
}

void loop() {
  int a = -1;
  int b = -1;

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

  if (a != -1 && (a != letzteA || b != letzteB)) {
    Serial.print("Taste gedrueckt: Loch ");
    Serial.print(a + 1);
    Serial.print(" <-> Loch ");
    Serial.println(b + 1);
  }
  letzteA = a;
  letzteB = b;
  delay(20);
}
