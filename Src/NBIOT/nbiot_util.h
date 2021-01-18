/*
 * nbiot_utility.h
 *
 *  Created on: 7 Aug 2018
 *      Author: muhammad.ahmad@georgekent.net
 */
#include <stdint.h>
#include <stdbool.h>
#include "rtc.h"
#include "utili.h"

#ifndef NBIOT_NBIOT_UTILITY_H_
#define NBIOT_NBIOT_UTILITY_H_

uint16_t NBIOT_UTIL_GetChecksum(uint16_t _crc, uint8_t *_buf, uint16_t _len);
char*  NBIOT_UTIL_EncodeCPSMS(RTC_TickType_TypeDef _tickType, uint32_t _transmissionTick, uint16_t _activeTime/*seconds*/);
uint8_t NBIOT_UTIL_SecondsToGPRSTimer2(uint32_t _value);
uint32_t NBIOT_UTIL_GPRSTimer2ToSeconds(uint8_t _value);
uint8_t NBIOT_UTIL_SecondsToGPRSTimer3(uint32_t _value);
uint32_t NBIOT_UTIL_GPRSTimer3ToSeconds(uint8_t _value);
uint8_t NBIOT_UTIL_MilisecondsToPagingTime(uint32_t _value);
uint32_t NBIOT_UTIL_PagingTimeToMiliseconds(uint8_t _value);
uint8_t NBIOT_UTIL_MilisecondsToEDrx(uint32_t _value);
uint32_t NBIOT_UTIL_EDrxToMiliseconds(uint8_t _value);

#endif /* NBIOT_NBIOT_UTILITY_H_ */
