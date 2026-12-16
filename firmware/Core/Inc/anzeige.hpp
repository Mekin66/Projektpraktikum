/*
 * anzeige.hpp – Nutzerführung über das LCD (AP12, Rolle D)
 *
 * Alle Bildschirmtexte an einer Stelle (16 Zeichen je Zeile, keine Umlaute):
 *
 *   Start      "RC-Tester  T=RC" / "Gruppe IC"
 *   Idle       "Bereit: RC an"   / "A0+D2, Taster"
 *   Betrieb    "Messe Lauf 2/5"  / "Taster = Abbruch"
 *   Abbruch    "Abgebrochen"     / "Bitte warten..."
 *   Ergebnis   "T = 12.34 ms"    / "R*C: +2.1 %"
 *   Fehler     zwei Zeilen Klartext, z. B. "T zu gross" / "> 2 s"
 */

#ifndef ANZEIGE_HPP
#define ANZEIGE_HPP

#include <cstdint>

#define START_ANZEIGE_MS  2000

void anzeige_start();
void anzeige_idle();
void anzeige_betrieb(uint8_t durchlauf, uint8_t anzahl);
void anzeige_abbruch();
void anzeige_ergebnis(float t_s, float abweichung_prozent);
void anzeige_fehler(const char *zeile1, const char *zeile2);

#endif /* ANZEIGE_HPP */
