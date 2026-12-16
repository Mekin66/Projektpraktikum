/*
 * taster.cpp – blauer Taster B1 per EXTI-Interrupt (AP3, Rolle B)
 */

#include "taster.hpp"
#include "events.hpp"
#include "zustandsautomat.hpp"
#include "main.h"

volatile uint32_t taster_zaehler = 0;   /* global -> im Debugger sichtbar */
volatile uint32_t prell_zaehler  = 0;   /* AP10: verworfene Flanken        */

static uint32_t letzte_flanke_ms = 0;

void taster_interrupt()
{
  /* AP10: Entprellung über Zeitfenster */
  uint32_t jetzt = HAL_GetTick();
  if ((uint32_t)(jetzt - letzte_flanke_ms) < ENTPRELL_ZEIT_MS)
  {
    letzte_flanke_ms = jetzt;            /* Fenster verlängern, solange es prellt */
    prell_zaehler++;
    return;
  }
  letzte_flanke_ms = jetzt;

  if (HAL_GPIO_ReadPin(USER_Btn_GPIO_Port, USER_Btn_Pin) != GPIO_PIN_SET)
  {
    return;                              /* Loslassen -> kein Tastendruck */
  }

  Zustand zustand = zustand_aktuell();

  if (zustand == Zustand::CLEANUP)
  {
    return;                              /* im Cleanup Eingaben ignorieren */
  }

  taster_zaehler++;
  if (zustand == Zustand::BETRIEB)
  {
    event_einreihen(&cancel_event);      /* Abbruch wirkt sofort */
  }
  else
  {
    event_einreihen(&start_event);
  }
}
