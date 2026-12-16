/*
 * events.cpp – Event-Queue und Test-Events (AP2, Rolle A)
 */

#include "events.hpp"
#include "main.h"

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
