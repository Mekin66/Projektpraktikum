/*
 * lcd.hpp – LCD 16x2 (HD44780) über I2C-Expander PCF8574 (AP5, Rolle D)
 *
 * Anschluss (Nucleo-144, Arduino-Header CN7):
 *   SCL -> PB8 (D15), SDA -> PB9 (D14), I2C1 mit 100 kHz
 *   VCC -> 5V, GND -> GND
 *
 * PCF8574-Bits:  P0 = RS, P1 = RW, P2 = EN, P3 = Hintergrundlicht, P4..P7 = D4..D7
 * Das LCD läuft im 4-Bit-Modus: jedes Byte wird als zwei Halbbytes gesendet.
 */

#ifndef LCD_HPP
#define LCD_HPP

#include <cstdint>

#define LCD_I2C_ADRESSE  (0x27 << 1)   /* 7-Bit-Adresse 0x27 (bei manchen Modulen 0x3F) */
#define LCD_SPALTEN      16

void lcd_init();
void lcd_loeschen();
void lcd_zeile_schreiben(uint8_t zeile, const char *text);   /* zeile 0 oder 1 */

/* Text über ein DisplayEvent ausgeben (aus dem Hauptprogramm, nicht aus ISR) */
void anzeige_senden(const char *zeile1, const char *zeile2);

#endif /* LCD_HPP */
