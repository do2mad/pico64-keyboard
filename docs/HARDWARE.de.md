# Hardware

*English version: [HARDWARE.md](HARDWARE.md)*

## So funktioniert es

Der C64 fragt seine Tastatur über CIA 1 ab:

1. Er schreibt `$DC00` (Port **A**, PA0–PA7) und zieht eine oder mehrere **Spalten** auf Low.
2. Ein paar Mikrosekunden später liest er `$DC01` (Port **B**, PB0–PB7). Jede gedrückte Taste in
   einer aktiven Spalte verbindet ihre **Zeile** mit dieser Spalte und zieht die PB-Leitung auf Low.

Der Pico macht genau das, was die Tastenschalter tun würden:

- **Kern 1** liest PA0–PA7 in einer engen Schleife und schlägt in einer Tabelle mit 256 Einträgen
  nach, welche PB-Leitungen bei diesem Spaltenmuster auf Low müssen. Reaktionszeit etwa 60–80 ns
  (9 Befehle bei 150 MHz, Code im RAM). Der C64 liest erst einige Mikrosekunden später.
- **Kern 0** erledigt Bluetooth (BTstack + Bluepad32): den Dienst für die App, Bluetooth-Tastaturen
  und Gamepads. Er hält jede Tastenänderung lange genug für das KERNAL (das alle 1/60 s abfragt) und
  baut bei jeder Änderung die Tabelle neu. Außerdem laufen dort das Texttippen, die USB-Konsole und
  der Kabeleingang für das CBM2 Keyboard.

**Joysticks** nutzen dieselben Leitungen: Port 1 = PB0–PB4, Port 2 = PA0–PA4 (hoch, runter, links,
rechts, Feuer); ein echter Joystick schließt sie einfach nach Masse kurz. Gamepad-Port 1 wird in
jeden Tabelleneintrag hineingeodert; für Port 2 zieht der Pico PA0–PA4 selbst auf Low – genau wie
ein Joystick in Port 2.

Weil die Tabelle **jedes** Spaltenmuster abdeckt, funktionieren auch Programme, die mehrere Spalten
gleichzeitig wählen (z. B. `$DC00 = 0` für „irgendeine Taste?“), und beliebig viele Tasten können
gleichzeitig gedrückt sein.

### Die eine Regel

Alle C64-Leitungen werden **nur nach Masse gezogen oder losgelassen** (Open-Drain): PB0–PB7 und
RESTORE für Tasten und Joystick 1, PA0–PA4 für Joystick 2. Der Pico treibt keine davon auf High.
So bleibt er verträglich mit der echten Tastatur, den Joystick-Ports (die dieselben Leitungen
nutzen) und der CIA – und es fließt kein Strom in den C64, wenn der C64 aus ist und der Pico über
USB versorgt wird.

## Warum der Pico 2 W

| Tatsache | Folge |
|---|---|
| RP2350: GPIO 0–25 sind **5-V-tolerant** (solange der Chip versorgt ist) | PA-Leitungen direkt lesbar, keine Pegelwandler |
| GPIO 26–29 (ADC) sind **nicht** 5-V-tolerant | dort nie etwas vom C64 anschließen |
| Beim Pico 2 W gehören GPIO 23, 24, 25 und 29 dem Funkmodul | frei und 5-V-tolerant: **GP0–GP22** |
| Absolutes Maximum 5,5 V je Pin | den C64 nur mit einem gesunden Netzteil betreiben |
| BTstack ist Teil des Pico SDK | derselbe Bluetooth-Stack wie beim BT-64, der Dienst ist kompatibel |

## Verdrahtung

![Verdrahtung](wiring.png)

Fertige Platine V2 mit Pinbelegung (J1 = Tastaturanschluss CN1 des C64, gleiche Pin-Nummern, Pin 1 unten):

![Pico64 Keyboard V2 mit Pinbelegung](../hardware/images/v2-pinout.de.jpg)

| C64 CN1 | Signal | Widerstand | Pico | Pico-Pin |
|---|---|---|---|---|
| 13 | PA0 | 100 Ω | GP0 | 1 |
| 19 | PA1 | 100 Ω | GP1 | 2 |
| 18 | PA2 | 100 Ω | GP2 | 4 |
| 17 | PA3 | 100 Ω | GP3 | 5 |
| 16 | PA4 | 100 Ω | GP4 | 6 |
| 15 | PA5 | 100 Ω | GP5 | 7 |
| 14 | PA6 | 100 Ω | GP6 | 9 |
| 20 | PA7 | 100 Ω | GP7 | 10 |
| 12 | PB0 | 100 Ω | GP8 | 11 |
| 11 | PB1 | 100 Ω | GP9 | 12 |
| 10 | PB2 | 100 Ω | GP10 | 14 |
| 5 | PB3 | 100 Ω | GP11 | 15 |
| 8 | PB4 | 100 Ω | GP12 | 16 |
| 7 | PB5 | 100 Ω | GP13 | 17 |
| 6 | PB6 | 100 Ω | GP14 | 19 |
| 9 | PB7 | 100 Ω | GP15 | 20 |
| 3 | RESTORE | 100 Ω | GP16 | 21 |
| 4 | +5 V | Schottky 1N5817 (Anode am C64) | VSYS | 39 |
| 1 | GND | – | GND | 38 (Platine V2: 18) |
| 2 | Kodierung (kein Pin) | | | |

**GND:** Alle GND-Pins des Pico sind auf dem Pico miteinander verbunden (3, 8, 13, 18, 23, 28, 33, 38),
jeder davon geht. Für Lochraster ist Pin 38 am bequemsten (neben VSYS), die **Platine V2** führt GND
über **Pin 18**.

Belegung von CN1 nach Ruud Baltissen („Commodore 64 keyboard connector and keyboard matrix“).
**Vor dem Löten mit dem Multimeter prüfen** – GND (1), +5 V (4) und RESTORE (3) sind leicht zu
messen, PA/PB per Durchgang zur CIA 1 (Pins 2–9 = PA0–PA7, 10–17 = PB0–PB7).

### Kabel zum CBM2 Keyboard (Platine V2, J3)

Das [CBM2 Keyboard](https://github.com/do2mad/cbm2-keyboard) (eine CBM-II-Tastatur am C64) wird
mit einem 4-poligen JST-XH-Kabel angeschlossen, 1:1 verdrahtet:

| J3 | Pico64 | CBM2 Keyboard |
|---|---|---|
| 1 | GP17 (Pin 22), UART0 RX, Pull-up | GP28 über 330 Ω – Daten, 115200 Baud |
| 2 | GND | GP22 – Kabel-Erkennung |
| 3 | VSYS (hinter D1) | → 1N5817 → VSYS – Strom vom C64 |
| 4 | GND | GND |

Protokoll: siehe [PROTOCOL.de.md](PROTOCOL.de.md#kabeleingang-cbm2-keyboard). Firmware ab 0.13.1.
Bei einem Adapter auf Lochraster lässt sich dieselbe Buchse nachrüsten.

### Kernal-Umschaltung, Reset und Hard-Reset (ab 0.15.0)

Freie Pins des Pico 2 W, auf der Platine V2 nicht herausgeführt – Drähte direkt an die Pins des Pico.
Alle **Open Drain** wie beim C64 selbst: auf Low gezogen oder frei, nie aktiv 5 V. GP18–GP22 sind
5-V-tolerant.

| Pico | GPIO | Signal | am C64 |
|---|---|---|---|
| Pin 24 | GP18 | **RESET** | z. B. User-Port Pin 3 oder Expansion-Port Pin C |
| Pin 25 | GP19 | **A13** | Kernal-Umschalter |
| Pin 26 | GP20 | **A14** | Kernal-Umschalter |
| Pin 27 | GP21 | **A15** | Kernal-Umschalter |
| Pin 29 | GP22 | **EXROM** | Expansion-Port **Pin 9** (obere Reihe) |

- Der **Kernal-Umschalter braucht eigene Pull-ups** auf A13–A15 (die meisten haben sie).
- **Kernal *n* = *n*-ter 8-KB-Block im EPROM**: Kernal 1 = A13–A15 Low, Kernal 8 = alle frei (High).
- **EXROM am Expansion-Port finden:** obere Reihe Pin 1–22, Pin 1 und 22 = GND, Pin 2 und 3 = +5 V –
  von der Seite mit +5 V auf Kontakt 2/3 bis zum 9. Kontakt zählen. Ohne Modul misst man dort etwa 5 V.
- Ab Werk aus (`!k1` bzw. CTRL + C= + F5 schaltet ein) – Bedienung siehe [README](../README.de.md#kernal-umschaltung-und-reset).
- Idee für eine spätere Platine: GP18–GP22 auf eine Stiftleiste führen.

Bis dahin: eine abgewinkelte Stiftleiste direkt an Pin 24–29 des Pico löten (Pin 28 = GND bleibt frei, im C64U kommt dort der Jumper zu Pin 29 drauf),
siehe rechts im [Foto der Platine](#verdrahtung).

### C64C: 28-Pin-Umschalter (ab 0.15.1)

Für den C64C (Board 250469): Platine **C64-Switchless-Multi-Kernal-27C256-adapter** von bwack,
Variante *shortboard* ([GitHub](https://github.com/bwack/C64-Switchless-Multi-Kernal-27C256-adapter)),
**ohne ATtiny85**. Die Drähte kommen in dessen Fassung:

| Pico | GPIO | Signal | ATtiny-Fassung |
|---|---|---|---|
| Pin 25 | GP19 | **A13** | Pin 3 |
| Pin 26 | GP20 | **A14** | Pin 2 |
| Pin 27 | GP21 | **A15** | Pin 6 |
| (GND) | – | GND | Pin 4 – nicht nötig, Masse kommt über den C64 |

- Pins 1, 5, 7 und 8 der Fassung bleiben frei. RESET wie oben über GP18, EXROM über GP22.
- Konsole **`!km7`** (wird gespeichert): 7 Kernals in Block 1–7 des W27C512, Block 0 = BASIC.
- Die Leitungen haben auf der Platine **keine Pull-ups**, nur die Vorwiderstände der RGB-LED an J4
  nach GND (1 kΩ, 3,3 kΩ, 560 Ω). Im C64C-Modus treibt der Pico64 sie deshalb aktiv mit 0 V / 3,3 V –
  ab dem Einschalten, auch bei ausgeschalteter Kernal-Funktion.
- **U2 nur als 74LS08 oder 74HCT08** – ein 74HC08 erkennt 3,3 V nicht sicher als High.
- Am C64C mit Board 250469 getestet (12.12.2026, mit 74HCT08).

Aufbau: Die drei Anschlüsse der ATtiny-Fassung (Pin 3, 2, 6) sind mit Drähten auf drei Stifte vorn
an der Platine geführt (rot A13, grün A14, gelb A15):

![bwack shortboard von oben, Drähte von der ATtiny-Fassung zu den Stiften A13–A15](../hardware/images/c64c-switch-top.jpg)

| Unterseite mit 74HCT08 (U2), ATtiny (U1) nicht bestückt | Leerplatinen: Kernal Switcher und C64 shortboard V1.0 |
|---|---|
| ![Unterseite mit U2](../hardware/images/c64c-switch-bottom.jpg) | ![Leerplatinen](../hardware/images/c64c-switch-bare.jpg) |

### C64 Ultimate (C64U) (ab 0.15.3)

Der Pico64 steckt auf dem Anschluss **„Keyboard“** des C64U-Mainboards. Dieselben Pins wie für die
Kernal-Umschaltung werden hier zu **Taster-Leitungen**:

| Pico | GPIO | Signal | am C64U |
|---|---|---|---|
| Pin 24 | GP18 | **FREEZE** | Taster-Anschluss P4 |
| Pin 25 | GP19 | **MENU** | Taster-Anschluss P4 |
| Pin 26 | GP20 | **RESET** | Taster-Anschluss P4, „right“ (wie beim Mad-Taster) |
| Pin 27 | GP21 | **POWER** | Einschalter-Leitung, **über eine Schottky-Diode** (s. u.) |
| Pin 28 | GND | Jumper | **Jumper Pin 28 – Pin 29** = C64U-Modus |
| Pin 29 | GP22 | Jumper | (EXROM wird im C64U nicht gebraucht) |

- Die Leitungen haben **3,3 V** und werden wie von einem Taster **nur nach GND gezogen**
  (Open Drain) – der Pico64 legt dort nie eine Spannung an. GND kommt über den Tastaturanschluss.
- **Einschalter (GP21):** Schottky-Diode (z. B. 1N5817, BAT43, BAT85), **Kathode (Ring) an GP21**,
  Anode an die Einschalter-Leitung. So kann der Pico64 die Leitung nur nach unten ziehen; Low ist dann
  etwa 0,2–0,3 V. Die Leitung hat auch bei ausgeschaltetem C64U 3,3 V – gemessen 3,19 V mit dem
  angeschlossenen (stromlosen) Pico, 3,28 V bei eingeschaltetem C64U, das Einschalten mit dem echten
  Taster geht weiter normal. Der Pico64 hält die Leitung zum Ausschalten 5 s auf Low.
- **Parallel** dürfen die echten Taster und der Mad-Taster angeschlossen bleiben. Der Mad-Taster
  ignoriert lange Drücke (> 1,5 s), die 5 s zum Ausschalten lösen bei ihm keinen Reset aus.
- **Jumper GP22 – GND:** wird beim Einschalten 100 µs mit dem internen Pull-up gelesen, danach ist der
  Pin wieder frei. Mit Jumper ist der C64U-Modus fest (kein Start als USB-Tastatur, kein C64C-Modus).
- Am C64U getestet (15./16.12.2026) mit Pico64 0.15.3 und C64 Keyboard Pico 0.2.16.

![Pico64 im C64 Ultimate auf dem Anschluss „Keyboard“](../hardware/images/c64u-overview.jpg)

| Jumper Pin 28–29 (rosa) und die Drähte an GP18–GP21 | Taster-Leitungen: Pico64 (rot, gelb, blau) zusammen mit den vorhandenen Tastern |
|---|---|
| ![Pico64 mit Jumper und Drähten](../hardware/images/c64u-pico64-jumper.jpg) | ![Taster-Leitungen am Mainboard](../hardware/images/c64u-button-wires.jpg) |

### Warum diese Widerstände

Alle 17 Widerstände sind **100 Ω**.

- **PA-Leitungen:** Der Pico liest sie und zieht PA0–PA4 für Joystick-Port 2 auf Low. Bis v0.9.1
  waren es 1 kΩ – gut zum Lesen, aber zu viel, um eine Leitung gegen den Pull-up der CIA weit genug
  herunterzuziehen (Joystick 2 ging nicht zuverlässig). Adapter mit 1 kΩ in PA funktionieren für
  die Tastatur und Joystick-Port 1 weiterhin. Prüfen: an einem Gamepad auf Port 2 „hoch“ halten
  und PA0 an CN1 Pin 13 messen – unter 0,4 V ist gut.
- **PB-Leitungen und RESTORE:** Schutz, aber klein genug, damit der Low-Pegel gegen die Pull-ups
  sicher unter der Eingangsschwelle der CIA bleibt (V<sub>IL</sub> max. 0,8 V). Die Pull-ups eines
  echten Brotkastens haben etwa 2,4 kΩ: mit 100 Ω geht die Leitung auf etwa 0,3 V herunter, mit den
  330 Ω des ersten Prototyps nur auf 0,69 V – zu knapp, manche kurzen Tastendrücke fehlten.
  Die Firmware treibt diese Pins mit 12 mA und nie auf High, daher reichen 100 Ω als Schutz.
  Prüfen: in der App eine Taste halten und die PB-Leitung an CN1 messen – unter 0,4 V ist gut.
- **Schottky-Diode:** Der Pico wird aus den +5 V des C64 versorgt. Ist zusätzlich USB angeschlossen,
  verhindert die Diode, dass der Pico den C64 über VSYS speist (VBUS→VSYS hat auf dem Pico-Board
  schon eine Diode).

Der Pico muss laufen, solange der C64 läuft (die 5-V-Toleranz braucht Versorgungsspannung) – die
Speisung aus dem C64 stellt das sicher.

## Stückliste

| Anzahl | Bauteil | Hinweis |
|---|---|---|
| 1 | Raspberry Pi Pico 2 W | mit Stiftleisten oder direkt aufgelötet |
| 17 | Widerstand 100 Ω | oder 2 × Widerstandsnetzwerk 8 × 100 Ω, isoliert (Bourns 4116R-1-101) + 1 Einzelwiderstand (RESTORE) |
| 1 | Schottky-Diode 1N5817 (oder BAT54 SMD) | |
| 1 | Buchsenleiste 1 × 20, 2,54 mm | kommt auf CN1 der Hauptplatine |
| 1 | Stiftleiste 1 × 20, 2,54 mm | für den Stecker des Tastaturkabels |
| 1 | JST-XH-Buchse 4-polig (optional) | Kabel zum CBM2 Keyboard |
| 1 | Platine (siehe unten) oder Lochraster | |

Materialkosten etwa 10–15 €.

## Mechanik

Der Adapter ist ein **Zwischenstecker**: Die Buchsenleiste sitzt auf CN1 der Hauptplatine, die
Stiftleiste darüber nimmt den Stecker des Tastaturkabels auf, alle 20 Leitungen sind 1:1 verbunden.
Der Pico greift die Leitungen über die Widerstände ab. Auf den Kodierplatz (Pin 2) achten, damit
das Tastaturkabel nicht verkehrt herum aufgesteckt werden kann.

Es gibt eine **Platine** (V2) – KiCad-Projekt, Gerber-Dateien, Stückliste und Fotos in
[../hardware/](../hardware/README.de.md): Der Pico sitzt oben auf, direkt aufgelötet oder mit
Leisten gesteckt, dazu die JST-XH-Buchse J3 für das CBM2 Keyboard. 47 × 68 mm.

## Testplan

1. **Ohne C64:** Firmware aufspielen, die LED blinkt, die USB-Konsole zeigt
   „Pico64 Keyboard v… starting“. Die App findet „Pico64“ und verbindet sich (LED leuchtet).
2. **Messen ohne C64:** GP8–GP15 dürfen nie aktiv High (3,3 V) sein – gegen GND messen, während
   in der App Tasten gedrückt werden.
3. **Im C64, zuerst nur Strom:** Adapter einstecken, C64 einschalten, die LED blinkt, die
   Originaltastatur tippt normal.
4. **USB-Konsole:** `print"hallo"` + RETURN eingeben → erscheint auf dem C64.
5. **App:** Tippen, SHIFT / C= / CTRL, RESTORE mit RUN/STOP, Zeichensatz umschalten, Textbausteine.
6. **Joysticks:** Joysticks an Port 1 und 2 funktionieren weiter, auch während die App verbunden ist.
7. **Bluetooth-Tastatur / Gamepad:** koppeln (siehe README), tippen, ein Spiel an Port 2 spielen,
   mit L1 + R1 das Gamepad auf Port 1 wechseln.
8. **CBM2 Keyboard (V2):** Kabel einstecken, die LED des CBM2 Keyboards blitzt alle 4 s,
   C= + F10 auf der CBM-II-Tastatur tippt dessen Version.
9. **Spiele:** ein paar Spiele mit Tastatursteuerung, auch solche, die mehrere Spalten gleichzeitig abfragen.

## Bekannte Einschränkungen / Ideen

- **Kopplung / Erlaubnisliste:** Wie bei der BT-64-Erweiterung kann sich jeder in Reichweite mit
  der App verbinden.
- **Joystick in der App:** Die Joystick-Nachbildung ist da (Gamepads nutzen sie) – eine
  Joystick-Ansicht in der App wäre fast geschenkt.
- **Beim Koppeln:** Wird ein neues Bluetooth-Gerät gekoppelt, schreibt der Pico den Schlüssel in
  den Flash, und Kern 1 pausiert einige Millisekunden – in diesem Moment gehaltene Tasten können
  kurz falsch ankommen. (Beim Speichern eigener Einstellungen gibt die Firmware ab 0.15.0 vorher alle
  Tasten frei – gehaltene Tasten hatten dabei den C64 zum Absturz gebracht.)
- **Paddles / Maus:** nicht unterstützt (sie brauchen die analogen POT-Leitungen, die nicht an CN1 liegen).
