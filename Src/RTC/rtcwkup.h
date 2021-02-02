/*
 * rtcwkup.h
 *
 *  Created on: 2 Feb 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#ifndef RTC_RTCWKUP_H_
#define RTC_RTCWKUP_H_

#include "main.h"

#define RTC_WKUP_CFG_MIN_PERIOD				10
#define RTC_WKUP_CFG_DEFAULT_NEXT_REQUEST	0x10000

void RTC_WKUP_Init(void);
bool RTC_WKUP_IsAwake(MGT_TaskIDTypeDef _taskId);
void RTC_WKUP_Sleep(MGT_TaskIDTypeDef _taskId, uint32_t _periodMs);
void RTC_WKUP_EventCallback(void);
void RTC_WKUP_Disable(void);


#endif /* RTC_RTCWKUP_H_ */
