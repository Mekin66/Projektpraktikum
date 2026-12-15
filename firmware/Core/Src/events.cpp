/*
 * events.cpp – Event-Queue und Test-Events (AP2, Rolle A)
 */

#include "events.hpp"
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

void DisplayEvent::handleEvent()          { printf("DisplayEvent: %s | %s\r\n", zeile1, zeile2); } /* AP5  */
void StartEvent::handleEvent()            { printf("StartEvent\r\n"); }                             /* AP6  */
void CancelEvent::handleEvent()           { printf("CancelEvent\r\n"); }                            /* AP6  */
void PWMEvent::handleEvent()              { printf("PWMEvent %d\r\n", ein); }                       /* AP13 */
void StartMeasureEvent::handleEvent()     { printf("StartMeasureEvent\r\n"); }                      /* AP13 */
void CalculationEvent::handleEvent()      { printf("CalculationEvent\r\n"); }                       /* AP14 */
void FinalCalculationEvent::handleEvent() { printf("FinalCalculationEvent\r\n"); }                  /* AP14 */

/* ---------------- feste Event-Objekte ---------------- */

TestEventGreen        test_event_green;
TestEventRed          test_event_red;
TestEventGreenBlink   test_event_green_blink;
DisplayEvent          display_event;
StartEvent            start_event;
CancelEvent           cancel_event;
PWMEvent              pwm_ein_event(true);
PWMEvent              pwm_aus_event(false);
StartMeasureEvent     start_measure_event;
CalculationEvent      calculation_event;
FinalCalculationEvent final_calculation_event;
