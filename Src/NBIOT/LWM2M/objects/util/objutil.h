/*
 * mask.h
 *
 *  Created on: 2 Nov 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#ifndef NBIOT_LWM2M_OBJECTS_UTIL_MASK_H_
#define NBIOT_LWM2M_OBJECTS_UTIL_MASK_H_

#define OBJUTIL_CFG_MASK_STRING_SIZE			13 /*"YYMMDDHHmmss\0"*/

typedef struct
{
	uint16_t year;
	uint8_t month;
	uint8_t date;
	uint8_t hour;
	uint8_t minute;
	uint8_t second;
	uint16_t milisecond;
}OBJUTIL_Mask_DateTime_t;

uint64_t OBJUTIL_Mask_Decode(char *_stringMask);
bool OBJUTIL_Mask_IsMatched(uint64_t *_data, uint64_t *_mask);
bool OBJUTIL_Mask_BCDMatched(uint16_t _a, uint16_t _b, uint8_t _len);
bool OBJUTIL_Mask_DateTimeMatched(OBJUTIL_Mask_DateTime_t _mask);
void OBJUTIL_Mask_SubstituteMask(uint8_t *_mask, uint8_t *_subs, uint8_t _len);
time_t OBJUTIL_Mask_DecodeTime(OBJUTIL_Mask_DateTime_t _mask);
time_t OBJUTIL_Mask_DecodeNextTime(OBJUTIL_Mask_DateTime_t _mask);
int64_t OBJUTIL_Mask_GetRemainingTime(int64_t _currTime, OBJUTIL_Mask_DateTime_t _mask);
int64_t OBJUTIL_ComputeNextTime(int64_t _currTime, uint32_t _interval);
int64_t OBJUTIL_GetSmallerTime(int64_t _comparedTime, int64_t _currTime, int64_t _nextTime);
int64_t OBJUTIL_GetSmallerTimeFromMask(int64_t _comparedTime, int64_t _currTime, uint64_t _mask);

#endif /* NBIOT_LWM2M_OBJECTS_UTIL_MASK_H_ */
