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
/* USER CODE END Includes */

  /* USER CODE BEGIN 2 */
  /* AP1: Test, ob C++ und printf mit Gleitkommazahlen funktionieren */
  std::string text = "Projektsetup ok";
  printf("%s, float-Test: %.2f\r\n", text.c_str(), 3.14f);
  /* USER CODE END 2 */

/* USER CODE BEGIN 4 */
/* printf -> USART3 (ST-LINK VCP), wird von _write() in syscalls.c aufgerufen */
extern "C" int __io_putchar(int ch)
{
  HAL_UART_Transmit(&huart3, (uint8_t *)&ch, 1, HAL_MAX_DELAY);
  return ch;
}
/* USER CODE END 4 */
