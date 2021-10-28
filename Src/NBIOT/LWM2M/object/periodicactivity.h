/*
 * periodicactivity.h
 *
 *  Created on: 28 Oct 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#ifndef NBIOT_LWM2M_OBJECT_PERIODICACTIVITY_H_
#define NBIOT_LWM2M_OBJECT_PERIODICACTIVITY_H_

#include "main.h"
#include "queue.h"
#include "lwm2m.h"
#include "cbor.h"

#define PRACT_CFG_RECORD_RESOURCE_MAX_COUNT	128
#define PRACT_CFG_SETTINGS_RESOURCE_MAX_LEN	128
#define PRACT_CFG_MASK_RESOURCE_LEN			23 /*"YYYY/MM/DD HH:mm:ss.SSS"*/

typedef enum
{
	LITER_MeterReadingType= 0,
	M3_MeterReadingType,
	PULSER_COUNT_MeterReadingType,
}PRACT_MeterReadingType_t;

typedef struct
{
	PRACT_MeterReadingType_t mtrReadingType;
}PRACT_Settings_t;

typedef struct
{
	uint16_t year;
	uint8_t month;
	uint8_t date;
	uint8_t hour;
	uint8_t minute;
	uint8_t second;
	uint16_t milisecond;
}PRACT_Mask_t;

typedef struct
{
	uint32_t timestamp;
	float value;
}PRACT_Record_t;

typedef struct
{
	const char *name;
	const char *description;
	PRACT_Settings_t settings;
	PRACT_Mask_t runMask;
	PRACT_Mask_t stopMask;
	PRACT_Mask_t alertMask;
	PRACT_Record_t record[PRACT_CFG_RECORD_RESOURCE_MAX_COUNT];
	uint32_t recordHead;
	uint32_t recordTail;
	uint32_t recordCurr;
	uint32_t status;
}PRACT_Resources_t;

typedef struct
{
	char settings[PRACT_CFG_SETTINGS_RESOURCE_MAX_LEN];
	char runMask[PRACT_CFG_MASK_RESOURCE_LEN];
	char stopMask[PRACT_CFG_MASK_RESOURCE_LEN];
	char alertMask[PRACT_CFG_MASK_RESOURCE_LEN];
	uint32_t status;
}PRACT_PlaceHolder_t;

#endif /* NBIOT_LWM2M_OBJECT_PERIODICACTIVITY_H_ */
