/*
 * taster.hpp – blauer Taster B1 per EXTI-Interrupt (AP3, Rolle B)
 *
 *   USER_Btn -> PC13, gedrückt = HIGH, EXTI-Leitung 13 (EXTI15_10_IRQn)
 *
 * Idle/Ergebnis -> StartEvent, Betrieb -> CancelEvent, Cleanup -> ignorieren
 *
 * Entprellung (AP10): Interrupt bei steigender UND fallender Flanke.
 *   Jede Flanke innerhalb von ENTPRELL_ZEIT_MS nach der vorherigen gilt als
 *   Prellen und wird verworfen. Nur eine ruhige Flanke mit Pegel HIGH zählt
 *   als Tastendruck. Das Prellen beim Loslassen (auch steigende Flanken!)
 *   wird so ebenfalls ausgefiltert.
 */

#ifndef TASTER_HPP
#define TASTER_HPP

#include <cstdint>

#define ENTPRELL_ZEIT_MS  50   /* Prellen dauert typisch < 10 ms */

void taster_interrupt();   /* aus HAL_GPIO_EXTI_Callback (USER_Btn_Pin) */

extern volatile uint32_t taster_zaehler;   /* Anzahl erkannter Tastendrücke  */
extern volatile uint32_t prell_zaehler;    /* AP10: verworfene Flanken     */

#endif /* TASTER_HPP */
