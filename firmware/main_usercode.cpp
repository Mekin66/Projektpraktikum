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
#include "zustandsautomat.hpp"
#include "taster.hpp"
#include "messung.hpp"
#include "anzeige.hpp"
/* USER CODE END Includes */

  /* USER CODE BEGIN 2 */
  printf("\r\nRC-Tester gestartet\r\n");

  led_init();       /* TIM4-Interrupt für das Blinken starten */
  lcd_init();       /* LCD über I2C1 initialisieren           */
  messung_init();   /* RC-Ausgang aus, TIM2 auf 1 MHz         */
  anzeige_start();  /* AP12: Begrüßung kurz stehen lassen    */
  events_abarbeiten();
  HAL_Delay(START_ANZEIGE_MS);
  zustand_init();   /* Start im Zustand Idle                  */
  /* USER CODE END 2 */

  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
    events_abarbeiten();      /* alle wartenden Events ausführen       */
    zustand_zeit_pruefen();   /* zeitgesteuerte Übergänge (Cleanup ...) */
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

/* Taster-Interrupt (EXTI13): Event einreihen, mehr nicht -> ISR bleibt kurz */
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
  if (GPIO_Pin == USER_Btn_Pin)
  {
    taster_interrupt();
  }
}

/* ADC-Interrupt: ein Abtastwert ist fertig (ausgelöst von TIM2) */
void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef *hadc)
{
  if (hadc->Instance == ADC1)
  {
    messung_abtastwert((uint16_t)HAL_ADC_GetValue(hadc));
  }
}

/* ADC-Fehler (z. B. Überlauf): nur melden, Auswertung im Hauptprogramm */
void HAL_ADC_ErrorCallback(ADC_HandleTypeDef *hadc)
{
  if (hadc->Instance == ADC1)
  {
    messung_adc_fehler();
  }
}

/* printf -> USART3 (ST-LINK VCP), wird von _write() in syscalls.c aufgerufen */
extern "C" int __io_putchar(int ch)
{
  HAL_UART_Transmit(&huart3, (uint8_t *)&ch, 1, HAL_MAX_DELAY);
  return ch;
}
/* USER CODE END 4 */

  /* USER CODE BEGIN Error_Handler_Debug */
  /* AP15: schwerer Fehler (z. B. Init) -> rote LED dauerhaft, Programm steht */
  __disable_irq();
  HAL_GPIO_WritePin(LD3_GPIO_Port, LD3_Pin, GPIO_PIN_SET);
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
