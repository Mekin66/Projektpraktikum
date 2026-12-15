/*
 * messung.hpp – Sprungantwort des RC-Glieds aufnehmen (AP13, Rolle C)
 *
 * Schaltung (AP11):
 *
 *   RC_OUT (PF15, D2) ---[ R ]---+--- ADC1_IN3 (PA3, A0)
 *                                |
 *                               [C]
 *                                |
 *                               GND
 *
 * Ablauf eines Durchlaufs:
 *   1. Entladen:  RC_OUT = 0 V, warten bis U_C < 1 % (5 Werte hintereinander)
 *   2. Sprung:    PWMEvent gibt den Sprung frei, der ADC-Interrupt setzt
 *                 RC_OUT = 3,3 V direkt nach einer Wandlung
 *                 -> Abtastwert k liegt bei (k + 1) * Abtastperiode nach dem Sprung
 *   3. Laden:     Messwerte mit Zeitstempel puffern, bis 10 T erreicht sind
 *                 (T grob über die 63-%-Schwelle, ab 10 T ist U_end auf 0,005 % genau)
 *   4. Auswerten: CalculationEvent
 *
 * Abtastung: TIM2 (TRGO = Update) startet ADC1 mit fester Rate.
 * Messbereiche (automatisch, beginnend beim schnellsten):
 *   100 us -> T = 1 ms ... 20 ms, 1 ms -> T bis 200 ms, 10 ms -> T bis 2 s
 *
 * Fehlerfälle (AP15), jeweils Meldung auf dem LCD und über Cleanup nach Idle:
 *   T zu klein        63 % nach < 10 Werten bei 100 us -> C fehlt / R kurz
 *   T zu groß         auch bei 10 ms Abtastperiode nicht eingeschwungen
 *   kein Signal       U_C bleibt eingeschwungen unter 2 % -> R offen / C kurz
 *   Hub zu klein      U_C schwingt unter 63 % ein -> Kontakt / Verdrahtung
 *   kein Bauteil      U_C fällt nicht unter 1 % (z. B. offener ADC-Eingang)
 *   Timeout / ADC     keine Abtastwerte mehr oder ADC-Überlauf
 */

#ifndef MESSUNG_HPP
#define MESSUNG_HPP

#include <cstdint>

#define MESS_PUFFER_GROESSE  2000
#define MESS_DURCHLAEUFE     5
#define MESSBEREICHE         3
#define MESSREIHE_AUSGEBEN   0      /* 1 -> jede Messreihe als CSV über UART */

/* Demo-Modus: Vorführung ohne Bauteile. Die Firmware rechnet das RC-Glied
   selbst nach und ersetzt damit die ADC-Werte. Alles andere (Timer, ADC-
   Interrupt, Events, Berechnung, Anzeige) läuft wie mit echter Schaltung.
   Für Messungen mit echtem RC-Glied unbedingt auf 0 setzen! */
#define DEMO_OHNE_BAUTEILE   0
#define DEMO_TOLERANZ        1.03f  /* Demo-C liegt 3 % über dem Nennwert */

#define ADC_MAX              4095
#define ENTLADE_SCHWELLE     (ADC_MAX / 100)            /* < 1 % -> entladen        */
#define ENTLADE_PROBEN       5                          /* so oft hintereinander    */
#define SCHWELLE_63          ((ADC_MAX * 632) / 1000)   /* 63,2 % -> Zeit ~ T       */
#define WARTE_FAKTOR         10                         /* bis 10 T aufnehmen       */
#define MIN_PROBEN_BIS_T     10                         /* T >= 10 Abtastwerte lang */
#define KEIN_SIGNAL_GRENZE   (ADC_MAX / 50)             /* AP15: < 2 % = kein Signal */
#define RUHE_GRENZE          (ADC_MAX / 100)            /* AP15: Anstieg < 1 % = eingeschwungen */
#define ENTLADE_TIMEOUT_MS   15000                      /* AP15: 2 s * 4,6 + Reserve */

struct Messwert
{
  uint32_t zeit_us;   /* Zeit seit dem Sprung */
  uint16_t wert;      /* ADC-Wert 0..4095     */
};

void messung_init();
void messung_starten();                  /* beim Eintritt in Betrieb          */
void messung_abbrechen();                /* Cleanup: Ausgang aus, ADC stoppen */
void messung_abtastwert(uint16_t wert);  /* aus HAL_ADC_ConvCpltCallback      */
void messung_adc_fehler();               /* aus HAL_ADC_ErrorCallback (AP15)  */
void messung_zeit_pruefen();             /* Timeouts, zyklisch im Betrieb     */

bool messung_bereich_pruefen();          /* false -> Durchlauf wird wiederholt oder Fehler */
void messung_naechster_durchlauf();      /* nächster Durchlauf oder FinalCalculationEvent  */
void messung_reihe_ausgeben();           /* CSV über UART                                  */

const Messwert *messung_puffer();
uint16_t        messung_anzahl();
uint16_t        messung_startwert();     /* ADC-Wert direkt vor dem Sprung */
uint8_t         messung_durchlauf();     /* 0 .. MESS_DURCHLAEUFE - 1      */

extern volatile uint16_t adc_wert;       /* letzter ADC-Wert (Debugger) */

#endif /* MESSUNG_HPP */
