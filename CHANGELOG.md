# Änderungen / Changelog

Pico64 Keyboard. Neueste Version zuerst.

## v0.15.3 – 2026-12-16

### Deutsch

Erste Veröffentlichung seit v0.15.1 – enthält auch 0.15.2 (unten, nicht einzeln veröffentlicht): C64 Ultimate
(Reset, Menü, Freeze, Ausschalten über die Taster), Jumper für den C64U-Modus, Sicherung auf der Einstellungsseite.

- **SHIFT kommt nicht mehr abhanden:** bei den eigenen Makros (CTRL + F-Taste) und bei Texten aus der App geht SHIFT (CTRL, C=) vor der Taste runter und danach hoch, wie beim Tippen von Hand. Vorher kam am C64U ab und zu „lo“ statt „lO“ an.
- Passt zu C64 Keyboard Pico 0.2.16 und CBM2 Keyboard 0.5.4 / C64 Keyboard 0.2.4 (F-Tasten-Sätze, mehrere Pico64 je Tastatur).

### English

First release since v0.15.1 – includes 0.15.2 (below, not released on its own): C64 Ultimate (reset, menu,
freeze, power off through the buttons), jumper for the C64U mode, backup on the settings page.

- **SHIFT no longer gets lost:** for the own macros (CTRL + F key) and texts from the app, SHIFT (CTRL, C=) goes down before the key and up after it, like typing by hand. Before, the C64U sometimes got "lo" instead of "lO".
- Goes with C64 Keyboard Pico 0.2.16 and CBM2 Keyboard 0.5.4 / C64 Keyboard 0.2.4 (F-key sets, several Pico64 per keyboard).

## v0.15.2 – 2026-12-15

### Deutsch

- **C64 Ultimate (C64U):** der Pico64 am Tastaturanschluss des C64U, parallel zu dessen USB-Tastatur. Statt Kernal-Leitungen bedient er die Taster: **RESTORE 2 s** = Reset (GP20), **RESTORE + M** = Menü (GP19), **RESTORE + F** = Freeze (GP18), **RESTORE + P** = Ausschalten (GP21, Einschalter 5 s, über eine Schottky-Diode). Alles Open Drain nach GND, die Leitungen haben 3,3 V. M / F / P mit RESTORE gehen nicht an den C64U, danach kommt für diesen Druck kein Reset. Echte Taster und der Mad-Taster dürfen parallel bleiben.
- **Jumper Pin 28 – 29 (GND – GP22):** beim Einschalten erkannt → C64U-Modus fest, kein Start als USB-Tastatur (auch mit USB-Kabel), `!km7` / `!km8` werden abgelehnt. Ohne Jumper: `!kmu` (gespeichert).
- Konsole: `!kmu`, `!ku` Menü, `!kf` Freeze, `!kp` Ausschalten; `!k` und `!?` zeigen Modus und Jumper (`#cfg km u`, `#cfg kj`).
- **C64C-Modus sicherer:** bevor der Pico64 A13–A15 treibt, prüft er, dass keine Leitung von außen hochgezogen wird – sonst lehnt er ab und treibt nichts.
- Mit Svens Tastatur (C64 Keyboard Pico 0.2.14): **RESTORE + Next / Prev** = Menü / Freeze, im Tastatur-Menü „Kernal“ = „Aus“.
- **Sicherung auf der Einstellungsseite:** Einstellungen und Makros als Datei sichern und zurückladen. Lange Makros nimmt die Konsole stückweise an (`!m<n>+<text>`).

### English

- **C64 Ultimate (C64U):** the Pico64 on the C64U's keyboard header, parallel to its USB keyboard. Instead of kernal lines it works the buttons: **RESTORE 2 s** = reset (GP20), **RESTORE + M** = menu (GP19), **RESTORE + F** = freeze (GP18), **RESTORE + P** = power off (GP21, power button 5 s, through a Schottky diode). All open drain to GND, the lines carry 3.3 V. M / F / P with RESTORE do not reach the C64U, and there is no reset for that press afterwards. Real buttons and the Mad-Taster may stay in parallel.
- **Jumper pins 28 – 29 (GND – GP22):** read at power-on → C64U mode fixed, no start as a USB keyboard (even with a USB cable), `!km7` / `!km8` are refused. Without the jumper: `!kmu` (stored).
- Console: `!kmu`, `!ku` menu, `!kf` freeze, `!kp` power off; `!k` and `!?` show the mode and the jumper (`#cfg km u`, `#cfg kj`).
- **C64C mode safer:** before the Pico64 drives A13–A15 it checks that no line is pulled up from outside – otherwise it refuses and drives nothing.
- With Sven's keyboard (C64 Keyboard Pico 0.2.14): **RESTORE + Next / Prev** = menu / freeze, keyboard menu "Kernal" = "Aus" (off).
- **Backup on the settings page:** save settings and macros as a file and load them back. The console takes long macros in pieces (`!m<n>+<text>`).

## v0.15.1 – 2026-12-06

### Deutsch

- **Makros auf CTRL + F1 … F8** – auch auf der **echten C64-Tastatur**: kurz = abspielen, 2 s halten = Aufnahme (der Pico64 tippt einen Hinweis, danach beginnt die Aufnahme), CTRL + F-Taste = Ende. 8 Makros mit je 500 Tasten (mit SHIFT, CTRL, C=), eigener Flash-Bereich. CTRL, weil das KERNAL mit CTRL für F-Tasten kein Zeichen liefert. Konsole `!m`, `!m<n>`, `!m<n> <text>`, `!m<n>-`, `!mr<n>`, `!mp<n>`.
- **RESTORE 2 s = Reset, weiter halten bis 4 s = Hard-Reset** – jetzt schon während man hält (vorher 1,5 s / 3 s beim Loslassen). Man sieht den Reset, solange man noch hält.
- **C64C-Modus `!km7`** für den 28-Pin-Umschalter (bwack *shortboard* ohne ATtiny, Board 250469): 7 Kernals in Block 1–7, Block 0 = BASIC, Muster 000 nie, A13–A15 aktiv mit 0 V / 3,3 V getrieben. Am C64C (Board 250469) mit 74HCT08 getestet.
- `!rt` (Sperrzeit für beide Richtungen) wird gespeichert und geht bis 50 µs – z. B. `!rt10` für CIA-Nachbauten mit schwachen Pull-ups.
- **Einstellungen im Browser:** neue Seite [1mhz.de/Pico64/konsole.html](https://1mhz.de/Pico64/konsole.html) (Web Serial, Chrome/Edge) – alles zum Anklicken, Ausgabe rechts oder unten, erklärte Befehlsliste. Dafür neu `!?` (alle Einstellungen als Datenzeilen), `!s` zeigt jetzt auch die Version.

### English

- **Macros on CTRL + F1 … F8** – also on the **real C64 keyboard**: short = play, held 2 s = record (the Pico64 types a hint, then the recording starts), CTRL + F key = end. 8 macros of 500 keys each (with SHIFT, CTRL, C=), own flash area. CTRL because the KERNAL gives no character for F keys with CTRL. Console `!m`, `!m<n>`, `!m<n> <text>`, `!m<n>-`, `!mr<n>`, `!mp<n>`.
- **RESTORE 2 s = reset, keep holding to 4 s = hard reset** – now already while held (before: 1.5 s / 3 s on release). You see the reset while still holding.
- **C64C mode `!km7`** for the 28-pin switch (bwack *shortboard* without ATtiny, board 250469): 7 kernals in blocks 1–7, block 0 = BASIC, pattern 000 never, A13–A15 driven with 0 V / 3.3 V. Tested on a C64C (board 250469) with a 74HCT08.
- `!rt` (blank time for both directions) is stored and goes up to 50 µs – e.g. `!rt10` for CIA replicas with weak pull-ups.
- **Settings in the browser:** new page [1mhz.de/Pico64/konsole.html](https://1mhz.de/Pico64/konsole.html) (Web Serial, Chrome/Edge) – everything by clicking, output right or below, explained command list. For it: new `!?` (all settings as data lines), `!s` now shows the version too.

## v0.15.0 – 2026-12-02

### Deutsch

- **Kernal-Umschaltung und Reset** (ab Werk aus, `!k1` oder CTRL + C= + F5): A13–A15 eines Kernal-Umschalters an GP19–21, RESET an GP18, EXROM an GP22 (Expansion-Port Pin 9), alles Open Drain. **RESTORE + 1 … 8** wählt Kernal 1–8 (Kernal *n* = *n*-ter 8-KB-Block im EPROM), **RESTORE 1,5 s** = Reset, **RESTORE 3 s** = Hard-Reset mit EXROM (für Programme, die einen Reset überleben). Der Kernal wechselt nur, während der C64 im Reset steht. Gewählter Kernal wird gespeichert und beim Einschalten sofort gesetzt.
- Auch von der **echten C64-Tastatur**: eine PIO liest die Tastaturabfrage des C64 mit, RESTORE wird an seiner Leitung gelesen (`!kk0` schaltet das ab).
- **CTRL + C= + F3** tippt die Info des Pico64 (Version, beide Richtungen, Kernal), **CTRL + C= + F5** schaltet die Kernal-Funktion an/aus – über App, Bluetooth-Tastatur und die Funk-/Kabel-Tastaturen.
- Getippte Meldungen enden mit SHIFT + RETURN: der Cursor steht danach am Anfang der nächsten Zeile, ohne SYNTAX ERROR (neues Textfeed-Token `~sret~`).
- **Behoben:** Speichern einer Einstellung (z. B. `!r0`, USB-Ausgabe) bei gehaltenen Tasten konnte den C64 zum Absturz bringen – Kern 1 steht dabei ~50 ms still. Jetzt werden vorher alle Tasten freigegeben.
- `!rt` (Sperrzeit) wirkt sofort.
- Konsole: `!k`, `!k1`/`!k0`, `!kn1`…`!kn8`, `!kr`, `!kh`, `!kt<ms>`, `!kk1`/`!kk0`.

### English

- **Kernal switching and reset** (off by default, `!k1` or CTRL + C= + F5): A13–A15 of a kernal switch on GP19–21, RESET on GP18, EXROM on GP22 (expansion port pin 9), all open drain. **RESTORE + 1 … 8** chooses kernal 1–8 (kernal *n* = *n*-th 8 KB block of the EPROM), **RESTORE 1.5 s** = reset, **RESTORE 3 s** = hard reset with EXROM (for programs that survive a reset). The kernal only changes while the C64 is held in reset. The chosen kernal is stored and set right at power-on.
- Also from the **real C64 keyboard**: a PIO follows the C64's keyboard scan, RESTORE is read on its own line (`!kk0` switches that off).
- **CTRL + C= + F3** types the Pico64's info (version, both directions, kernal), **CTRL + C= + F5** switches the kernal function on/off – from the app, Bluetooth keyboards and the wireless / cable keyboards.
- Typed messages end with SHIFT + RETURN: the cursor then stands at the start of the next line, no SYNTAX ERROR (new text feed token `~sret~`).
- **Fixed:** saving a setting (e.g. `!r0`, USB output) while keys were held could crash the C64 – core 1 stops for ~50 ms. Now all keys are released first.
- `!rt` (blank time) applies at once.
- Console: `!k`, `!k1`/`!k0`, `!kn1`…`!kn8`, `!kr`, `!kh`, `!kt<ms>`, `!kk1`/`!kk0`.

## v0.14.1 – 2026-11-29

### Deutsch

- **Eine Schleife für beide Richtungen** statt schnellem und langsamem Pfad – Vorschlag von natas ([Fork MacGyver4B/pico64-keyboard](https://github.com/MacGyver4B/pico64-keyboard), danke!). PA und PB werden als ein 16-Bit-Wort behandelt, Sperrzeit über den Taktzähler des Kerns, Code und Tabellen im eigenen RAM von Kern 1.
- Schneller: 186 ns pro Durchlauf (0.14.0: 206 ns). Die Rückwärtsrichtung reagiert sofort statt nach etwa 1,5 µs, ein gehaltener Gamepad-Joystick bremst nicht mehr.
- `!r` misst die Zeit pro Durchlauf jetzt direkt beim Aufruf (über 10 ms).
- Getestet am echten C64 mit Bruce Lee, dem Menü der 1541 Ultimate-II+ und Bluetooth-Gamepad.

### English

- **One loop for both directions** instead of a fast and a slow path – proposed by natas ([fork MacGyver4B/pico64-keyboard](https://github.com/MacGyver4B/pico64-keyboard), thanks!). PA and PB are handled as one 16-bit word, blank time on the core's cycle counter, code and tables in core 1's own RAM.
- Faster: 186 ns per loop (0.14.0: 206 ns). The reverse direction reacts at once instead of after about 1.5 µs, a held gamepad joystick no longer slows it down.
- `!r` now measures the loop time right when called (over 10 ms).
- Tested on a real C64 with Bruce Lee, the 1541 Ultimate-II+ menu and a Bluetooth gamepad.

## v0.14.0 – 2026-11-29

### Deutsch

- **Beide Richtungen (ab Werk an):** Manche Programme fragen die Tastatur „rückwärts“ ab – Port B als Ausgang (Zeilen auf Low), Port A lesen. Bisher sahen sie keine Tasten von App, Bluetooth-Tastatur oder CBM2 Keyboard (die echte Tastatur ging). Jetzt zieht der Pico auch die passenden Spalten. Beispiel: **Bruce Lee** (F3/F5/F7 im Titelbild gingen bisher nur mit der echten Tastatur). Getestet am echten C64 mit Bruce Lee, BASIC, dem Menü der **1541 Ultimate-II+**, echten Joysticks und Bluetooth-Gamepads in beiden Ports.
- Schneller Pfad für Kern 1: Das Ultimate-Menü liest die Zeilen im nächsten Buszyklus nach dem Setzen der Spalten – die volle Logik für beide Richtungen läuft deshalb nur, wenn wirklich eine Rückwärtsabfrage erkannt wird.
- Konsole: `!r` zeigt den Stand, `!r0` schaltet aus (Notaus), `!r1` wieder ein – wird gespeichert.
- **Einstellungen in einem eigenen Flash-Sektor:** Beide Richtungen und die **USB-Ausgabe** (RESTORE + F-Taste / `!u`) werden dort gespeichert. Der bisher genutzte Bluetooth-Speicher (TLV) hat eigene kleine Einstellungen in Tests nicht behalten.
- Doku: GND auf der Platine V2 ist Pin 18 (alle GND-Pins des Pico sind verbunden).
- **KiCad-Projekt der Platine V2** in `hardware/kicad/` (KiCad 10, mit allen Symbolen, Footprints und 3D-Modellen im Projektordner). **Hardware-Lizenz jetzt CC BY-SA 4.0** (vorher CC BY-NC-SA 4.0) – offene Hardware nach der Open-Source-Hardware-Definition. Die frühere Platine V1 ist durch V2 ersetzt und nicht mehr im Repo.
- Danke für die Analyse der Rückwärtsabfrage, die als Rückmeldung aus dem Forum kam.

### English

- **Both directions (on by default):** some programs scan the keyboard "the other way round" – port B as output (rows low), port A read. They did not see keys from the app, Bluetooth keyboards or the CBM2 Keyboard (the real keyboard worked). Now the Pico also pulls the matching columns. Example: **Bruce Lee** (F3/F5/F7 on the title screen only worked with the real keyboard). Tested on a real C64 with Bruce Lee, BASIC, the **1541 Ultimate-II+** menu, real joysticks and Bluetooth gamepads in both ports.
- Fast path for core 1: the Ultimate menu reads the rows in the bus cycle right after selecting the columns – so the full both-directions logic only runs when a reverse scan is actually detected.
- Console: `!r` shows the state, `!r0` switches it off (emergency off), `!r1` on again – stored.
- **Settings in a flash sector of their own:** both directions and the **USB output** (RESTORE + F key / `!u`) are stored there. The Bluetooth store (TLV) used before did not keep small settings of our own in tests.
- Docs: GND on the V2 PCB is pin 18 (all GND pins of the Pico are connected).
- **KiCad project of PCB V2** in `hardware/kicad/` (KiCad 10, with all symbols, footprints and 3D models inside the project folder). **Hardware licence now CC BY-SA 4.0** (was CC BY-NC-SA 4.0) – open hardware according to the Open Source Hardware Definition. The earlier PCB V1 is replaced by V2 and no longer in the repository.
- Thanks for the analysis of the reverse scan, which came as feedback from the forum.

## v0.13.1 – 2026-11-07

### Deutsch

- Nachtrag 07.11.2026: Gerber V2 aktualisiert – Ausschnitt unter der Pico-Antenne, überarbeiteter Bestückungsdruck (Kupfer unverändert).
- **Platine V2** (`hardware/gerber/pico64-keyboard-gerber-v2.0.zip`): Pico 2 W oben aufgelötet oder mit Leisten gesteckt, 4-polige JST-XH-Buchse J3 für das Kabel zum CBM2 Keyboard, 47 × 68 mm. Stückliste und Fotos in `hardware/`.
- Doku: Hardware, Protokoll (jetzt mit Kabelprotokoll) und Bauanleitung auch auf Deutsch; Firmware direkt aus dem Browser aufspielen: https://1mhz.de/Pico64/
- **Platine** im Ordner `hardware/`: Gerber-Dateien v1.1 (ohne Bohrungen an der Steckerkodierung Pin 2, mit Pin-Nummern), Stückliste, Fotos.
- **Firmware 0.13.1:** Kabeleingang für den CBM2-Keyboard-Adapter (CBM-II-Tastatur): seriell auf GP17 (Pin 22), 115200 Baud, ganze Tastaturmatrix, ohne Verzögerung direkt an den C64 (gut für Spiele); ohne Daten für 300 ms werden die Tasten losgelassen. Ohne Kabel ändert sich nichts.

### English

- Update 2026-11-07: Gerber V2 updated – cut-out under the Pico antenna, reworked silkscreen (copper unchanged).
- **PCB V2** (`hardware/gerber/pico64-keyboard-gerber-v2.0.zip`): Pico 2 W on top, soldered or plugged in with headers, 4-pin JST-XH socket J3 for the cable to the CBM2 Keyboard, 47 × 68 mm. Parts list and photos in `hardware/`.
- Docs: hardware, protocol (now with the cable protocol) and build guide also in German; flash the firmware straight from the browser: https://1mhz.de/Pico64/
- **PCB** in the folder `hardware/`: Gerber files v1.1 (no holes at the connector key pin 2, pin numbers added), parts list, photos.
- **Firmware 0.13.1:** cable input for the CBM2 Keyboard adapter (CBM-II keyboard): serial on GP17 (pin 22), 115200 baud, full keyboard matrix, passed to the C64 without delay (good for games); keys are released after 300 ms without data. Nothing changes without a cable.

## v0.12.0 – 2026-10-15

### Deutsch

- **USB-Tastatur ohne C64:** Platine außerhalb des C64, Tastaturkabel dran, USB an Mac/PC/MiSTer – die echte C64-Tastatur wird zur USB-Tastatur. Ausgabe mit RESTORE + F1 (MiSTer C64-Core), F3 (PC deutsch), F5 (PC US), F7 (Mac deutsch), F8 (Mac US). App und Bluetooth-Tastaturen gehen dann auch per USB raus.
- Automatische Erkennung beim Start (USB-Spannung, fragt ein C64 die Tastatur ab?); startet ein C64 später, wechselt der Pico von selbst in den C64-Modus. Hardware unverändert.
- Konsole: `!u` Modus anzeigen, `!u0`–`!u4` Ausgabe wählen.

### English

- **USB keyboard without a C64:** board outside the C64, keyboard cable connected, USB to a Mac/PC/MiSTer – the real C64 keyboard becomes a USB keyboard. Output with RESTORE + F1 (MiSTer C64 core), F3 (PC German), F5 (PC US), F7 (Mac German), F8 (Mac US). The app and Bluetooth keyboards are sent via USB too.
- Automatic detection at start (USB power, does a C64 scan the keyboard?); if a C64 starts later, the Pico switches to C64 mode by itself. No hardware change.
- Console: `!u` shows the mode, `!u0`–`!u4` choose the output.

## v0.11.1 – 2026-10-15

### Deutsch

- Die **rechte SHIFT-Taste** der App wird jetzt als rechte SHIFT-Taste des C64 gedrückt (vorher immer die linke). Braucht die App ab 1.1.0 (7); mit älteren Apps bleibt es bei der linken.

### English

- The app's **right SHIFT key** now presses the C64's right SHIFT key (was always the left one). Needs the app 1.1.0 (7) or newer; older apps keep using the left one.

## v0.11.0 – 2026-10-08

### Deutsch

- **Zwei App-Geräte gleichzeitig:** z. B. iPhone und iPad (oder zwei Spieler) sind zugleich verbunden. Die Tasten beider Geräte werden zusammengelegt, wie bei zwei Tastaturen. Trennt sich ein Gerät, werden nur dessen Tasten losgelassen. Text sendet immer nur ein Gerät, das andere wartet kurz.
- Zusammen höchstens 4 Bluetooth-Verbindungen (Apps, Tastaturen, Gamepads).

### English

- **Two app devices at the same time:** e.g. iPhone and iPad (or two players) can be connected together. Their keys are combined, like two keyboards. When one disconnects, only its keys are released. Only one device sends text at a time, the other one waits briefly.
- Up to 4 Bluetooth connections in total (apps, keyboards, gamepads).

## v0.10.0 – 2026-10-01

### Deutsch

- **Bluetooth-Tastaturen** (Classic und BLE) direkt am Pico, ohne App. Zwei Belegungen, F10 schaltet um: symbolisch (deutsches QWERTZ, getippt wird, was aufgedruckt ist) und positionsgleich (für Spiele).
- **Bluetooth-Gamepads** (z. B. 8BitDo) als **Joystick an Port 1 oder 2**: Steuerkreuz/Stick, A/B = Feuer, X = SPACE, Y = RETURN, Select = RUN/STOP, Start = F1, L1+R1 = Port wechseln. Erstes Gamepad an Port 2.
- App, Tastatur und Gamepads gleichzeitig; bis zu 4 Bluetooth-Geräte. Gekoppelte Geräte verbinden sich automatisch wieder.
- USB-Konsole: `!s` Status, `!p` Belegung, `!b` Gerätesuche an/aus, `!x` Kopplungen löschen.
- Nutzt [Bluepad32](https://github.com/ricardoquesada/bluepad32) (Apache-2.0), wird beim Bauen automatisch geladen.
- Hardware: **alle 17 Widerstände 100 Ω** – jetzt auch PA0–PA7 (vorher 1 kΩ), nötig für Joystick-Port 2. Stückliste: 2 × 4116R-1-101 + 1 Einzelwiderstand.

### English

- **Bluetooth keyboards** (Classic and BLE) directly on the Pico, no app needed. Two mappings, F10 switches: symbolic (German QWERTZ, types what is printed on the key) and positional (for games).
- **Bluetooth gamepads** (e.g. 8BitDo) as **joystick in port 1 or 2**: D-pad/stick, A/B = fire, X = SPACE, Y = RETURN, Select = RUN/STOP, Start = F1, L1+R1 = swap port. First gamepad on port 2.
- App, keyboard and gamepads at the same time; up to 4 Bluetooth devices. Paired devices reconnect automatically.
- USB console: `!s` status, `!p` mapping, `!b` device search on/off, `!x` forget pairings.
- Uses [Bluepad32](https://github.com/ricardoquesada/bluepad32) (Apache-2.0), downloaded automatically by the build.
- Hardware: **all 17 resistors 100 Ω** – now PA0–PA7 too (were 1 kΩ), needed for joystick port 2. Parts: 2 × 4116R-1-101 + 1 single resistor.

## v0.9.1 – 2026-10-01

### Deutsch

- Hardware: Widerstände in PB0–PB7 und RESTORE von 330 Ω auf **100 Ω** geändert. Mit 330 Ω lag der Low-Pegel am C64 bei 0,69 V (CIA-Grenze 0,8 V) – kurze Tastendrücke gingen manchmal verloren. Mit 100 Ω ca. 0,3 V.
- Firmware unverändert.

### English

- Hardware: resistors in PB0–PB7 and RESTORE changed from 330 Ω to **100 Ω**. With 330 Ω the low level at the C64 was 0.69 V (CIA limit 0.8 V) – short key presses were sometimes missed. With 100 Ω about 0.3 V.
- Firmware unchanged.

## v0.9.0 – 2026-09-30

### Deutsch

Erste öffentliche Version (funktionierender Prototyp auf Lochraster).

- Komplette C64-Tastaturmatrix plus RESTORE mit dem Pico 2 W nachgebildet, beliebig viele Tasten gleichzeitig
- Kern 1 reagiert in ca. 70 ns auf die Spaltenauswahl des C64 (Tabelle im RAM)
- Bluetooth-LE-Dienst kompatibel zur Blue-64-Keyboard-App (iPhone und Android), Erweiterung für volle Matrix
- Tastendruck 60 ms / Loslassen 30 ms gehalten, Warteschlange – auch kurze Tipper kommen an
- Fordert 15–30 ms Verbindungsintervall an (schnell auch mit iPhone)
- Text tippen lassen, USB-Konsole mit Tasten-Protokoll
- Nur 17 Widerstände und 1 Diode nötig, Versorgung aus dem C64

### English

First public release (working prototype on perfboard).

- Emulates the complete C64 keyboard matrix plus RESTORE with a Pico 2 W, any number of keys at once
- Core 1 reacts in about 70 ns to the column selected by the C64 (lookup table in RAM)
- Bluetooth LE service compatible with the Blue-64 Keyboard app (iPhone and Android), full-matrix extension
- Key presses held 60 ms, releases 30 ms, queued – even short taps arrive
- Requests a 15–30 ms connection interval (fast with iPhones too)
- Text feed, USB console with key log
- Only 17 resistors and 1 diode needed, powered by the C64
