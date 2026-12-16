/*
 * messung.cpp – Sprungantwort des RC-Glieds aufnehmen (AP13, Rolle C)
 */

#include "messung.hpp"
#include "events.hpp"
#include "zustandsautomat.hpp"
#include "takt.hpp"
#include "anzeige.hpp"
#include "berechnung.hpp"
#include "main.h"
#include <cmath>
#include <cstdio>

extern ADC_HandleTypeDef hadc1;
extern TIM_HandleTypeDef htim2;

enum class Phase : uint8_t
{
  AUS,
  ENTLADEN,
  BEREIT,     /* entladen, wartet auf PWMEvent      */
  SPRUNG,     /* nächster ADC-Interrupt setzt Sprung */
  LADEN,
  FERTIG
};

static const uint32_t periode_us[MESSBEREICHE] = { 100, 1000, 10000 };

static Messwert puffer[MESS_PUFFER_GROESSE];

static volatile Phase    phase           = Phase::AUS;
static volatile uint16_t anzahl          = 0;   /* belegte Pufferplätze         */
static volatile uint16_t index_63        = 0;   /* Wert-Nr. bei 63 %, 0 = noch nicht */
static volatile uint16_t stopp_index     = MESS_PUFFER_GROESSE;
static volatile uint8_t  entlade_zaehler = 0;
static volatile uint16_t startwert       = 0;
static volatile uint32_t periode         = 100; /* aktuelle Abtastperiode in us */

static bool    messung_laeuft = false;
static uint8_t messbereich    = 0;
static uint8_t durchlauf      = 0;

static uint32_t          durchlauf_start_ms = 0;       /* AP15: für Timeouts */
static volatile bool     adc_fehler         = false;   /* AP15: Überlauf o. Ä. */
static volatile uint32_t proben_zaehler     = 0;       /* AP15: Werte seit Durchlaufstart */

volatile uint16_t adc_wert = 0;

#if DEMO_OHNE_BAUTEILE
/* ---------------- Demo-Modus: RC-Glied als Rechenmodell ---------------- */
static volatile bool demo_ausgang = false;   /* Zustand von RC_OUT          */
static float    demo_u            = 0.6f;    /* U_C / 3,3 V, C teilgeladen  */
static float    demo_faktor       = 1.0f;    /* e^(-Periode / T) je Wert    */
static uint32_t demo_zufall       = 12345;   /* für etwas ADC-Rauschen      */

/* U_C nach einer Abtastperiode: u = ziel + (u - ziel) * e^(-Periode / T) */
static uint16_t demo_wert()
{
  float ziel = demo_ausgang ? 1.0f : 0.0f;
  demo_u = ziel + (demo_u - ziel) * demo_faktor;

  demo_zufall = demo_zufall * 1103515245u + 12345u;            /* einfacher Zufall */
  int32_t rauschen = (int32_t)((demo_zufall >> 16) % 7) - 3;   /* -3 .. +3 LSB      */
  int32_t wert = (int32_t)(demo_u * ADC_MAX + 0.5f) + rauschen;
  if (wert < 0)
  {
    wert = 0;
  }
  if (wert > ADC_MAX)
  {
    wert = ADC_MAX;
  }
  return (uint16_t)wert;
}
#endif

static void rc_ausgang(bool ein)
{
  HAL_GPIO_WritePin(RC_OUT_GPIO_Port, RC_OUT_Pin, ein ? GPIO_PIN_SET : GPIO_PIN_RESET);
#if DEMO_OHNE_BAUTEILE
  demo_ausgang = ein;
#endif
}

void messung_init()
{
  rc_ausgang(false);

  /* TIM2 zählt mit 1 MHz -> Period in us */
  __HAL_TIM_SET_PRESCALER(&htim2, timer_takt_apb1() / 1000000 - 1);
  htim2.Instance->EGR = TIM_EGR_UG;   /* Prescaler sofort übernehmen */
}

void messung_starten()
{
  messung_laeuft = true;
  messbereich    = 0;   /* mit dem schnellsten Bereich beginnen */
  durchlauf      = 0;
  adc_fehler     = false;
  HAL_ADC_Start_IT(&hadc1);
  event_einreihen(&start_measure_event);
}

void messung_abbrechen()
{
  messung_laeuft = false;
  phase          = Phase::AUS;
  HAL_TIM_Base_Stop(&htim2);
  HAL_ADC_Stop_IT(&hadc1);
  rc_ausgang(false);   /* Kondensator entladen */
}

/* ---------------- Interrupt: ein neuer ADC-Wert ---------------- */

void messung_abtastwert(uint16_t wert)
{
#if DEMO_OHNE_BAUTEILE
  wert = demo_wert();   /* ADC-Wert durch das Rechenmodell ersetzen */
#endif
  adc_wert = wert;
  proben_zaehler++;

  switch (phase)
  {
    case Phase::ENTLADEN:
      if (wert < ENTLADE_SCHWELLE)
      {
        entlade_zaehler++;
        if (entlade_zaehler >= ENTLADE_PROBEN)
        {
          phase = Phase::BEREIT;
          event_einreihen(&pwm_ein_event);
        }
      }
      else
      {
        entlade_zaehler = 0;
      }
      break;

    case Phase::SPRUNG:
      /* Sprung direkt nach der Wandlung: die nächste Wandlung startet genau
         eine Abtastperiode später -> Zeitstempel (k + 1) * periode */
      rc_ausgang(true);
      startwert   = wert;
      anzahl      = 0;
      index_63    = 0;
      stopp_index = MESS_PUFFER_GROESSE;
      phase       = Phase::LADEN;
      break;

    case Phase::LADEN:
      if (anzahl < MESS_PUFFER_GROESSE)
      {
        puffer[anzahl].zeit_us = (uint32_t)(anzahl + 1) * periode;
        puffer[anzahl].wert    = wert;
        anzahl++;
      }
      if (index_63 == 0 && wert >= SCHWELLE_63)
      {
        index_63 = anzahl;   /* grob: hier ist t ~ T */
        uint32_t stopp = (uint32_t)index_63 * WARTE_FAKTOR;
        stopp_index = (uint16_t)(stopp < MESS_PUFFER_GROESSE ? stopp : MESS_PUFFER_GROESSE);
      }
      if (anzahl >= stopp_index)
      {
        phase = Phase::FERTIG;
        HAL_TIM_Base_Stop(&htim2);
        event_einreihen(&calculation_event);
      }
      break;

    default:
      break;
  }
}

/* ---------------- Events ---------------- */

void StartMeasureEvent::handleEvent()
{
  if (!messung_laeuft)
  {
    return;   /* inzwischen abgebrochen */
  }

  HAL_TIM_Base_Stop(&htim2);
  periode = periode_us[messbereich];
  __HAL_TIM_SET_AUTORELOAD(&htim2, periode - 1);
#if DEMO_OHNE_BAUTEILE
  demo_faktor = expf(-(float)periode * 1.0e-6f / (T_THEORIE_S * DEMO_TOLERANZ));
#endif
  __HAL_TIM_SET_COUNTER(&htim2, 0);

  rc_ausgang(false);
  entlade_zaehler    = 0;
  proben_zaehler     = 0;
  durchlauf_start_ms = HAL_GetTick();
  phase              = Phase::ENTLADEN;
  HAL_TIM_Base_Start(&htim2);   /* ab jetzt tastet der ADC mit 1 / periode ab */

  anzeige_betrieb((uint8_t)(durchlauf + 1), MESS_DURCHLAEUFE);
  printf("Durchlauf %u/%u, Abtastperiode %lu us\r\n",
         (unsigned)(durchlauf + 1), (unsigned)MESS_DURCHLAEUFE, (unsigned long)periode);
}

void PWMEvent::handleEvent()
{
  if (!messung_laeuft)
  {
    return;
  }
  if (ein)
  {
    if (phase == Phase::BEREIT)
    {
      phase = Phase::SPRUNG;   /* Sprung im nächsten ADC-Interrupt */
    }
  }
  else
  {
    rc_ausgang(false);
  }
}

/* ---------------- Messbereich und Durchläufe ---------------- */

bool messung_bereich_pruefen()
{
  uint32_t benoetigt = (uint32_t)index_63 * WARTE_FAKTOR;

  if (index_63 != 0 && benoetigt <= MESS_PUFFER_GROESSE)
  {
    if (messbereich == 0 && index_63 < MIN_PROBEN_BIS_T)
    {
      zustand_fehler("T zu klein", "C fehlt/R kurz?");
      return false;
    }
    return true;   /* 10 T passen in den Puffer -> auswertbar */
  }

  /* AP15: 63 % nicht erreicht, Signal aber schon eingeschwungen? */
  uint16_t maximum = 0;
  for (uint16_t i = 0; i < anzahl; i++)
  {
    if (puffer[i].wert > maximum)
    {
      maximum = puffer[i].wert;
    }
  }
  bool eingeschwungen = (anzahl > 0) &&
                        ((int32_t)puffer[anzahl - 1].wert - (int32_t)puffer[anzahl / 2].wert < RUHE_GRENZE);
  if (eingeschwungen)
  {
    if (maximum < KEIN_SIGNAL_GRENZE)
    {
      zustand_fehler("Kein Signal", "R offen/C kurz?");
    }
    else
    {
      zustand_fehler("Hub zu klein", "Kontakt pruefen");
    }
    return false;
  }

  /* T zu groß für diesen Bereich -> langsamer abtasten und wiederholen */
  if (messbereich + 1 < MESSBEREICHE)
  {
    messbereich++;
    printf("Messbereich -> %lu us\r\n", (unsigned long)periode_us[messbereich]);
    event_einreihen(&start_measure_event);
    return false;
  }

  /* auch im langsamsten Bereich zu langsam */
  zustand_fehler("T zu gross", "> 2 s");
  return false;
}

/* ---------------- AP15: Timeouts und ADC-Fehler ---------------- */

void messung_adc_fehler()
{
  adc_fehler = true;   /* nur merken, Meldung im Hauptprogramm */
}

void messung_zeit_pruefen()
{
  if (!messung_laeuft)
  {
    return;
  }
  if (adc_fehler)
  {
    zustand_fehler("ADC-Fehler", "Bitte neu messen");
    return;
  }

  uint32_t dauer = HAL_GetTick() - durchlauf_start_ms;
  if (proben_zaehler == 0 && dauer > 1000)
  {
    zustand_fehler("Timeout", "keine Messwerte");   /* ADC/TIM2 liefert nichts */
  }
  else if (phase == Phase::ENTLADEN && dauer > ENTLADE_TIMEOUT_MS)
  {
    zustand_fehler("Kein Bauteil?", "Entladen fehlt");
  }
  else if (dauer > ENTLADE_TIMEOUT_MS + MESS_PUFFER_GROESSE * periode / 1000 + 1000)
  {
    zustand_fehler("Timeout", "keine Messwerte");
  }
}

void messung_naechster_durchlauf()
{
  durchlauf++;
  if (durchlauf < MESS_DURCHLAEUFE)
  {
    event_einreihen(&start_measure_event);
  }
  else
  {
    messung_laeuft = false;
    phase          = Phase::AUS;
    HAL_ADC_Stop_IT(&hadc1);
    rc_ausgang(false);
    event_einreihen(&final_calculation_event);
  }
}

void messung_reihe_ausgeben()
{
  printf("zeit_us;wert\r\n");
  for (uint16_t i = 0; i < anzahl; i++)
  {
    printf("%lu;%u\r\n", (unsigned long)puffer[i].zeit_us, (unsigned)puffer[i].wert);
  }
}

const Messwert *messung_puffer()    { return puffer; }
uint16_t        messung_anzahl()    { return anzahl; }
uint16_t        messung_startwert() { return startwert; }
uint8_t         messung_durchlauf() { return durchlauf; }
