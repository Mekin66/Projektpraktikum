/*
 * events.hpp – Event-Framework (AP2, Rolle A)
 *
 * Prinzip (Kursanleitung Anhang C):
 *   - jedes Ereignis ist ein Objekt einer von Event abgeleiteten Klasse
 *   - Ereignisse werden mit event_einreihen() in eine std::queue<Event*> gelegt
 *   - die Hauptschleife ruft events_abarbeiten() auf, das handleEvent()
 *     jedes Events der Reihe nach ausführt
 *
 * Abweichung von Anhang C: kein new/delete
 *   Events werden auch aus Interrupts eingereiht. Speicher anfordern (malloc)
 *   ist im Interrupt nicht sicher. Deshalb gibt es von jedem Event ein festes
 *   Objekt (unten als extern deklariert), und die Queue benutzt einen
 *   Ringpuffer fester Größe statt std::deque.
 */

#ifndef EVENTS_HPP
#define EVENTS_HPP

#include <cstdint>
#include <cstddef>
#include <queue>

#define EVENT_QUEUE_GROESSE  16   /* max. Anzahl wartender Events */

/* ---------------- Basisklasse ---------------- */

class Event
{
public:
  virtual ~Event() = default;
  virtual void handleEvent() = 0;   /* wird von events_abarbeiten() aufgerufen */
};

/* ---------------- Ringpuffer als Container für std::queue ---------------- */

/* stellt genau die Funktionen bereit, die std::queue benötigt */
template <typename T, std::size_t N>
class Ringpuffer
{
public:
  typedef T           value_type;
  typedef T &         reference;
  typedef const T &   const_reference;
  typedef std::size_t size_type;

  bool      empty() const { return anzahl == 0; }
  size_type size()  const { return anzahl; }

  reference       front()       { return daten[kopf]; }
  const_reference front() const { return daten[kopf]; }
  reference       back()        { return daten[(kopf + anzahl - 1) % N]; }
  const_reference back()  const { return daten[(kopf + anzahl - 1) % N]; }

  void push_back(const T &wert)
  {
    if (anzahl < N)   /* voll -> Event wird verworfen */
    {
      daten[(kopf + anzahl) % N] = wert;
      anzahl++;
    }
  }

  void pop_front()
  {
    if (anzahl > 0)
    {
      kopf = (kopf + 1) % N;
      anzahl--;
    }
  }

private:
  T         daten[N] = {};
  size_type kopf     = 0;   /* Index des ältesten Eintrags */
  size_type anzahl   = 0;   /* Anzahl belegter Plätze      */
};

/* ---------------- Schnittstelle der Event-Queue ---------------- */

void event_einreihen(Event *event);   /* aus Modulen und Interrupts */
void events_abarbeiten();             /* in der Hauptschleife        */

/* ---------------- Test-Events (AP2) ---------------- */

class TestEventGreen : public Event      /* LD1 grün an */
{
public:
  void handleEvent() override;
};

class TestEventRed : public Event        /* LD3 rot an */
{
public:
  void handleEvent() override;
};

class TestEventGreenBlink : public Event /* LD1 grün umschalten */
{
public:
  void handleEvent() override;
};

/* ---------------- Events des Messgeräts (Gerüst) ---------------- */

class DisplayEvent : public Event        /* Text auf dem LCD ausgeben */
{
public:
  void handleEvent() override;
  char zeile1[17] = "";                  /* 16 Zeichen + '\0' */
  char zeile2[17] = "";
};

class StartEvent : public Event          /* Taster im Ruhezustand */
{
public:
  void handleEvent() override;
};

class CancelEvent : public Event         /* Taster während der Messung */
{
public:
  void handleEvent() override;
};

class PWMEvent : public Event            /* Sprung am RC-Glied ein/aus */
{
public:
  explicit PWMEvent(bool ein) : ein(ein) {}
  void handleEvent() override;
  bool ein;
};

class StartMeasureEvent : public Event   /* einen Messdurchlauf starten */
{
public:
  void handleEvent() override;
};

class CalculationEvent : public Event    /* einen Durchlauf auswerten */
{
public:
  void handleEvent() override;
};

class FinalCalculationEvent : public Event /* alle Durchläufe zusammenfassen */
{
public:
  void handleEvent() override;
};

/* ---------------- feste Event-Objekte ---------------- */

extern TestEventGreen        test_event_green;
extern TestEventRed          test_event_red;
extern TestEventGreenBlink   test_event_green_blink;
extern DisplayEvent          display_event;
extern StartEvent            start_event;
extern CancelEvent           cancel_event;
extern PWMEvent              pwm_ein_event;
extern PWMEvent              pwm_aus_event;
extern StartMeasureEvent     start_measure_event;
extern CalculationEvent      calculation_event;
extern FinalCalculationEvent final_calculation_event;

#endif /* EVENTS_HPP */
