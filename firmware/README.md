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

## Module

| Datei | Aufgabe | AP |
|---|---|---|
| `main_usercode.cpp` | USER-CODE-Abschnitte für `main.cpp` | AP1 |
