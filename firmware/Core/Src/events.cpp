/*
 * events.cpp – Event-Queue und Test-Events (AP2, Rolle A)
 */

#include "events.hpp"
#include "messung.hpp"
#include "zustandsautomat.hpp"
#include "main.h"
#include <cstdio>

/* ---------------- Event-Queue ---------------- */

static std::queue<Event *, Ringpuffer<Event *, EVENT_QUEUE_GROESSE>> event_queue;

void event_einreihen(Event *event)
{
  /* Interrupts kurz sperren, damit ISR und Hauptschleife die Queue
     nicht gleichzeitig verändern; alten Zustand danach wiederherstellen */
  uint32_t primask = __get_PRIMASK();
  __disable_irq();
  event_queue.push(event);
  __set_PRIMASK(primask);
}

void events_abarbeiten()
{
  while (1)
  {
    Event *event = nullptr;

    uint32_t primask = __get_PRIMASK();
    __disable_irq();
    if (!event_queue.empty())
    {
      event = event_queue.front();
      event_queue.pop();
    }
    __set_PRIMASK(primask);

    if (event == nullptr)
    {
      break;                 /* Queue leer */
    }
    event->handleEvent();    /* außerhalb der Sperre ausführen */
  }
}

/* ---------------- Test-Events ---------------- */

void TestEventGreen::handleEvent()
{
  HAL_GPIO_WritePin(LD1_GPIO_Port, LD1_Pin, GPIO_PIN_SET);
}

void TestEventRed::handleEvent()
{
  HAL_GPIO_WritePin(LD3_GPIO_Port, LD3_Pin, GPIO_PIN_SET);
}

void TestEventGreenBlink::handleEvent()
{
  HAL_GPIO_TogglePin(LD1_GPIO_Port, LD1_Pin);
}

/* ---------------- Gerüst: wird in den jeweiligen APs implementiert ---------------- */

void CalculationEvent::handleEvent()   /* AP14: hier folgt die Berechnung von T */
{
  if (zustand_aktuell() != Zustand::BETRIEB || !messung_bereich_pruefen())
  {
    return;
  }
  printf("Durchlauf %u: %u Werte aufgenommen\r\n",
         (unsigned)(messung_durchlauf() + 1), (unsigned)messung_anzahl());
  if (MESSREIHE_AUSGEBEN)
  {
    messung_reihe_ausgeben();
  }
  messung_naechster_durchlauf();
}

void FinalCalculationEvent::handleEvent()   /* AP14 */
{
  if (zustand_aktuell() == Zustand::BETRIEB)
  {
    zustand_ergebnis("Messung fertig", "");
  }
}

/* ---------------- feste Event-Objekte ---------------- */

TestEventGreen        test_event_green;
TestEventRed          test_event_red;
TestEventGreenBlink   test_event_green_blink;
DisplayEvent          display_event;
StartEvent            start_event;
CancelEvent           cancel_event;
PWMEvent              pwm_ein_event(true);
StartMeasureEvent     start_measure_event;
CalculationEvent      calculation_event;
FinalCalculationEvent final_calculation_event;
