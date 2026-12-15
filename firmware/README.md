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

## Module

| Datei | Aufgabe | AP |
|---|---|---|
| `main_usercode.cpp` | USER-CODE-Abschnitte für `main.cpp` | AP1 |
| `events.hpp/.cpp` | Basisklasse `Event`, Event-Queue, Test-Events, Event-Gerüst | AP2 |
| `status_led.hpp/.cpp` | Statusanzeige über LD1–LD3, Blinken per TIM4-Interrupt | AP4 |
| `lcd.hpp/.cpp` | LCD 16×2 über PCF8574 (I²C), `DisplayEvent`, `anzeige_senden()` | AP5 |
| `zustandsautomat.hpp/.cpp` | Idle, Betrieb, Cleanup, Ergebnis; `StartEvent`, `CancelEvent` | AP6 |
| `taster.hpp/.cpp` | Taster per EXTI: `StartEvent` bzw. `CancelEvent` je nach Zustand, Entprellung über Zeitfenster | AP3/AP10 |

## Event-Schnittstelle

- Neues Event: Klasse von `Event` ableiten, `handleEvent()` implementieren, ein festes Objekt anlegen.
- Einreihen mit `event_einreihen(&objekt)` – erlaubt aus Modulen **und** Interrupts.
- Die Hauptschleife ruft `events_abarbeiten()` auf; `handleEvent()` läuft immer im Hauptprogramm, nie im Interrupt.
- Kein `new`/`delete`: Interrupts dürfen keinen Speicher anfordern, daher feste Objekte und eine Queue mit Ringpuffer fester Größe.
