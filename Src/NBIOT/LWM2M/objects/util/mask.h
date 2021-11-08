/*
 * mask.h
 *
 *  Created on: 2 Nov 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#ifndef NBIOT_LWM2M_OBJECTS_UTIL_MASK_H_
#define NBIOT_LWM2M_OBJECTS_UTIL_MASK_H_

#define MASK_CFG_MASK_STRING_SIZE			23 /*"YYYY/MM/DD HH:mm:ss.SSS"*/

typedef struct
{
	uint16_t year;
	uint8_t month;
	uint8_t date;
	uint8_t hour;
	uint8_t minute;
	uint8_t second;
	uint16_t milisecond;
}MASK_DateTime_t;

uint64_t MASK_Decode(char *_stringMask);
bool MASK_IsMatched(uint64_t *_data, uint64_t *_mask);
bool MASK_BCDMatched(uint16_t _a, uint16_t _b, uint8_t _len);
bool MASK_DateTimeMatched(MASK_DateTime_t _mask);
void MASK_SubstituteMask(uint8_t *_mask, uint8_t *_subs, uint8_t _len);
time_t MASK_DecodeTime(MASK_DateTime_t _mask);
time_t MASK_DecodeNextTime(MASK_DateTime_t _mask);
int64_t MASK_GetRemainingTime(int64_t _currTime, MASK_DateTime_t _mask);

#endif /* NBIOT_LWM2M_OBJECTS_UTIL_MASK_H_ */
