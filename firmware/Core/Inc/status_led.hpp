/*
 * status_led.hpp – LED-Statusanzeige (AP4, Rolle B)
 *
 *   LD1 grün dauerhaft  -> bereit (Idle)
 *   LD1 grün blinkend   -> Betrieb (Messung läuft)
 *   LD3 rot             -> Cleanup (Abbruch / Fehler)
 *   LD2 blau            -> Ergebnis
 *
 * Das Blinken übernimmt TIM4 per Interrupt (kein HAL_Delay):
 *   Timertakt / (Prescaler + 1) = 10 kHz, / (2499 + 1) = 4 Hz Interrupt
 *   -> LD1 wird alle 250 ms umgeschaltet = 2 Hz Blinken
 *   Prescaler und Period setzt led_init() aus dem tatsächlichen Timertakt.
 */

#ifndef STATUS_LED_HPP
#define STATUS_LED_HPP

void led_init();        /* TIM4-Interrupt starten, alle LEDs aus */
void led_bereit();
void led_betrieb();
void led_cleanup();
void led_ergebnis();
void led_blink_tick();  /* aus HAL_TIM_PeriodElapsedCallback (TIM4) */

#endif /* STATUS_LED_HPP */
