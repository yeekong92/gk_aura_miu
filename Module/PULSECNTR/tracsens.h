/*
 * tracsens.h
 *
 *  Created on: 13 Jan 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#ifndef PULSECNTR_TRACSENS_H_
#define PULSECNTR_TRACSENS_H_

#include "main.h"

#define CFG_TRACSENS_AUTORELOAD_VALUE 0xFFFF

typedef enum
{
	Unknown,
	Forward,
	Backward,
}TRACSENS_CounterDirection;

typedef enum
{
	Normal,
	Invert,
}TRACSENS_Mode;

void TRACSENS_Init(TRACSENS_Mode _mode);
void TRACSENS_StartCounting(void);
void TRACSENS_AutoReloadMatchCallback(void);
void TRACSENS_CounterChangedToUpCallback(void);
void TRACSENS_CounterChangedToDownCallback(void);
void TRACSENS_CompareCallback(void);
void TRACSENS_StopCounting(void);
uint32_t TRACSENS_GetValue(void);
uint32_t TRACSENS_GetBackflowValue(void);

#endif /* PULSECNTR_TRACSENS_H_ */
