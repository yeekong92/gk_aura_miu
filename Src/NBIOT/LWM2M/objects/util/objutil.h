/*
 * mask.h
 *
 *  Created on: 2 Nov 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#ifndef NBIOT_LWM2M_OBJECTS_UTIL_MASK_H_
#define NBIOT_LWM2M_OBJECTS_UTIL_MASK_H_

#define OBJUTIL_CFG_MASK_STRING_SIZE			13 /*"YYMMDDHHmmss\0"*/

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
bool OBJUTIL_Mask_IsMatched(uint64_t *_currMask, uint64_t *_mask);
uint64_t OBJUTIL_Mask_Convert(time_t _time);
time_t OBJUTIL_Mask_GetRemainingTime(time_t _currTime, uint64_t _currMask, uint64_t _mask);
int64_t OBJUTIL_Mask_GetMatchedTime(int64_t _currTime, uint64_t *_currMask, uint64_t *_mask);
bool OBJUTIL_Mask_BCDMatched(uint16_t _a, uint16_t _b, uint8_t _len);
//bool OBJUTIL_Mask_DateTimeMatched(OBJUTIL_Mask_DateTime_t _mask);
void OBJUTIL_Mask_SubstituteMask(uint8_t *_mask, uint8_t *_subs, uint8_t _len);
//time_t OBJUTIL_Mask_DecodeTime(OBJUTIL_Mask_DateTime_t _mask);
//time_t OBJUTIL_Mask_DecodeNextTime(OBJUTIL_Mask_DateTime_t _mask);
//int64_t OBJUTIL_Mask_GetRemainingTime(int64_t _currTime, OBJUTIL_Mask_DateTime_t _mask);
int64_t OBJUTIL_ComputeNextTime(int64_t _currTime, uint32_t _interval);
int64_t OBJUTIL_GetSmallerTime(int64_t _comparedTime, int64_t _currTime, int64_t _nextTime);
int64_t OBJUTIL_GetSmallerTimeFromMask(int64_t _comparedTime, int64_t _currTime, uint64_t _mask);

#endif /* NBIOT_LWM2M_OBJECTS_UTIL_MASK_H_ */
