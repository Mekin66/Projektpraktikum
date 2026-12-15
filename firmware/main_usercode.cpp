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
/* USER CODE END Includes */

/* USER CODE BEGIN PV */
uint32_t letzter_blink_ms = 0;   /* AP2: Zeitpunkt des letzten Blink-Events */
/* USER CODE END PV */

  /* USER CODE BEGIN 2 */
  /* AP1: Test, ob C++ und printf mit Gleitkommazahlen funktionieren */
  std::string text = "Projektsetup ok";
  printf("%s, float-Test: %.2f\r\n", text.c_str(), 3.14f);

  /* AP2: Test-Events -> LD3 rot und LD1 grün an */
  event_einreihen(&test_event_red);
  event_einreihen(&test_event_green);
  /* USER CODE END 2 */

  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
    /* AP2: alle 500 ms ein Blink-Event einreihen -> LD1 blinkt mit 1 Hz */
    if ((uint32_t)(HAL_GetTick() - letzter_blink_ms) >= 500)
    {
      letzter_blink_ms += 500;
      event_einreihen(&test_event_green_blink);
    }

    events_abarbeiten();   /* alle wartenden Events ausführen */
  }
  /* USER CODE END 3 */

/* USER CODE BEGIN 4 */
/* printf -> USART3 (ST-LINK VCP), wird von _write() in syscalls.c aufgerufen */
extern "C" int __io_putchar(int ch)
{
  HAL_UART_Transmit(&huart3, (uint8_t *)&ch, 1, HAL_MAX_DELAY);
  return ch;
}
/* USER CODE END 4 */
