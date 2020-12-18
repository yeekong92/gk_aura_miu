/*
 * lptim.h
 *
 *  Created on: 16 Dec 2020
 *      Author: muhammad.ahmad@georgekent.net
 */

#ifndef INC_LPTIM2_H_
#define INC_LPTIM2_H_

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include "main.h"
#include "mgt.h"
#include "utili.h"

#define LPTIM2_CFG_NVIC_WKUP_PRIORITY		0x00
#define LPTIM2_CFG_PRESCALER				LL_LPTIM_PRESCALER_DIV1
#define LPTIM2_CONFIG_MIN_PERIOD			5
#define LPTIM2_CONFIG_DEFAULT_NEXT_REQUEST	2995//0x10000

void LPTIM2_Init(void);
uint32_t LPTIM2_GetTick(void);
bool LPTIM2_IsAwake(MGT_TaskIDTypeDef _taskId);
void LPTIM2_Sleep(MGT_TaskIDTypeDef _taskId, uint32_t _periodMs);


#endif /* INC_LPTIM2_H_ */
