/*
 * takt.hpp – Timertakt zur Laufzeit bestimmen
 *
 * TIM2..TIM7, TIM12..TIM14 hängen an APB1. Ist der APB1-Vorteiler > 1,
 * laufen die Timer mit dem doppelten PCLK1 (RM0090, Kapitel Clock tree).
 * So stimmen Prescaler und Frequenzen, egal welcher Systemtakt in CubeMX
 * eingestellt ist.
 */

#ifndef TAKT_HPP
#define TAKT_HPP

#include "main.h"

inline uint32_t timer_takt_apb1()
{
  uint32_t pclk1 = HAL_RCC_GetPCLK1Freq();
  return ((RCC->CFGR & RCC_CFGR_PPRE1) == RCC_CFGR_PPRE1_DIV1) ? pclk1 : 2 * pclk1;
}

#endif /* TAKT_HPP */
