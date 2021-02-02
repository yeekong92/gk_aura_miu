/*
 * lptim.h
 *
 *  Created on: 16 Dec 2020
 *      Author: muhammad.ahmad@georgekent.net
 */

#ifndef INC_LPTIM2_H_
#define INC_LPTIM2_H_

#include "main.h"

#define LPTIM2_CFG_NVIC_WKUP_PRIORITY		MGT_CFG_LPTIM2_PRIORITY
#define LPTIM2_CFG_PRESCALER				LL_LPTIM_PRESCALER_DIV1
#define LPTIM2_CFG_MIN_PERIOD				10
#define LPTIM2_CFG_DEFAULT_NEXT_REQUEST		30000//0x10000

void LPTIM2_Init(void);
uint64_t LPTIM2_GetTick(void);
bool LPTIM2_IsAwake(MGT_TaskIDTypeDef _taskId);
void LPTIM2_Sleep(MGT_TaskIDTypeDef _taskId, uint32_t _periodMs);


#endif /* INC_LPTIM2_H_ */
