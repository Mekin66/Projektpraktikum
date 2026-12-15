/*
 * zustandsautomat.cpp – Ablaufsteuerung (AP6, Rolle A)
 */

#include "zustandsautomat.hpp"
#include "events.hpp"
#include "status_led.hpp"
#include "lcd.hpp"
#include "main.h"
#include <cstdio>

static volatile Zustand zustand = Zustand::IDLE;
static uint32_t eintritt_ms = 0;   /* Zeitpunkt des letzten Zustandswechsels */

/* Zustand wechseln und Eintrittsaktionen ausführen */
static void zustand_wechseln(Zustand neu)
{
  zustand     = neu;
  eintritt_ms = HAL_GetTick();

  switch (neu)
  {
    case Zustand::IDLE:
      led_bereit();
      anzeige_senden("Bereit", "Taster: Start");
      break;

    case Zustand::BETRIEB:
      led_betrieb();
      anzeige_senden("Messung laeuft", "Taster: Abbruch");
      break;

    case Zustand::CLEANUP:
      led_cleanup();
      anzeige_senden("Abbruch", "Bitte warten");
      break;

    case Zustand::ERGEBNIS:
      led_ergebnis();
      anzeige_senden("Fertig", "Ergebnis folgt");   /* Sprint 1: Platzhalter */
      break;
  }
  printf("Zustand -> %d\r\n", (int)neu);
}

void zustand_init()
{
  zustand_wechseln(Zustand::IDLE);
}

Zustand zustand_aktuell()
{
  return zustand;
}

void zustand_zeit_pruefen()
{
  uint32_t dauer = HAL_GetTick() - eintritt_ms;   /* auch bei Überlauf richtig */

  switch (zustand)
  {
    case Zustand::BETRIEB:
      if (dauer >= BETRIEB_DAUER_MS)   /* Warteprozess fester Dauer beendet */
      {
        zustand_wechseln(Zustand::ERGEBNIS);
      }
      break;

    case Zustand::CLEANUP:
      if (dauer >= CLEANUP_DAUER_MS)
      {
        zustand_wechseln(Zustand::IDLE);
      }
      break;

    case Zustand::ERGEBNIS:
      if (dauer >= ERGEBNIS_DAUER_MS)
      {
        zustand_wechseln(Zustand::IDLE);
      }
      break;

    default:
      break;
  }
}

/* ---------------- Events ---------------- */

void StartEvent::handleEvent()
{
  printf("StartEvent\r\n");
  if (zustand == Zustand::IDLE)
  {
    zustand_wechseln(Zustand::BETRIEB);
  }
  else if (zustand == Zustand::ERGEBNIS)
  {
    zustand_wechseln(Zustand::IDLE);   /* Taster quittiert das Ergebnis */
  }
  /* Betrieb: dafür gibt es CancelEvent, Cleanup: Eingaben ignorieren */
}

void CancelEvent::handleEvent()
{
  printf("CancelEvent\r\n");
  if (zustand == Zustand::BETRIEB)
  {
    zustand_wechseln(Zustand::CLEANUP);
  }
}
