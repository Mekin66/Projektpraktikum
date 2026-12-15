/*
 * taster.hpp – blauer Taster B1 per EXTI-Interrupt (AP3, Rolle B)
 *
 *   USER_Btn -> PC13, gedrückt = HIGH, EXTI-Leitung 13 (EXTI15_10_IRQn)
 *
 * Idle/Ergebnis -> StartEvent, Betrieb -> CancelEvent, Cleanup -> ignorieren
 */

#ifndef TASTER_HPP
#define TASTER_HPP

#include <cstdint>

void taster_interrupt();   /* aus HAL_GPIO_EXTI_Callback (USER_Btn_Pin) */

extern volatile uint32_t taster_zaehler;   /* Anzahl erkannter Tastendrücke */

#endif /* TASTER_HPP */
