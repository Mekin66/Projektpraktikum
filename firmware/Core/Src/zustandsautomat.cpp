/*
 * zustandsautomat.cpp – Ablaufsteuerung (AP6, Rolle A)
 */

#include "zustandsautomat.hpp"
#include "events.hpp"
#include "status_led.hpp"
#include "anzeige.hpp"
#include "messung.hpp"
#include "main.h"
#include <cstdio>

static volatile Zustand zustand = Zustand::IDLE;
static uint32_t eintritt_ms      = 0;   /* Zeitpunkt des letzten Zustandswechsels */
static uint32_t cleanup_dauer_ms = CLEANUP_DAUER_MS;

/* Zustand wechseln und Eintrittsaktionen ausführen */
static void zustand_wechseln(Zustand neu)
{
  zustand     = neu;
  eintritt_ms = HAL_GetTick();

  switch (neu)
  {
    case Zustand::IDLE:
      led_bereit();
      anzeige_idle();
      break;

    case Zustand::BETRIEB:
      led_betrieb();
      messung_starten();   /* Anzeige "Messe Lauf x/5" kommt von der Messung */
      break;

    case Zustand::CLEANUP:
      messung_abbrechen();   /* Ausgang aus, Abtastung stoppen */
      led_cleanup();
      break;

    case Zustand::ERGEBNIS:
      led_ergebnis();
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
      messung_zeit_pruefen();   /* AP15: Timeouts der Messung */
      break;

    case Zustand::CLEANUP:
      if (dauer >= cleanup_dauer_ms)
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

void zustand_ergebnis(float t_s, float abweichung_prozent)
{
  if (zustand == Zustand::BETRIEB)
  {
    zustand_wechseln(Zustand::ERGEBNIS);
    anzeige_ergebnis(t_s, abweichung_prozent);
  }
}

void zustand_fehler(const char *zeile1, const char *zeile2)
{
  if (zustand == Zustand::BETRIEB)
  {
    printf("Fehler: %s %s\r\n", zeile1, zeile2);
    cleanup_dauer_ms = FEHLER_DAUER_MS;
    zustand_wechseln(Zustand::CLEANUP);
    anzeige_fehler(zeile1, zeile2);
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
    cleanup_dauer_ms = CLEANUP_DAUER_MS;
    zustand_wechseln(Zustand::CLEANUP);
    anzeige_abbruch();
  }
}
