# Firmware – Nucleo-F429ZI

C++-Firmware des RC-Bauteiltesters. Eigene Module liegen in `Core/Inc` und `Core/Src`, die USER-CODE-Abschnitte für die von CubeMX erzeugte `main.cpp` in [`main_usercode.cpp`](main_usercode.cpp).

## Projekt anlegen (AP1)

1. STM32CubeIDE: *File → New → STM32 Project*, Board **NUCLEO-F429ZI**, Name `nucleo-f429zi-systemidentification-framework`, *Targeted Language*: **C++**, Speicherort: dieser Ordner `firmware/`.
2. Peripherie im Standardmodus initialisieren lassen, dann die Einstellungen aus der Tabelle unten setzen und Code erzeugen.
3. `Core/Src/main.c` in `main.cpp` umbenennen (Kursanleitung Anhang B).
4. *Project → Properties → C/C++ Build → Settings → MCU Settings*: **Use float with printf** aktivieren, *Runtime library*: **Standard C**.
5. Die Abschnitte aus `main_usercode.cpp` in die gleichnamigen `USER CODE`-Blöcke von `main.cpp` kopieren und bauen.

## CubeMX-Einstellungen

| Peripherie | Pin | Einstellung | ab |
|---|---|---|---|
| USART3 (ST-LINK VCP) | PD8/PD9 | 115200 Baud 8N1 (Standard) | AP1 |
| LD1 / LD2 / LD3 | PB0 / PB7 / PB14 | GPIO_Output (Standard) | AP4 |
| TIM4 | – | Clock Source Internal, NVIC: TIM4 global interrupt an (Prescaler/Period setzt `led_init()`) | AP4 |
| USER_Btn (B1) | PC13 | GPIO_EXTI13, **Rising/Falling edge** (ab AP10, vorher Rising), NVIC: EXTI line[15:10] interrupts an | AP3/AP10 |
| I2C1 (LCD) | PB8 SCL / PB9 SDA | Standard Mode 100 kHz, Pins in CubeMX auf PB8/PB9 umstellen | AP5 |
| RC_OUT (Sprung) | PF15 (D2) | GPIO_Output, Label `RC_OUT`, Output level Low | AP11/AP13 |
| ADC1 (U_C) | PA3 (A0) = IN3 | 12 Bit, External Trigger: Timer 2 Trigger Out event, Rising edge, Sampling Time 480 Cycles, Prescaler PCLK2/4, NVIC: ADC1 global interrupt an | AP11/AP13 |
| TIM2 (Abtasttakt) | – | Clock Source Internal, Trigger Event Selection: **Update Event** (Prescaler/Period setzt der Code) | AP13 |

## Module

| Datei | Aufgabe | AP |
|---|---|---|
| `main_usercode.cpp` | USER-CODE-Abschnitte für `main.cpp` | AP1 |
| `events.hpp/.cpp` | Basisklasse `Event`, Event-Queue, Test-Events, Event-Gerüst | AP2 |
| `status_led.hpp/.cpp` | Statusanzeige über LD1–LD3, Blinken per TIM4-Interrupt | AP4 |
| `lcd.hpp/.cpp` | LCD 16×2 über PCF8574 (I²C), `DisplayEvent`, `anzeige_senden()` | AP5 |
| `zustandsautomat.hpp/.cpp` | Idle, Betrieb, Cleanup, Ergebnis; `StartEvent`, `CancelEvent` | AP6 |
| `taster.hpp/.cpp` | Taster per EXTI: `StartEvent` bzw. `CancelEvent` je nach Zustand, Entprellung über Zeitfenster | AP3/AP10 |
| `takt.hpp` | Timertakt zur Laufzeit, Timer unabhängig vom Systemtakt | AP4 |
| `messung.hpp/.cpp` | Sprung ausgeben, Abtastung TIM2 + ADC, Messreihe mit Zeitstempel, automatische Messbereiche, `PWMEvent`, `StartMeasureEvent` | AP13 |
| `berechnung.hpp/.cpp` | T nach 3T-Kriterium (95 %), Ausreißer über Median, Mittelwert, Vergleich mit R·C; `CalculationEvent`, `FinalCalculationEvent` | AP14 |
| Fehlerbehandlung | Timeouts, kein Bauteil, Kurzschluss, Messbereich, ADC-Fehler (in `messung`, `berechnung`) | AP15 |
| `anzeige.hpp/.cpp` | alle LCD-Texte der Nutzerführung (Start, Bereit, Lauf x/5, Abbruch, Ergebnis, Fehler) | AP12 |

## Demo-Modus ohne Bauteile

`DEMO_OHNE_BAUTEILE 1` in `messung.hpp` setzen: Die Firmware rechnet das RC-Glied (T = R_OHM · C_FARAD · 1,03) selbst nach und ersetzt damit die ADC-Werte. Timer, ADC-Interrupt, Events, Berechnung, Fehlerprüfung und Anzeige laufen unverändert; das LCD zeigt „Bereit (DEMO)“. Erwartetes Ergebnis mit 10 kΩ · 10 µF: T ≈ 103 ms, Abweichung ≈ +3 %. Für echte Messungen wieder auf `0` setzen.

## Schaltung (AP11)

```
RC_OUT (PF15, D2) ---[ R ]---+--- ADC1_IN3 (PA3, A0)
                             |
                            [C]
                             |
                            GND
```

Messbereich: T ≈ 1 ms … 2 s (automatische Wahl der Abtastperiode 100 µs / 1 ms / 10 ms). Vor der Messung `R_OHM` und `C_FARAD` in `berechnung.hpp` auf die eingesetzten Bauteile setzen (Theoriewert für die Abweichung). Mit `MESSREIHE_AUSGEBEN 1` in `messung.hpp` wird jede Messreihe als CSV über UART ausgegeben.

## Event-Schnittstelle

- Neues Event: Klasse von `Event` ableiten, `handleEvent()` implementieren, ein festes Objekt anlegen.
- Einreihen mit `event_einreihen(&objekt)` – erlaubt aus Modulen **und** Interrupts.
- Die Hauptschleife ruft `events_abarbeiten()` auf; `handleEvent()` läuft immer im Hauptprogramm, nie im Interrupt.
- Kein `new`/`delete`: Interrupts dürfen keinen Speicher anfordern, daher feste Objekte und eine Queue mit Ringpuffer fester Größe.
