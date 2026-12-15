/*
 * taster.cpp – blauer Taster B1 per EXTI-Interrupt (AP3, Rolle B)
 */

#include "taster.hpp"
#include "events.hpp"
#include "zustandsautomat.hpp"

volatile uint32_t taster_zaehler = 0;   /* global -> im Debugger sichtbar */

void taster_interrupt()
{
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
