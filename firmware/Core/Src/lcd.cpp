/*
 * lcd.cpp – LCD 16x2 über PCF8574 (AP5, Rolle D)
 */

#include "lcd.hpp"
#include "events.hpp"
#include "main.h"
#include <cstdio>
#include <cstring>

extern I2C_HandleTypeDef hi2c1;

#define LCD_RS            0x01   /* 0 = Befehl, 1 = Zeichen        */
#define LCD_EN            0x04   /* fallende Flanke übernimmt Daten */
#define LCD_LICHT         0x08   /* Hintergrundbeleuchtung an       */
#define LCD_I2C_TIMEOUT   10     /* ms */

static bool lcd_vorhanden = false;   /* false -> nur Ausgabe über UART */

static void lcd_i2c_senden(uint8_t daten)
{
  HAL_I2C_Master_Transmit(&hi2c1, LCD_I2C_ADRESSE, &daten, 1, LCD_I2C_TIMEOUT);
}

static void lcd_halbbyte_senden(uint8_t halbbyte, uint8_t rs)
{
  uint8_t daten = (uint8_t)((halbbyte << 4) | rs | LCD_LICHT);
  lcd_i2c_senden(daten | LCD_EN);   /* EN = 1 */
  lcd_i2c_senden(daten);            /* EN = 0 -> LCD übernimmt D4..D7 */
}

static void lcd_byte_senden(uint8_t wert, uint8_t rs)
{
  lcd_halbbyte_senden((uint8_t)(wert >> 4), rs);     /* oberes Halbbyte zuerst */
  lcd_halbbyte_senden((uint8_t)(wert & 0x0F), rs);
}

static void lcd_befehl(uint8_t befehl)
{
  lcd_byte_senden(befehl, 0);
}

void lcd_init()
{
  lcd_vorhanden = (HAL_I2C_IsDeviceReady(&hi2c1, LCD_I2C_ADRESSE, 3, LCD_I2C_TIMEOUT) == HAL_OK);
  if (!lcd_vorhanden)
  {
    printf("LCD nicht gefunden (Adresse 0x%02X)\r\n", LCD_I2C_ADRESSE >> 1);
    return;
  }

  /* Initialisierung laut HD44780-Datenblatt: dreimal 8-Bit-Modus, dann 4-Bit */
  HAL_Delay(50);
  lcd_halbbyte_senden(0x03, 0);
  HAL_Delay(5);
  lcd_halbbyte_senden(0x03, 0);
  HAL_Delay(1);
  lcd_halbbyte_senden(0x03, 0);
  HAL_Delay(1);
  lcd_halbbyte_senden(0x02, 0);   /* ab hier 4-Bit-Modus */

  lcd_befehl(0x28);               /* 4 Bit, 2 Zeilen, 5x8 Punkte    */
  lcd_befehl(0x0C);               /* Anzeige an, Cursor aus         */
  lcd_befehl(0x06);               /* Cursor nach jedem Zeichen +1   */
  lcd_loeschen();
}

void lcd_loeschen()
{
  if (!lcd_vorhanden)
  {
    return;
  }
  lcd_befehl(0x01);
  HAL_Delay(2);                   /* Löschen dauert ca. 1,5 ms */
}

void lcd_zeile_schreiben(uint8_t zeile, const char *text)
{
  if (!lcd_vorhanden)
  {
    return;
  }
  lcd_befehl((uint8_t)(0x80 | (zeile == 0 ? 0x00 : 0x40)));   /* Cursor an Zeilenanfang */

  /* immer 16 Zeichen schreiben, Rest mit Leerzeichen -> alter Text verschwindet */
  bool ende = false;
  for (uint8_t i = 0; i < LCD_SPALTEN; i++)
  {
    if (text[i] == '\0')
    {
      ende = true;
    }
    lcd_byte_senden((uint8_t)(ende ? ' ' : text[i]), LCD_RS);
  }
}

void anzeige_senden(const char *zeile1, const char *zeile2)
{
  strncpy(display_event.zeile1, zeile1, LCD_SPALTEN);
  display_event.zeile1[LCD_SPALTEN] = '\0';
  strncpy(display_event.zeile2, zeile2, LCD_SPALTEN);
  display_event.zeile2[LCD_SPALTEN] = '\0';
  event_einreihen(&display_event);
}

void DisplayEvent::handleEvent()
{
  lcd_zeile_schreiben(0, zeile1);
  lcd_zeile_schreiben(1, zeile2);
  printf("[LCD] %-16s | %s\r\n", zeile1, zeile2);   /* Kontrolle über UART */
}
