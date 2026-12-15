/*
 * main_usercode.cpp – USER-CODE-Abschnitte für Core/Src/main.cpp
 *
 * Diese Datei wird nicht selbst kompiliert. Jeder Abschnitt gehört in den
 * gleichnamigen USER-CODE-Block der von CubeMX erzeugten main.cpp.
 *
 * Standard-Pinbelegung (Nucleo-144, aus UM1974):
 *   LD1 (grün)   -> PB0   (LD1_GPIO_Port / LD1_Pin)
 *   LD2 (blau)   -> PB7   (LD2_GPIO_Port / LD2_Pin)
 *   LD3 (rot)    -> PB14  (LD3_GPIO_Port / LD3_Pin)
 *   USER_Btn     -> PC13  (USER_Btn_GPIO_Port / USER_Btn_Pin), gedrückt = HIGH
 *   USART3 (VCP) -> PD8 TX / PD9 RX, 115200 Baud 8N1 über ST-LINK (huart3)
 */

/* USER CODE BEGIN Includes */
#include <cstdio>
#include <string>
#include <queue>
#include "events.hpp"
#include "status_led.hpp"
#include "lcd.hpp"
/* USER CODE END Includes */

/* USER CODE BEGIN PV */
uint32_t letzter_wechsel_ms = 0; /* AP4: Zeitpunkt des letzten Anzeigewechsels */
uint8_t  led_test_schritt   = 0; /* AP4: 0 bereit, 1 Betrieb, 2 Cleanup, 3 Ergebnis */
/* USER CODE END PV */

  /* USER CODE BEGIN 2 */
  /* AP1: Test, ob C++ und printf mit Gleitkommazahlen funktionieren */
  std::string text = "Projektsetup ok";
  printf("%s, float-Test: %.2f\r\n", text.c_str(), 3.14f);

  led_init();   /* AP4: TIM4-Interrupt für das Blinken starten */
  lcd_init();   /* AP5: LCD über I2C1 initialisieren */
  anzeige_senden("Hallo! RC-Tester", "Taster druecken");   /* AP5: Testausgabe */
  /* USER CODE END 2 */

  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
    /* AP4: Test der Statusanzeige, alle 3 s die nächste Anzeige */
    if ((uint32_t)(HAL_GetTick() - letzter_wechsel_ms) >= 3000)
    {
      letzter_wechsel_ms += 3000;
      switch (led_test_schritt)
      {
        case 0:  led_bereit();   break;
        case 1:  led_betrieb();  break;
        case 2:  led_cleanup();  break;
        default: led_ergebnis(); break;
      }
      led_test_schritt = (uint8_t)((led_test_schritt + 1) % 4);
    }

    events_abarbeiten();   /* alle wartenden Events ausführen */
  }
  /* USER CODE END 3 */

/* USER CODE BEGIN 4 */
/* Timer-Interrupt: alle Timer landen hier, Instance unterscheidet sie */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
  if (htim->Instance == TIM4)
  {
    led_blink_tick();   /* AP4: 4 Hz -> LD1 blinkt mit 2 Hz */
  }
}

/* printf -> USART3 (ST-LINK VCP), wird von _write() in syscalls.c aufgerufen */
extern "C" int __io_putchar(int ch)
{
  HAL_UART_Transmit(&huart3, (uint8_t *)&ch, 1, HAL_MAX_DELAY);
  return ch;
}
/* USER CODE END 4 */
