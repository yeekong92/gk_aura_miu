/*
 * rtcwkup.h
 *
 *  Created on: 2 Feb 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#ifndef RTC_RTCWKUP_H_
#define RTC_RTCWKUP_H_

#include "main.h"

#define RTCWKUP_CFG_MIN_PERIOD				10
#define RTCWKUP_CFG_DEFAULT_NEXT_REQUEST	0x10000

uint64_t RTCWKUP_GetCurrRequest(void);
uint64_t RTCWKUP_GetNextRequest(void);
void RTCWKUP_Init(void);
bool RTCWKUP_IsAwake(SYS_TaskId_t _taskId);
void RTCWKUP_Sleep(SYS_TaskId_t _taskId, uint32_t _periodMs);
void RTCWKUP_EventCallback(void);
void RTCWKUP_Disable(void);


#endif /* RTC_RTCWKUP_H_ */
