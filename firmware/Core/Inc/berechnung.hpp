/*
 * berechnung.hpp – Zeitkonstante aus der Sprungantwort (AP14, Rolle C)
 *
 * Verfahren: 3T-Kriterium (95 %)
 *   u(t) = U_0 + (U_end - U_0) * (1 - e^(-t/T))
 *   u(t95) = U_0 + 0,95 * (U_end - U_0)  ->  t95 = T * ln(20) ~ 3 T  ->  T = t95 / 3
 *   (genau: ln(20) = 2,996 -> Fehler 0,1 %, daher mit ln(20) gerechnet)
 *
 *   U_0   = ADC-Wert direkt vor dem Sprung
 *   U_end = Mittelwert der letzten 10 % der Messreihe (bei 9..10 T, > 99,99 %)
 *   t95   = lineare Interpolation zwischen den beiden Werten um die Schwelle,
 *           vorher zentrierter gleitender Mittelwert über 9 Werte, damit
 *           Rauschen die Schwelle nicht zu früh überschreitet
 *
 * Danach: Median aller Durchläufe, Werte mit mehr als 10 % Abweichung vom
 * Median sind Ausreißer, Mittelwert der übrigen, Vergleich mit R * C.
 */

#ifndef BERECHNUNG_HPP
#define BERECHNUNG_HPP

#include <cstdint>
#include "messung.hpp"

/* eingesetzte Bauteile -> Theoriewert (vor der Messung anpassen!) */
#define R_OHM              10000.0f    /* 10 kOhm */
#define C_FARAD            10.0e-6f    /* 10 uF   */
#define T_THEORIE_S        (R_OHM * C_FARAD)

#define AUSREISSER_GRENZE  0.10f       /* max. 10 % Abweichung vom Median */
#define GLAETTUNG          4           /* Mittelwert über 2 * 4 + 1 Werte  */
#define MIN_HUB            (ADC_MAX / 2)   /* AP15: Sprung muss > 50 % sein */
#define MIN_GUELTIG        3           /* AP15: so viele Durchläufe müssen passen */

/* T eines Durchlaufs in Sekunden, < 0 wenn nicht auswertbar */
float zeitkonstante_berechnen(const Messwert *puffer, uint16_t anzahl, uint16_t startwert);

/* Mittelwert ohne Ausreißer, gueltig = Anzahl verwendeter Werte */
float mittelwert_ohne_ausreisser(const float *werte, uint8_t anzahl, uint8_t *gueltig);

/* T als Text: "12.34 ms" bzw. "1.234 s" */
void zeit_formatieren(char *text, uint8_t laenge, float t_s);

#endif /* BERECHNUNG_HPP */
