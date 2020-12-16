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

typedef struct
{
  uint32_t sleepTimestamp;
  uint32_t sleepPeriod;
}LPTIM2_TaskSleepInfoTypeDef;

#define LPTIM2_CFG_NVIC_WKUP_PRIORITY	0x00
#define LPTIM2_CFG_PRESCALER			LL_LPTIM_PRESCALER_DIV1

void LPTIM2_Init(void);
bool LPTIM2_IsAwake(TaskID_TypeDef _taskId);
void LPTIM2_Sleep(TaskID_TypeDef _taskId, uint32_t _periodMs);


#endif /* INC_LPTIM2_H_ */
