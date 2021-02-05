/*
 * powermgt.h
 *
 *  Created on: 5 Feb 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#ifndef MGT_POWERMGT_H_
#define MGT_POWERMGT_H_

#include "main.h"

void PWRMGT_InitGPIO(void);
void PWRMGT_InitPower(void);
void PWRMGT_InitStopMode(void);
void PWRMGT_EnterStopMode2(void);

#endif /* MGT_POWERMGT_H_ */
