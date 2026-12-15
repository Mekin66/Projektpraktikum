/*
 * zustandsautomat.hpp – Ablaufsteuerung (AP6, Rolle A)
 *
 *   Idle --Taster--> Betrieb --fertig--> Ergebnis --Zeit--> Idle
 *                    Betrieb --Taster--> Cleanup  --Zeit--> Idle
 *
 * Im Cleanup werden alle Eingaben ignoriert.
 */

#ifndef ZUSTANDSAUTOMAT_HPP
#define ZUSTANDSAUTOMAT_HPP

#include <cstdint>

#define BETRIEB_DAUER_MS    5000   /* Sprint 1: Warteprozess statt Messung */
#define CLEANUP_DAUER_MS    2000
#define ERGEBNIS_DAUER_MS  10000

enum class Zustand : uint8_t
{
  IDLE,
  BETRIEB,
  CLEANUP,
  ERGEBNIS
};

void    zustand_init();
Zustand zustand_aktuell();          /* darf auch aus ISR gelesen werden */
void    zustand_zeit_pruefen();     /* zyklisch in der Hauptschleife    */

#endif /* ZUSTANDSAUTOMAT_HPP */
