/*
 * berechnung.cpp – Zeitkonstante aus der Sprungantwort (AP14, Rolle C)
 */

#include "berechnung.hpp"
#include "events.hpp"
#include "zustandsautomat.hpp"
#include <cmath>
#include <cstdio>

#define LN_20  2.995732f   /* t95 = T * ln(20) */

static float   zeitkonstanten_s[MESS_DURCHLAEUFE];   /* T je Durchlauf */
static uint8_t anzahl_werte = 0;

volatile float t_ergebnis_s = 0.0f;   /* global -> im Debugger sichtbar */

/* zentrierter Mittelwert um Wert i (am Rand entsprechend schmaler) */
static float geglaettet(const Messwert *puffer, uint16_t anzahl, uint16_t i)
{
  uint16_t breite = GLAETTUNG;
  if (i < breite)
  {
    breite = i;
  }
  if (anzahl - 1 - i < breite)
  {
    breite = (uint16_t)(anzahl - 1 - i);
  }

  uint32_t summe = 0;
  for (uint16_t k = i - breite; k <= i + breite; k++)
  {
    summe += puffer[k].wert;
  }
  return (float)summe / (float)(2 * breite + 1);
}

float zeitkonstante_berechnen(const Messwert *puffer, uint16_t anzahl, uint16_t startwert)
{
  if (anzahl < MIN_PROBEN_BIS_T)
  {
    return -1.0f;
  }

  /* U_end: Mittelwert der letzten 10 % */
  uint16_t n_ende = anzahl / 10;
  uint32_t summe  = 0;
  for (uint16_t i = anzahl - n_ende; i < anzahl; i++)
  {
    summe += puffer[i].wert;
  }
  float u_0   = (float)startwert;
  float u_end = (float)summe / (float)n_ende;
  float hub   = u_end - u_0;
  if (hub <= 0.0f)
  {
    return -1.0f;
  }

  /* erste Überschreitung der 95-%-Schwelle suchen und linear interpolieren */
  float schwelle = u_0 + 0.95f * hub;
  float u_vor = u_0;    /* Wert vor dem ersten Abtastwert: U_0 bei t = 0 */
  float t_vor = 0.0f;
  for (uint16_t i = 0; i < anzahl; i++)
  {
    float u_nach = geglaettet(puffer, anzahl, i);
    float t_nach = (float)puffer[i].zeit_us;
    if (u_nach >= schwelle)
    {

      float t95_us = t_vor;
      if (u_nach > u_vor)
      {
        t95_us = t_vor + (schwelle - u_vor) * (t_nach - t_vor) / (u_nach - u_vor);
      }
      return t95_us * 1.0e-6f / LN_20;
    }
    u_vor = u_nach;
    t_vor = t_nach;
  }
  return -1.0f;
}

float mittelwert_ohne_ausreisser(const float *werte, uint8_t anzahl, uint8_t *gueltig)
{
  *gueltig = 0;
  if (anzahl == 0)
  {
    return 0.0f;
  }

  /* Median: Kopie sortieren (Insertion Sort, nur wenige Werte) */
  float sortiert[MESS_DURCHLAEUFE];
  for (uint8_t i = 0; i < anzahl; i++)
  {
    float wert = werte[i];
    int8_t j = (int8_t)(i - 1);
    while (j >= 0 && sortiert[j] > wert)
    {
      sortiert[j + 1] = sortiert[j];
      j--;
    }
    sortiert[j + 1] = wert;
  }
  float median = (anzahl % 2 == 1) ? sortiert[anzahl / 2]
                                   : 0.5f * (sortiert[anzahl / 2 - 1] + sortiert[anzahl / 2]);

  /* nur Werte nahe am Median mitteln */
  float summe = 0.0f;
  for (uint8_t i = 0; i < anzahl; i++)
  {
    if (fabsf(werte[i] - median) <= AUSREISSER_GRENZE * median)
    {
      summe += werte[i];
      (*gueltig)++;
    }
  }
  return (*gueltig > 0) ? summe / (float)(*gueltig) : 0.0f;
}

void zeit_formatieren(char *text, uint8_t laenge, float t_s)
{
  if (t_s < 1.0f)
  {
    snprintf(text, laenge, "%.2f ms", (double)(t_s * 1000.0f));
  }
  else
  {
    snprintf(text, laenge, "%.3f s", (double)t_s);
  }
}

/* ---------------- Events ---------------- */

void CalculationEvent::handleEvent()
{
  if (zustand_aktuell() != Zustand::BETRIEB || !messung_bereich_pruefen())
  {
    return;   /* abgebrochen, Messbereich gewechselt oder Fehler */
  }
  if (messung_durchlauf() == 0)
  {
    anzahl_werte = 0;   /* neue Messung */
  }

  float t = zeitkonstante_berechnen(messung_puffer(), messung_anzahl(), messung_startwert());
  printf("Durchlauf %u: T = %.3f ms\r\n", (unsigned)(messung_durchlauf() + 1), (double)(t * 1000.0f));
  if (t > 0.0f && anzahl_werte < MESS_DURCHLAEUFE)
  {
    zeitkonstanten_s[anzahl_werte] = t;
    anzahl_werte++;
  }
  if (MESSREIHE_AUSGEBEN)
  {
    messung_reihe_ausgeben();
  }
  messung_naechster_durchlauf();
}

void FinalCalculationEvent::handleEvent()
{
  if (zustand_aktuell() != Zustand::BETRIEB)
  {
    return;
  }

  uint8_t gueltig = 0;
  float t = mittelwert_ohne_ausreisser(zeitkonstanten_s, anzahl_werte, &gueltig);
  if (gueltig == 0)
  {
    zustand_fehler("Keine gueltige", "Messung");
    return;
  }
  t_ergebnis_s = t;

  float abweichung = (t - T_THEORIE_S) / T_THEORIE_S * 100.0f;
  printf("Ergebnis: T = %.4f ms aus %u/%u Werten, Theorie %.4f ms, Abweichung %+.1f %%\r\n",
         (double)(t * 1000.0f), (unsigned)gueltig, (unsigned)anzahl_werte,
         (double)(T_THEORIE_S * 1000.0f), (double)abweichung);

  char zeit[12];
  char zeile1[17];
  char zeile2[17];
  zeit_formatieren(zeit, sizeof(zeit), t);
  snprintf(zeile1, sizeof(zeile1), "T = %s", zeit);
  snprintf(zeile2, sizeof(zeile2), "Abw. %+.1f %%", (double)abweichung);
  zustand_ergebnis(zeile1, zeile2);
}
