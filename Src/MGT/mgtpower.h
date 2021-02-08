/*
 * powermgt.h
 *
 *  Created on: 5 Feb 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#ifndef MGT_MGTPOWER_H_
#define MGT_MGTPOWER_H_

#include "main.h"

void MGTPWR_InitGPIO(void);
void MGTPWR_InitPower(void);
void MGTPWR_InitStopMode(void);
void MGTPWR_EnterStopMode2(void);

#endif /* MGT_MGTPOWER_H_ */
