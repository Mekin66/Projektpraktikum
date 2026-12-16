/*
 * anzeige.cpp – Nutzerführung über das LCD (AP12, Rolle D)
 */

#include "anzeige.hpp"
#include "lcd.hpp"
#include "berechnung.hpp"
#include "messung.hpp"
#include <cstdio>

void anzeige_start()
{
  anzeige_senden("RC-Tester  T=RC", "Gruppe IC");
}

void anzeige_idle()
{
#if DEMO_OHNE_BAUTEILE
  anzeige_senden("Bereit (DEMO)", "Taster = Start");   /* Demo immer sichtbar */
#else
  anzeige_senden("Bereit: RC an", "A0+D2, Taster");
#endif
}

void anzeige_betrieb(uint8_t durchlauf, uint8_t anzahl)
{
  char zeile1[24];   /* länger als 16: anzeige_senden() kürzt */
  snprintf(zeile1, sizeof(zeile1), "Messe Lauf %u/%u", (unsigned)durchlauf, (unsigned)anzahl);
  anzeige_senden(zeile1, "Taster = Abbruch");
}

void anzeige_abbruch()
{
  anzeige_senden("Abgebrochen", "Bitte warten...");
}

void anzeige_ergebnis(float t_s, float abweichung_prozent)
{
  char zeit[12];
  char zeile1[24];   /* länger als 16: anzeige_senden() kürzt */
  char zeile2[24];
  zeit_formatieren(zeit, sizeof(zeit), t_s);
  snprintf(zeile1, sizeof(zeile1), "T = %s", zeit);
  snprintf(zeile2, sizeof(zeile2), "R*C: %+.1f %%", (double)abweichung_prozent);
  anzeige_senden(zeile1, zeile2);
}

void anzeige_fehler(const char *zeile1, const char *zeile2)
{
  anzeige_senden(zeile1, zeile2);
}
