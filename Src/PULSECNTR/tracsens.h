/*
 * tracsens.h
 *
 *  Created on: 13 Jan 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#ifndef PULSECNTR_TRACSENS_H_
#define PULSECNTR_TRACSENS_H_

#include "main.h"

#define TRACSENS_CFG_AUTORELOAD_VALUE 0xFFFF

typedef enum
{
	Unknown,
	Forward,
	Backward,
}TRACSENS_CounterDirection_t;

typedef enum
{
	Normal,
	Invert,
}TRACSENS_Mode_t;

void TRACSENS_Init(TRACSENS_Mode_t _mode);
void TRACSENS_StartCounting(void);
void TRACSENS_AutoReloadMatchCallback(void);
void TRACSENS_CounterChangedToUpCallback(void);
void TRACSENS_CounterChangedToDownCallback(void);
void TRACSENS_CompareCallback(void);
void TRACSENS_StopCounting(void);
uint32_t TRACSENS_GetValue(void);
uint32_t TRACSENS_GetBackflowValue(void);

#endif /* PULSECNTR_TRACSENS_H_ */
