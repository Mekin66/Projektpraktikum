/*
 * status_led.cpp – LED-Statusanzeige (AP4, Rolle B)
 */

#include "status_led.hpp"
#include "takt.hpp"
#include "main.h"

extern TIM_HandleTypeDef htim4;

static volatile bool led_blinken = false;   /* true -> TIM4 schaltet LD1 um */

static void alle_aus()
{
  led_blinken = false;
  HAL_GPIO_WritePin(LD1_GPIO_Port, LD1_Pin, GPIO_PIN_RESET);
  HAL_GPIO_WritePin(LD2_GPIO_Port, LD2_Pin, GPIO_PIN_RESET);
  HAL_GPIO_WritePin(LD3_GPIO_Port, LD3_Pin, GPIO_PIN_RESET);
}

void led_init()
{
  alle_aus();

  /* 10 kHz Zähltakt, 2500 Schritte -> 4 Hz */
  __HAL_TIM_SET_PRESCALER(&htim4, timer_takt_apb1() / 10000 - 1);
  __HAL_TIM_SET_AUTORELOAD(&htim4, 2499);
  htim4.Instance->EGR = TIM_EGR_UG;            /* Prescaler sofort übernehmen */
  __HAL_TIM_CLEAR_FLAG(&htim4, TIM_FLAG_UPDATE);

  HAL_TIM_Base_Start_IT(&htim4);   /* 4-Hz-Interrupt für das Blinken */
}

void led_bereit()
{
  alle_aus();
  HAL_GPIO_WritePin(LD1_GPIO_Port, LD1_Pin, GPIO_PIN_SET);
}

void led_betrieb()
{
  alle_aus();
  led_blinken = true;              /* ab jetzt toggelt led_blink_tick() LD1 */
}

void led_cleanup()
{
  alle_aus();
  HAL_GPIO_WritePin(LD3_GPIO_Port, LD3_Pin, GPIO_PIN_SET);
}

void led_ergebnis()
{
  alle_aus();
  HAL_GPIO_WritePin(LD2_GPIO_Port, LD2_Pin, GPIO_PIN_SET);
}

void led_blink_tick()
{
  if (led_blinken)
  {
    HAL_GPIO_TogglePin(LD1_GPIO_Port, LD1_Pin);
  }
}
