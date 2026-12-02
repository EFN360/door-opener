# Türöffner mit ESP32

Ein Türöffner-Prototyp mit ESP32. Man gibt einen Code am Tastenfeld ein oder öffnet die Tür per Handy über eine kleine Webseite im WLAN. Bei richtigem Code piept ein Buzzer zweimal und die grüne LED leuchtet, bei falschem Code leuchtet die rote LED. Später soll ein Relais den echten Türöffner schalten.

> **Status:** Prototyp, noch in Arbeit. Was schon auf echter Hardware getestet ist und was noch fehlt, steht unter [Projektstatus](#projektstatus).

## Inhalt

- [Funktionen](#funktionen)
- [Projektstatus](#projektstatus)
- [Teileliste](#teileliste)
- [Pinbelegung und Verkabelung](#pinbelegung-und-verkabelung)
- [Software einrichten](#software-einrichten)
- [Benutzung](#benutzung)
- [Powerbank-Warnung](#powerbank-warnung)
- [Projektstruktur](#projektstruktur)
- [Hilfsprogramme](#hilfsprogramme)
- [Simulation mit Wokwi](#simulation-mit-wokwi)
- [Fehlersuche](#fehlersuche)
- [Sicherheit](#sicherheit)
- [To-do](#to-do)

## Funktionen

- Code-Eingabe über ein 4x4-Tastenfeld (Standard-Code `1234`, bestätigen mit `#`, löschen mit `*`)
- Richtiger Code: grüne LED 5 Sekunden an und 2x Piep
- Falscher Code: rote LED 5 Sekunden an
- Webseite im WLAN: Code am Handy eingeben und die Tür öffnen (nach 3 falschen Codes 30 Sekunden gesperrt)
- Warnung, wenn die Spannung der Powerbank unter 4,6 V fällt (beide LEDs blinken, 3x Piep)
- Der Buzzer funktioniert mit aktivem und mit passivem Modul

## Projektstatus

| Teil | Stand |
|---|---|
| Tastenfeld (alle 16 Tasten) | getestet, funktioniert |
| Code-Prüfung und Buzzer | getestet, funktioniert |
| LEDs grün/rot | im Code vorhanden, noch nicht angeschlossen |
| WLAN-Webseite | Code geschrieben, noch nicht auf der Hardware getestet |
| Spannungsmessung der Powerbank | Code vorhanden, Spannungsteiler noch nicht gebaut |
| Relais für den echten Türöffner | noch nicht angeschlossen und nicht programmiert |
| Bluetooth | geplant |

## Teileliste

| Teil | Menge | Hinweis |
|---|---|---|
| ESP32-Board (ESP32-D, WLAN + Bluetooth, Beschriftung "HW-665C/D", USB-C) | 1 | Format wie D1 mini, Buchsenleisten auf der Rückseite |
| 4x4-Tastenfeld (Folientastatur) | 1 | 8 Anschlüsse |
| Buzzer-Modul | 1 | aktiv oder passiv, beides geht |
| LED rot und grün | je 1 | immer mit Vorwiderstand betreiben |
| Widerstand 220 Ω | 2 | für die LEDs |
| Widerstand 10 kΩ | 2 | für den Spannungsteiler der Powerbank-Messung |
| Relais-Modul 5 V (JQC-3FF-S-Z) | 1 | für später |
| Powerbank mit USB-A | 1 | Stromversorgung, 5 V |
| Jumper-Kabel | mehrere | Stift auf Stift, für Buzzer auch Stift auf Buchse |

## Pinbelegung und Verkabelung

Alle Pin-Namen stehen auf der **Rückseite** des ESP32. Die Buchsen sitzen dort in zwei Reihen pro Seite. In der Tabelle ist die Platine so gedreht, dass der USB-Anschluss unten ist.

| Teil | ESP32-Pin | Buchse (Rückseite, USB unten) |
|---|---|---|
| Tastenfeld Zeile 1 (Tasten 1 2 3 A) | IO27 | linke Außenreihe, 2. von oben |
| Tastenfeld Zeile 2 (4 5 6 B) | IO25 | linke Außenreihe, 3. von oben |
| Tastenfeld Zeile 3 (7 8 9 C) | IO32 | linke Außenreihe, 4. von oben |
| Tastenfeld Zeile 4 (\* 0 # D) | IO4 | linke Außenreihe, 6. von oben |
| Tastenfeld Spalte 1 (1 4 7 \*) | IO22 | linke Innenreihe, 3. von oben |
| Tastenfeld Spalte 2 (2 5 8 0) | IO21 | linke Innenreihe, 4. von oben |
| Tastenfeld Spalte 3 (3 6 9 #) | IO17 | linke Innenreihe, 5. von oben |
| Tastenfeld Spalte 4 (A B C D) | IO16 | linke Innenreihe, 6. von oben |
| Grüne LED | IO18 | rechte Innenreihe, 4. von oben |
| Rote LED | IO19 | rechte Innenreihe, 5. von oben |
| Buzzer `S` | IO23 | rechte Innenreihe, 6. von oben |
| Spannungsmessung | IO35 | rechte Außenreihe, 4. von oben |

Die Tastenfeld-Kabel hängen in dieser Reihenfolge am Stecker des Tastenfelds: Loch 1 bis 4 sind die Zeilen, Loch 5 bis 8 die Spalten (Loch 1 liegt auf der Seite der Tastenreihe 1, 4, 7, \*).

**Buzzer:** `-` an GND, `S` an IO23, der mittlere Pin an 3.3V.

**LEDs:** IO18 beziehungsweise IO19 über je einen 220-Ω-Widerstand an das lange Bein (+), das kurze Bein (−) an GND.

**Spannungsmessung der Powerbank:** Vom 5-V-Pin (`VCC`) über 10 kΩ zu einem Punkt A, von dort über weitere 10 kΩ an GND. Punkt A geht an IO35. IO35 darf nie direkt an 5 V.

**Wichtig bis der Spannungsteiler gebaut ist:** IO35 mit **3.3V** verbinden. Sonst liest der Pin einen Zufallswert, und die Powerbank-Warnung piept von selbst.

**Stromversorgung:** Powerbank (USB-A) mit USB-Kabel an die USB-C-Buchse des ESP32.

## Software einrichten

1. [Arduino IDE 2.x](https://www.arduino.cc/en/software) installieren (getestet mit 2.3.10).
2. Boardpaket **esp32 von Espressif Systems** installieren (Boards Manager, getestet mit 3.3.12). Das Paket "Arduino ESP32 Boards" ist nicht das richtige.
3. Bibliothek **Keypad** von Mark Stanley und Alexander Brevig installieren (Library Manager).
4. Board **WEMOS D1 MINI ESP32** wählen. Falls das Hochladen damit nicht klappt, **ESP32 Dev Module** nehmen.
5. Das passende Programm öffnen und hochladen (siehe [Projektstruktur](#projektstruktur)). Beim Hochladen hilft es manchmal, die BOOT-Taste gedrückt zu halten, wenn "Connecting..." hängen bleibt.
6. Seriellen Monitor mit 115200 Baud öffnen.

Die WLAN-Version braucht zusätzlich nichts, `WiFi`, `WebServer` und `ESPmDNS` sind beim ESP32-Paket dabei.

## Benutzung

**Am Tastenfeld:** Code `1234` eintippen und mit `#` bestätigen. Mit `*` löscht man die Eingabe. Den Code ändert man im Programm in der Zeile `const char PASSWORT[] = "1234";`.

**Per Handy (nur WLAN-Version):**

1. Oben im Programm bei `WLAN_NAME` das WLAN eintragen, bei offenem WLAN ohne Passwort bleibt `WLAN_PASSWORT` leer. Der ESP32 kann nur 2,4 GHz.
2. Hochladen und im Seriellen Monitor die IP-Adresse ablesen ("WLAN verbunden. IP-Adresse: …").
3. Mit dem Handy im selben WLAN diese IP im Browser öffnen, zum Beispiel `http://192.168.1.50`. Manchmal geht auch `http://tuer.local`.
4. Code eingeben und auf "Öffnen" tippen.

Zugangsdaten (WLAN-Passwort) gehören nicht ins öffentliche Repository. Vor dem Hochladen auf GitHub prüfen, dass nur der Beispielwert drinsteht.

## Powerbank-Warnung

Eine Powerbank liefert fast bis zum Schluss konstante 5 V und schaltet dann ab. Deshalb ist die Warnung eher spät, aber sie hilft, weil das Relais 5 V braucht und bei zu wenig Spannung nicht mehr sicher schaltet.

- Gemessen wird alle 2 Sekunden. Nach 3 niedrigen Werten in Folge gilt die Spannung als zu niedrig.
- Schwelle: `WARN_SPANNUNG = 4.6` (Volt).
- Warnung: beide LEDs blinken, 3x Piep, alle 50 Sekunden (`WARN_INTERVALL_MS`).
- Im Seriellen Monitor sieht man die gemessene Spannung. Den Schwellenwert am besten mit dem echten Aufbau prüfen und anpassen, manche Boards verlieren auf dem 5-V-Pin etwas Spannung.

## Projektstruktur

```
tuer-oeffner-esp32/
├── README.md
├── src/
│   ├── tuer_oeffner/            Version ohne WLAN (Tastenfeld, Buzzer, LEDs, Messung)
│   └── tuer_oeffner_wlan/       Version mit WLAN-Webseite
├── tools/
│   ├── tastenfeld_test/         zeigt, welche zwei Anschlüsse bei einer Taste verbunden sind
│   └── tastenfeld_lernen/       fragt alle 16 Tasten ab und gibt eine Liste aus
└── wokwi/
    ├── diagram.json             Verdrahtung für den Simulator
    └── libraries.txt            Bibliothek für den Simulator
```

Jedes Programm liegt in einem Ordner mit demselben Namen, damit die Arduino IDE es direkt öffnen kann.

## Hilfsprogramme

Die beiden Programme in `tools/` braucht man nur, wenn das Tastenfeld nicht wie erwartet reagiert. Sie nutzen keine Bibliothek und zeigen im Seriellen Monitor, welche Anschlüsse des Tastenfelds bei welcher Taste verbunden werden. Damit lässt sich auch bei einem anderen Tastenfeld die Zeilen- und Spaltenzuordnung herausfinden (Pins im Programm oben in der Liste `pins`).

## Simulation mit Wokwi

Man kann die Schaltung ohne Hardware im Browser auf [wokwi.com](https://wokwi.com) ausprobieren: neues ESP32-Projekt anlegen, `wokwi/diagram.json` und `wokwi/libraries.txt` einfügen und den Code aus `src/tuer_oeffner/` verwenden. Statt des Spannungsteilers hängt dort ein Potentiometer an IO35. Bluetooth und die Webseite vom Handy lassen sich in Wokwi nicht sinnvoll testen. Die Wokwi-Dateien sind noch nicht in einem echten Durchlauf geprüft.

## Fehlersuche

| Problem | Was helfen kann |
|---|---|
| Hochladen klappt nicht | Anderes USB-Kabel (viele sind nur Ladekabel), richtigen Port wählen, beim Hochladen BOOT-Taste halten |
| Eine Taste reagiert nicht | Kabel an Tastenfeld und ESP32 fest eindrücken, dann `tools/tastenfeld_test` laufen lassen |
| Es piept alle paar Sekunden von selbst | IO35 hängt in der Luft, mit 3.3V verbinden oder den Spannungsteiler bauen |
| Webseite nicht erreichbar | Handy im selben WLAN? Nur 2,4 GHz? Manche Firmen-WLANs trennen Geräte voneinander oder haben eine Anmeldeseite |
| Kein Ton | `S` am Buzzer an IO23? Der Code funktioniert mit aktivem und passivem Buzzer |

## Sicherheit

Das ist ein Lern- und Testprojekt und noch nicht für eine echte Tür gedacht.

- Der Code steht im Klartext im Programm.
- Die Webseite läuft ohne Verschlüsselung (HTTP). Jeder im selben WLAN kann den Datenverkehr mitlesen.
- Die Sperre nach 3 falschen Codes gilt nur für die Webseite, nicht für das Tastenfeld.
- Das Relais schaltet später nur den Türöffner. Netzspannung (230 V) nur mit Fachkenntnis oder durch eine Fachkraft anschließen.

## To-do

- [ ] LEDs mit 220-Ω-Widerständen anschließen und testen
- [ ] WLAN-Version auf der Hardware testen
- [ ] Spannungsteiler für die Powerbank bauen und Schwellenwert prüfen
- [ ] Ton bei falschem Code
- [ ] Relais anschließen und ansteuern
- [ ] Bluetooth-Funktion
- [ ] Code nicht fest im Programm speichern
- [ ] Lizenz festlegen

## Lizenz

Noch nicht festgelegt.
