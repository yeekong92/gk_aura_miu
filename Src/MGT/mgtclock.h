/*
 * clockmgt.h
 *
 *  Created on: 5 Feb 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#ifndef MGT_MGTCLOCK_H_
#define MGT_MGTCLOCK_H_

#include "main.h"

typedef enum
{
	MGTCLK_MSI,
	MGTCLK_MSI_PLL,
	MGTCLK_HSI16,
	MGTCLKK_HSI16_PLL,
}MGTCLK_t;

void MGTCLK_InitSystemClock(uint32_t _frequency);
extern void (*MGTCLK_InitWakeupClock)(void);

#endif /* MGT_MGTCLOCK_H_ */
