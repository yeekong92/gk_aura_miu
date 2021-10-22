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
	NONE_CounterErrorState= 0,
	FWD_EXPECTING_BWD_CounterErrorState,
	BWD_EXPECTING_FWD_CounterErrorState,
	FWD_EXPECTING_BWD_END_CounterErrorState,
	BWD_EXPECTING_FWD_END_CounterErrorState,
}TRACSENS_CounterErrorState_t;

void TRACSENS_Init(PULSER_CounterMode_t _mode);
void TRACSENS_StartCounting(void);
void TRACSENS_AutoReloadMatchCallback(void);
void TRACSENS_CounterChangedToUpCallback(void);
void TRACSENS_CounterChangedToDownCallback(void);
void TRACSENS_CompareCallback(void);
void TRACSENS_StopCounting(void);
uint32_t TRACSENS_GetValue(void);
void TRACSENS_SetValue(int32_t _value);
PULSER_CounterDirection_t TRACSENS_GetDirection(void);

#endif /* PULSECNTR_TRACSENS_H_ */
