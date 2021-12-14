/*
 * mask.h
 *
 *  Created on: 2 Nov 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#ifndef NBIOT_LWM2M_OBJECTS_UTIL_MASK_H_
#define NBIOT_LWM2M_OBJECTS_UTIL_MASK_H_

#define OBJUTIL_CFG_MASK_STRING_SIZE			13 /*"YYMMDDHHmmss\0"*/
#define OBJUTIL_CFG_MAX_SLEEP_TIME_S			86400
#define OBJUTIL_CFG_MIN_SLEEP_TIME_S			1

typedef enum
{
	MILISEC1_MaskIndex= 0,
	MILISEC2_MaskIndex,
	SECOND_MaskIndex,
	MINUTE_MaskIndex,
	HOUR_MaskIndex,
	DATE_MaskIndex,
	MONTH_MaskIndex,
	YEAR_MaskIndex,
	MAX_MaskIndex,
}OBJUTIL_MaskIndex;

uint64_t OBJUTIL_Mask_Decode(char *_stringMask);
uint64_t OBJUTIL_Mask_Convert(time_t _time);
time_t OBJUTIL_Mask_GetMatchedTime(time_t _currTime, uint64_t _currMask, uint64_t _mask);
time_t OBJUTIL_ComputeNextTime(time_t _currTime, time_t _referenceTime, time_t _interval);
time_t OBJUTIL_GetSmallerTime(time_t _comparedTime, time_t _currTime, time_t _nextTime);

#endif /* NBIOT_LWM2M_OBJECTS_UTIL_MASK_H_ */
