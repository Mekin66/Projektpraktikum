/*
 * zustandsautomat.hpp – Ablaufsteuerung (AP6, Rolle A)
 *
 *   Idle --Taster--> Betrieb --fertig--> Ergebnis --Zeit--> Idle
 *                    Betrieb --Taster--> Cleanup  --Zeit--> Idle
 *
 * Im Cleanup werden alle Eingaben ignoriert. Fehler führen ebenfalls über
 * Cleanup (mit Fehlermeldung) zurück nach Idle.
 */

#ifndef ZUSTANDSAUTOMAT_HPP
#define ZUSTANDSAUTOMAT_HPP

#include <cstdint>

#define CLEANUP_DAUER_MS    2000
#define FEHLER_DAUER_MS     5000   /* Fehlermeldung länger stehen lassen */
#define ERGEBNIS_DAUER_MS  15000   /* AP12: lange genug zum Ablesen */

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
void    zustand_ergebnis(float t_s, float abweichung_prozent);     /* Betrieb -> Ergebnis */
void    zustand_fehler(const char *zeile1, const char *zeile2);     /* Betrieb -> Cleanup  */

#endif /* ZUSTANDSAUTOMAT_HPP */
