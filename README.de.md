# Pico64 Keyboard

*English version: [README.md](README.md)*

Ein kleiner Adapter, der aus einem **Raspberry Pi Pico 2 W** eine kabellose Tastatur- und
Joystick-Schnittstelle für den **Commodore 64** macht – bedient vom Handy mit der
[Blue-64-Keyboard-App](https://github.com/do2mad/blue64-keyboard-ios) (iPhone und Android),
mit einer **Bluetooth-Tastatur** oder einem **Bluetooth-Gamepad** (z. B. 8BitDo).

**App bekommen:** iPhone – [TestFlight-Beta](https://testflight.apple.com/join/jEn4tsP7) · Android – [APK im neuesten Release](https://github.com/do2mad/blue64-keyboard-ios/releases/latest)

Der Pico wird zwischen C64-Mainboard und Tastaturkabel gesteckt und bildet die Tastaturmatrix in
Software nach. Außer dem Pico braucht es nur **17 Widerstände und eine Diode** – keine
Pegelwandler und kein Koppelfeld-Chip, denn GPIO 0–25 des RP2350 sind 5-V-tolerant.
Originaltastatur und Joysticks funktionieren weiter.

![Pico64 Keyboard V2 mit Pinbelegung](hardware/images/v2-pinout.de.jpg)

*Platine V2 mit Pinbelegung – Einbau, Kernal-Umschalter und C64U siehe [docs/HARDWARE.de.md](docs/HARDWARE.de.md).*

![Verdrahtung](docs/wiring.png)

## Funktionen

- Bildet die komplette 8×8-Tastaturmatrix plus RESTORE nach – beliebig viele Tasten gleichzeitig
- Reagiert sehr schnell auf jede Spalte, die der C64 auswählt (Kern 1 arbeitet mit einer
  Tabelle aus dem RAM) – auch Programme, die mehrere Spalten gleichzeitig abfragen, funktionieren
- **Beide Richtungen** (ab 0.14.0, ab Werk an): auch Programme, die die Tastatur „rückwärts“
  abfragen (Zeilen treiben, Spalten lesen), sehen die Tasten von App, Bluetooth-Tastatur und
  CBM2 Keyboard – z. B. **Bruce Lee** (F3/F5/F7 im Titelbild). Getestet mit Bruce Lee, BASIC und dem
  Menü der **1541 Ultimate-II+**. Notaus in der USB-Konsole: `!r0` (wird gespeichert)
- Derselbe Bluetooth-LE-Dienst wie die BT-64-/Blue-64-Firmware mit BLE-Tastaturdienst –
  die Blue-64-Keyboard-App funktioniert unverändert (der Pico heißt dort **Pico64**)
- Texte und kurze BASIC-Listings aus der App tippen lassen (Textbausteine)
- **Bluetooth-Tastaturen** (Classic und BLE) – deutsches QWERTZ-Layout wird so getippt, wie es
  aufgedruckt ist, oder positionsgleich für Spiele (F10 schaltet um)
- **Bluetooth-Gamepads** (8BitDo, Xbox, PlayStation, Switch und viele mehr, über
  [Bluepad32](https://github.com/ricardoquesada/bluepad32)) als **Joystick in Port 1 oder 2**
- App, Tastatur und Gamepads gleichzeitig nutzbar; **zwei App-Geräte** (z. B. iPhone und iPad) zugleich
- **CBM-II-Tastatur** per Kabel oder Bluetooth mit dem Adapter [CBM2 Keyboard](https://github.com/do2mad/cbm2-keyboard) (ab 0.13.1, Buchse J3 auf der Platine V2)
- **Kernal-Umschaltung und Reset** (ab 0.15.0, ab Werk aus): bis zu 8 Kernals über A13–A15 eines
  Kernal-Umschalters, Reset und Hard-Reset (mit EXROM) – mit **RESTORE + 1 … 8** bzw. RESTORE lange
  halten, auch auf der **echten C64-Tastatur** (siehe [unten](#kernal-umschaltung-und-reset)); ab
  0.15.1 auch der **28-Pin-Umschalter für den C64C** (Board 250469, 7 Kernals)
- **C64 Ultimate** (ab 0.15.2): der Pico64 am Tastaturanschluss des C64U, parallel zu dessen
  Tastatur – **RESTORE + M / F / P** = Menü / Freeze / Ausschalten, RESTORE 2 s = Reset (siehe
  [unten](#c64-ultimate-c64u-ab-0152))
- **Makros auf CTRL + F1 … F8** (ab 0.15.1): auf der Tastatur aufnehmen und abspielen, auch auf der
  echten C64-Tastatur (siehe [unten](#makros-auf-ctrl--f1--f8))
- USB-Tastatur ohne C64: die echte C64-Tastatur am Mac, PC oder MiSTer
- USB-Konsole: jede im Terminal eingegebene Zeile wird auf dem C64 getippt, dazu ein Tasten-Protokoll zur Fehlersuche
- Stromversorgung aus dem C64

## Stand

**v0.15.2 – funktioniert.** An einem Brotkasten-C64 mit iPhone und Android-Handy,
Bluetooth-Tastaturen, Gamepads und dem CBM2 Keyboard getestet. **Platine V2** mit dem Pico oben
drauf (aufgelötet oder gesteckt) und der Buchse für das CBM2 Keyboard – KiCad-Projekt,
Gerber-Dateien, Stückliste und Fotos in [hardware/](hardware/README.de.md). Bluetooth-Tastatur und
-Gamepad müssen noch mit mehr Geräten getestet werden.

> **Hardware-Änderung in v0.10:** alle 17 Widerstände sind jetzt 100 Ω (PA0–PA7 waren 1 kΩ).
> Joystick-Port 2 braucht das – alles andere geht auch mit den alten Werten. Siehe [docs/HARDWARE.de.md](docs/HARDWARE.de.md).

## Loslegen

1. **Adapter bauen** – Platine (KiCad-Projekt, Gerber-Dateien, Stückliste): [hardware/](hardware/README.de.md);
   Verdrahtung und Sicherheitshinweise, auch für Lochraster: [docs/HARDWARE.de.md](docs/HARDWARE.de.md).
   Die Belegung von CN1 am eigenen C64 vor dem Löten mit dem Multimeter prüfen.
2. **Firmware aufspielen** – am einfachsten auf der [Flash-Seite](https://1mhz.de/Pico64/) direkt aus
   Chrome oder Edge. Oder: BOOTSEL gedrückt halten, Pico per USB an den Rechner, die Datei
   `pico64-keyboard-vX.Y.Z.uf2` aus dem [neuesten Release](https://github.com/do2mad/pico64-keyboard/releases/latest)
   auf das Laufwerk `RP2350` ziehen. Dabei den Pico **nicht** im laufenden C64 stecken lassen.
3. **Einstecken** zwischen CN1 und Tastaturkabel, C64 einschalten – die LED am Pico blinkt
   (noch nichts verbunden).
4. **Mit der App verbinden** – [Blue-64 Keyboard](https://github.com/do2mad/blue64-keyboard-ios)
   findet den Pico selbst, die LED leuchtet dauerhaft, solange verbunden.
5. **Oder Bluetooth-Tastatur / Gamepad koppeln** – siehe unten.

Firmware selbst bauen: [docs/BUILDING.de.md](docs/BUILDING.de.md). Bluetooth- und Kabelprotokoll: [docs/PROTOCOL.de.md](docs/PROTOCOL.de.md).

## Bluetooth-Tastatur und Gamepad

Der Pico sucht ständig nach Tastaturen und Gamepads. Zum Koppeln das Gerät in den Pairing-Modus
bringen – es verbindet sich nach ein paar Sekunden von selbst (keine PIN, keine App nötig).
Gekoppelte Geräte verbinden sich beim Einschalten automatisch wieder. Bis zu 4 Bluetooth-Verbindungen
gleichzeitig (Apps, Tastaturen und Gamepads zusammen).

- **Tastatur:** meist die Bluetooth-/Pairing-Taste (oder Fn + Kanaltaste) 3 s halten, siehe
  Anleitung der Tastatur. Fragt die Tastatur nach einem Code: `0000` und Enter tippen.
- **8BitDo-Gamepads:** im **Android-/D-Input-Modus** einschalten (viele Modelle: **B + Start**
  halten) oder im **Switch-Modus** (**Y + Start**), dann die Pair-Taste 3 s halten. Die Modi
  unterscheiden sich je nach Modell – siehe 8BitDo-Anleitung und die
  [Bluepad32-Liste unterstützter Controller](https://bluepad32.readthedocs.io/).
- **Andere Gamepads** (Xbox, PlayStation, Switch Pro …): normaler Pairing-Modus.

### Tastaturbelegung

Zwei Modi, **F10** schaltet um (die USB-Konsole zeigt den aktuellen Modus):

| Modus | Wirkung |
|---|---|
| **Symbolisch** (Standard) | Tippt, was auf der **deutschen** Tastatur steht: Shift+0 ergibt `=`, Shift+2 `"`, AltGr+Q `@`, Z und Y an der richtigen Stelle. Zeichen, die der C64 nicht hat (ä ö ü ß € …), werden ignoriert. |
| **Positionsgleich** | Jede Taste wirkt wie die C64-Taste an derselben Stelle, SHIFT bleibt SHIFT – am besten für Spiele und die Grafikzeichen. |

| PC-Taste | C64-Taste |
|---|---|
| Esc | RUN/STOP |
| Tab | CTRL |
| Strg | CTRL |
| Alt, Windows/Cmd | C= |
| Rücktaste, Entf | INST/DEL |
| Pos1 | CLR/HOME |
| Einfg | £ |
| F1 – F8 | F1 – F8 |
| F9, Bild auf, Pause | RESTORE |
| Pfeiltasten | CRSR (hoch/links automatisch mit SHIFT) |
| F10 | Belegung umschalten |

### Gamepad

| Gamepad | C64 |
|---|---|
| Steuerkreuz oder linker Stick | Joystick-Richtungen |
| A, B | Feuer |
| X | SPACE |
| Y | RETURN |
| Select / − | RUN/STOP |
| Start / + | F1 |
| L1 + R1 zusammen | Joystick-Port wechseln (1 ↔ 2) |

Das erste Gamepad spielt an **Port 2** (die meisten Spiele), ein zweites an Port 1.

## USB-Tastatur (ohne C64)

Platine aus dem C64 nehmen, das Tastaturkabel des C64 daran anschließen und den Pico per USB mit
Mac, PC, Raspberry Pi oder MiSTer verbinden: Die **echte C64-Tastatur wird zur USB-Tastatur**.
App und Bluetooth-Tastaturen funktionieren gleichzeitig und gehen ebenfalls per USB raus.

Der Pico entscheidet beim Start: Ohne USB-Spannung kann ihn nur der C64 versorgen → C64-Modus.
Mit USB-Spannung lauscht er 0,6 s, ob ein C64 die Tastatur abfragt → C64-Modus, sonst
USB-Tastatur. Fängt ein C64 später an abzufragen, startet der Pico von selbst im C64-Modus neu.
Ein ausgeschalteter, aber angeschlossener C64 zieht die Leitungen herunter – dann bleibt der
Pico im C64-Modus (die USB-Tastatur geht nur mit der Platine außerhalb des C64).

Die Ausgabe wählt man mit **RESTORE + F-Taste** (wird gespeichert):

| Tasten | Ausgabe |
|---|---|
| RESTORE + F1 | MiSTer, C64-Core (Tasten so, wie der Core sie erwartet; RESTORE allein = F11) |
| RESTORE + F3 | PC, deutsches Layout |
| RESTORE + F5 | PC, US-Layout |
| RESTORE + F7 | Mac, deutsches Layout |
| RESTORE + F8 (SHIFT + F7) | Mac, US-Layout |

PC / Mac: Es kommt an, was auf der Taste steht (SHIFT + 2 = `"`, SHIFT + `:` = `[`). DEL = Backspace,
INST = Einfg, CRSR = Pfeiltasten, F1–F8, HOME / CLR = Pos1 / Ende, RUN/STOP = Esc, ← = Tab,
CTRL = Strg, C= = Win / Cmd, £ = `\`. Wie beim Original hat die Tastatur keine Dioden, bei manchen
Dreier-Kombinationen erscheint deshalb eine Phantomtaste.

In der USB-Konsole zeigt `!u` den Modus, `!u0` … `!u4` wählen die Ausgabe.

## Kernal-Umschaltung und Reset

Ab 0.15.0 kann der Pico64 einen **Kernal-Umschalter** (bis zu 8 Kernals in einem EPROM, z. B.
27C512) bedienen und den C64 zurücksetzen. Die Funktion ist **ab Werk aus** – die Pins sind dann
reine Eingänge und haben keinerlei Einfluss. Anschluss: [docs/HARDWARE.de.md](docs/HARDWARE.de.md#kernal-umschaltung-reset-und-hard-reset-ab-0150).

| Tasten | Wirkung |
|---|---|
| **RESTORE + 1 … 8** | Kernal 1–8 wählen (Kernal *n* = *n*-ter 8-KB-Block im EPROM), danach Reset – wird gespeichert |
| **RESTORE 2 s halten** | Reset – schon während man hält (ab 0.15.1; vorher 1,5 s und erst beim Loslassen) |
| **RESTORE weiter halten bis 4 s** | **Hard-Reset**: EXROM bleibt dabei länger Low, der C64 startet auch Programme, die einen Reset „überleben“ (Kennung CBM80 im RAM), sauber ins BASIC |
| **CTRL + C= + F3** | der Pico64 tippt seine Info auf den C64, z. B. `pico64 v0.15.0 beide richtungen an, kernal 3 an` |
| **CTRL + C= + F5** | Kernal-Umschaltung / Reset an oder aus (wird gespeichert und angezeigt) |

- RESTORE + Ziffer und RESTORE lange halten gehen über **App, Bluetooth-Tastatur** (RESTORE = F9,
  Bild auf oder Pause), **CBM2 Keyboard, C64 Keyboard Pico** und die **echte C64-Tastatur**. Die
  echte Tastatur liest der Pico64 mit (eine zusätzliche PIO beobachtet die Tastaturabfrage des C64),
  RESTORE direkt an seiner Leitung – lang halten geht deshalb immer, RESTORE + Ziffer dort, wo das
  Programm die Tastatur normal abfragt (BASIC, fast alle Programme). Auf der echten Tastatur wird die
  Ziffer kurz mitgetippt, der Reset folgt sofort; bei App und Bluetooth-Tastatur wird sie unterdrückt.
- CTRL + C= + F3 / F5 nur über App, Bluetooth-Tastatur und die Funk-/Kabel-Tastaturen (auf der echten
  Tastatur lösen F-Tasten bei JiffyDOS & Co. Funktionen aus). Mit Svens Tastatur passt das zu deren
  CTRL + C= + F1 (Info der Tastatur).
- Der Kernal wird nur gewechselt, während der C64 im Reset steht – die Adressleitungen ändern sich nie
  im laufenden Betrieb. Ausschalten (F5 / `!k0`) lässt sie stehen, bis der C64 ausgeschaltet wird.
- Man sieht den Reset auf dem Bildschirm, solange man RESTORE noch hält – so weiß man, dass es lang
  genug war. Svens Tastatur (C64 Keyboard Pico) hält RESTORE erst 1 s für Prev/Next zurück, dort kommt
  der Reset nach gut 3 s; sie piept dazu.
- Konsole: `!k` Status (mit dem Zustand der Pins), `!k1` / `!k0` an / aus, `!kn1` … `!kn8` Kernal,
  `!kr` Reset, `!kh` Hard-Reset, `!kt250` Reset-Länge in ms (20–3000), `!kk0` / `!kk1` echte
  C64-Tastatur aus / an, `!km7` / `!km8` C64C-Modus mit 7 Kernals / normal.

### C64C: 28-Pin-Umschalter (ab 0.15.1, getestet am Board 250469)

Beim C64C (Board 250469) stecken BASIC und Kernal in **einem** 28-poligen ROM. Dafür passt die
Platine **C64-Switchless-Multi-Kernal-27C256-adapter** von bwack (Variante *shortboard*,
[github.com/bwack/C64-Switchless-Multi-Kernal-27C256-adapter](https://github.com/bwack/C64-Switchless-Multi-Kernal-27C256-adapter))
– **ohne ihren ATtiny85**, den ersetzt der Pico64. Im W27C512 liegen BASIC in Block 0 und bis zu
**7 Kernals** in Block 1–7. Ein 74LS08 / 74HCT08 auf der Platine sorgt dafür, dass beim Zugriff auf
BASIC immer Block 0 gelesen wird.

- `!km7` schaltet den Modus ein (wird gespeichert): **RESTORE + 1 … 7** wählt Kernal 1–7 (= Block
  1–7), RESTORE + 8 wird ignoriert. Das Muster 000 (BASIC als Kernal = Absturz) gibt der Pico64 nie aus.
- Die bwack-Platine hat **keine Pull-ups** auf diesen Leitungen (der ATtiny hat sie aktiv getrieben),
  nur die Vorwiderstände der RGB-LED nach GND. Im C64C-Modus **treibt** der Pico64 A13–A15 deshalb
  aktiv mit 0 V / 3,3 V, und zwar ab dem Einschalten, auch wenn die Kernal-Funktion aus ist.
- Nur **74LS08 oder 74HCT08** bestücken, **kein 74HC08** (der braucht etwa 3,5 V für High).
- Verdrahtung in die ATtiny-Fassung: siehe [docs/HARDWARE.de.md](docs/HARDWARE.de.md#c64c-28-pin-umschalter-ab-0151).
- Svens Tastatur: im Menü „Kernal“ die Liste mit **7 Kernal** wählen, dann laufen Prev/Next bei 7 um.
  **Zusätzlich** muss der Pico64 selbst auf `!km7` stehen – die Einstellung der Tastatur allein reicht
  nicht (sonst ist Kernal 1 = BASIC, kein Cursor, und alles ist um eins verschoben).
- EPROM-Inhalt (W27C512, genau 64 KB), jeder Block 8 KB:
  `cat basic.bin k1.bin k2.bin k3.bin k4.bin k5.bin k6.bin k7.bin > c64c.bin`
  (Block 0 = BASIC bei 0x0000, Kernal *n* bei *n* × 0x2000). Keine 16-KB-Dateien (BASIC + Kernal
  zusammen, z. B. 251913-01) verwenden; leere Blöcke mit einer Kopie von Kernal 1 füllen.

### C64 Ultimate (C64U) (ab 0.15.2)

Im **C64 Ultimate** steckt der Pico64 auf dem Anschluss **„Keyboard“** des Mainboards. Die Tastatur des
C64U hat einen eigenen Controller und hängt per USB-C am Mainboard – sie bleibt angeschlossen und
funktioniert wie immer, der Pico64 tippt **parallel** dazu (App, Bluetooth-Tastatur, Svens Tastatur,
CBM2 Keyboard). Statt Kernal-Leitungen bedient er die **Taster** des C64U:

| Tasten | Wirkung | Pin |
|---|---|---|
| **RESTORE 2 s halten** | Reset (kein Hard-Reset) | GP20 |
| **RESTORE + M** | Menü des C64U | GP19 |
| **RESTORE + F** | Freeze | GP18 |
| **RESTORE + P** | **Ausschalten** (Einschalter 5 s gedrückt) | GP21 |
| Svens Tastatur: **RESTORE + Next / Prev** | Menü / Freeze (C64 Keyboard Pico ab 0.2.14) | |

- **Jumper Pin 28 (GND) – Pin 29 (GP22)** auf dem Pico: beim Einschalten erkannt, dann ist der
  C64U-Modus fest – der Pico64 startet **nie als USB-Tastatur** (auch nicht mit USB-Kabel) und lehnt
  `!km7` / `!km8` ab. Ohne Jumper geht es auch mit `!kmu` (wird gespeichert), der Jumper ist aber
  sicherer: der C64C-Modus würde A13–A15 aktiv treiben.
- Die Funktion muss an sein: `!k1` oder **CTRL + C= + F5**.
- M, F und P gehen zusammen mit RESTORE nicht an den C64U. Nach RESTORE + M / F / P kommt für diesen
  Druck kein Reset mehr, auch wenn man RESTORE lange hält.
- **Einschalten** geht nur mit dem echten Taster – der Pico64 wird aus dem C64U versorgt und ist
  aus, solange der C64U aus ist.
- **Svens Tastatur:** im Menü **„Kernal“ = „Aus“** stellen. Mit Kernal-Liste hält sie RESTORE 1 s für
  Prev/Next zurück, RESTORE + M reagiert dann sehr träge.
- Echte Taster für Reset, Menü, Freeze und den Einschalter (z. B. der Mad-Taster) dürfen parallel
  angeschlossen bleiben – alle Leitungen werden nur nach GND gezogen.
- Anschluss: [docs/HARDWARE.de.md](docs/HARDWARE.de.md#c64-ultimate-c64u-ab-0152). Konsole: `!kmu`,
  `!kr` Reset, `!ku` Menü, `!kf` Freeze, `!kp` Ausschalten; `!k` zeigt den Modus und die Pins.

## Makros auf CTRL + F1 … F8

Ab 0.15.1 merkt sich der Pico64 bis zu **8 Makros** mit je 500 Tasten – auf der **echten
C64-Tastatur**, mit App, Bluetooth-Tastatur und CBM2 Keyboard.

| Tasten | Wirkung |
|---|---|
| **CTRL + F1 / F3 / F5 / F7**, mit SHIFT **F2 / F4 / F6 / F8** kurz | Makro abspielen (sobald alle Tasten losgelassen sind) |
| dieselbe Kombination **2 s halten**, loslassen | Aufnahme: der Pico64 tippt `f1 aufnahme jetzt, ende: ctrl+f1`, danach beginnt die Aufnahme – ganz normal tippen, alles geht wie immer an den C64 |
| während der Aufnahme **CTRL + F-Taste** | Ende, gespeichert: `f1 ok 9 tasten` |

- Warum CTRL: Der Pico64 kann Tasten der echten Tastatur nicht zurückhalten, die Kombination kommt
  also immer auch beim C64 an. Mit CTRL nimmt das KERNAL seine CTRL-Tabelle, und dort ergeben die
  F-Tasten kein Zeichen – auch nicht JiffyDOS & Co. (Ausnahme: Datels Delta Electronic DOS V1.2
  schaltet mit CTRL + F8 seine F-Tasten aus.)
- Gespeichert wird jede Taste mit SHIFT, CTRL und C= – also auch RETURN, Cursor, Farben und Grafikzeichen.
- Aufnehmen und Abspielen gehen nur, solange der C64 die Tastatur abfragt (BASIC ja, beim Laden nicht).
  Für „Laden und danach LIST“ hilft der Tastaturpuffer:
  `poke631,76:poke632,201:poke633,13:poke198,3:lO"$",8` + RETURN.
- Eigener Flash-Bereich, bleibt bei einem Firmware-Update erhalten.
- Konsole: `!m` Liste, `!m1` anzeigen, `!m1 lO"$",8~ret~` setzen (Schreibweise wie getippter Text:
  `a` = A, `A` = SHIFT + A), `!m1-` leeren, `!mr1` aufnehmen, `!mp1` abspielen.
- Svens Tastatur (C64 Keyboard Pico) hat dieselbe Bedienung, mit eigenen Texten in der Tastatur.
- Im **USB-Tastatur-Modus** (ohne C64) wählt RESTORE + F-Taste weiterhin die USB-Ausgabe – die
  Kernal-Funktion arbeitet nur im C64.

## USB-Konsole

**Am bequemsten im Browser (ab 0.15.1):** [1mhz.de/Pico64/konsole.html](https://1mhz.de/Pico64/konsole.html)
– Pico64 per USB anstecken, „Verbinden“ (Chrome / Edge). Alle Einstellungen, Kernal-Umschaltung und
Makros zum Anklicken, Text auf dem C64 tippen, dazu die Ausgabe und eine erklärte Befehlsliste.

Oder klassisch: Pico per USB anschließen, während er im C64 steckt (die Diode schützt beide Seiten), und ein
Terminal mit 115200 Baud öffnen, z. B. auf dem Mac `screen /dev/tty.usbmodem* 115200`.

- Jede eingegebene Zeile wird auf dem C64 getippt, danach RETURN (Buchstaben ungeshiftet,
  `~clr~`, `~home~`, `~f1~` usw. funktionieren).
- Eine Zeile nur mit `d` schaltet das Tasten-Protokoll an/aus: jeder per Bluetooth empfangene
  Tastenzustand und jeder an die Matrix angelegte Zustand mit Zeitstempel, dazu das Verbindungsintervall.
- `!s` Status (App, Tastaturen, Gamepads, Joystick-Ports), `!p` Tastaturbelegung umschalten,
  `!b` Suche nach neuen Bluetooth-Geräten an/aus, `!x` alle gekoppelten Tastaturen/Gamepads vergessen,
  `!u` USB-Tastatur-Modus (siehe oben), `!r` beide Richtungen (Status, `!r0` aus / `!r1` an,
  wird gespeichert; `!rt10` Sperrzeit in µs, 1–50, wird ab 0.15.1 gespeichert – hilft z. B. bei
  CIA-Nachbauten mit schwachen Pull-ups), `!k` Kernal-Umschaltung und Reset, `!m` Makros (siehe oben), `!?` alle Einstellungen als
  Datenzeilen (für die Browser-Seite).
- Die Startmeldung erscheint nur, wenn das Terminal schon beim Einschalten verbunden ist –
  den aktuellen Stand zeigen jederzeit `!s` und `!r`.

## Sicherheit

- Der Pico **treibt nie eine C64-Leitung auf High** – PB0–PB7, RESTORE und (für Joystick 2)
  PA0–PA4 werden nur nach Masse gezogen oder losgelassen (Open-Drain), wie es ein Tastenschalter
  oder ein Joystick tut. Einzige Ausnahme: A13–A15 im C64C-Modus (`!km7`) mit 3,3 V zum 74LS08/74HCT08
  der bwack-Platine.
- Im C64U-Modus werden GP18–GP21 ebenfalls nur nach GND gezogen, nie auf High – die Taster-Leitungen
  des C64U haben 3,3 V.
- Nur GP0–GP22 verwenden. GP26–GP28 sind **nicht** 5-V-tolerant, GP23–25 und GP29 gehören dem Funkchip.
- Die 5-V-Toleranz gilt nur, solange der Pico versorgt ist – durch die Speisung aus dem C64 ist das immer der Fall.
- Nachbau auf eigene Gefahr. Verdrahtung doppelt prüfen.

## Verwandte Projekte

- [Blue-64 Keyboard](https://github.com/do2mad/blue64-keyboard-ios) – die App (iPhone und Android)
- [CBM2 Keyboard](https://github.com/do2mad/cbm2-keyboard) – eine CBM-II-Tastatur (500/600/700) am C64,
  per Kabel oder Bluetooth mit dem Pico64 verbunden
- [Pico USB Keyboard](https://github.com/do2mad/pico-usb-keyboard) – dieselbe App als USB-Tastatur:
  ein Pico 2 W ohne Verkabelung, für den C64-Core des MiSTer, PC, Mac oder Raspberry Pi
- [BT-64 mit BLE-Tastaturdienst](https://github.com/do2mad/BT-64/tree/ble-keyboard) – die
  Firmware-Erweiterung für den BT-64 / Blue-64

## Forum

Fragen, Fotos, Erfahrungen: der Thread im Retro-Forum
[1mhz.de – Pico64-Keyboard, SPL BT-64 oder Blue-64 Tastaturadapter](https://1mhz.de/forum/thread/8761-pico64-keyboard-spl-bt-64-oder-blue-64-tastaturadapter/).
Fehlerberichte und Wünsche gern auch als GitHub-Issue.

## Dank und Lizenz

- Firmware © 2026 Martin Oswald – [1mhz.de](https://1mhz.de), [MIT-Lizenz](LICENSE)
- Hardware (Schaltplan, Platine) © 2026 Martin Oswald, [CC BY-SA 4.0](LICENSE-HARDWARE.md) – offene Hardware
- Nutzt Raspberry Pi Pico SDK, BTstack, den CYW43-Treiber und
  [Bluepad32](https://github.com/ricardoquesada/bluepad32) von Ricardo Quesada – siehe [NOTICE](NOTICE)
- Der Bluetooth-Dienst folgt dem Protokoll der BLE-Tastatur-Erweiterung für
  [BT-64 / Blue-64](https://github.com/sideprojectslab/BT-64) von SideProjectsLab
- Belegung des C64-Tastatursteckers nach Ruud Baltissen

Änderungen: [CHANGELOG.md](CHANGELOG.md)

Commodore und Commodore 64 sind Marken ihrer jeweiligen Inhaber. Dieses Projekt steht in keiner
Verbindung zu ihnen, zu Raspberry Pi Ltd. oder zu SideProjectsLab.
