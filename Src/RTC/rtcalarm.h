/*
 * rtcalarm.h
 *
 *  Created on: 2 Feb 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#ifndef RTC_RTCALARM_H_
#define RTC_RTCALARM_H_

#include "main.h"

void RTC_AlarmA_Enable(RTC_TickType_TypeDef _tickType, RTC_AlarmStartMarker_TypeDef _alarmStartMarker);
void RTC_AlarmA_Callback(void);
uint32_t RTC_AlarmA_GetTick(void);
void RTC_AlarmA_Disable(void);

#endif /* RTC_RTCALARM_H_ */
