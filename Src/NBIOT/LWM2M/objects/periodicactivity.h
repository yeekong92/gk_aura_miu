/*
 * periodicactivity.h
 *
 *  Created on: 28 Oct 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#ifndef NBIOT_LWM2M_OBJECT_PERIODICACTIVITY_H_
#define NBIOT_LWM2M_OBJECT_PERIODICACTIVITY_H_

#include <objutil.h>
#include "main.h"
#include "logger.h"

#define PRACT_CFG_RECORD_RESOURCE_MAX_COUNT		1000
#define PRACT_CFG_RECORD_CBOR_BYTE_LEN			(1/*array header*/+ 1+sizeof(uint32_t) + 1+sizeof(uint32_t) + 1+sizeof(float))
#define PRACT_CFG_SETTINGS_RESOURCE_MAX_LEN		12
#define PRACT_CFG_SETTINGS_RESOURCE_DEFAULT		"-"
#define PRACT_CFG_MASK_RESOURCE_LEN				OBJUTIL_CFG_MASK_STRING_SIZE /*"YYYY/MM/DD HH:mm:ss.SSS"*/

typedef enum
{
	METER_READING_PractInstance= 0,
	BATTERY_LEVEL_PractInstance,
	NETWORK_STATUS_PractInstance,
	MAX_PractInstance,
}PRACT_PractInstance_t;

typedef enum
{
	NAME_PractResource= 0,
	DESC_PractResource,
	SETTINGS_PractResource,
	START_MASK_PractResource,
	PERIODIC_INTERVAL_PractResource,
	RUN_PERIOD_PractResource,
	RECORD_PractResource,
	RECORD_HEAD_PractResource,
	RECORD_TAIL_PractResource,
	RECORD_READ_PractResource,
	RECORD_DISPATCH_START_MASK_PractResource,
	RECORD_DISPATCH_PERIODIC_INTERVAL_PractResource,
	MAX_PractResource,
}PRACT_PractResource_t;

typedef enum
{
	STOPPED_PractState= 0,
	STARTED_PractState,
	MAX_PractState,
}PRACT_PractState_t;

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
	uint32_t index;
	uint32_t timestamp;
	float value;
}PRACT_Record_t;

typedef struct
{
	bool enabled;
	LOGGER_SyncRte_t log;
	PRACT_PractState_t state;
	PRACT_Settings_t settings;
	int64_t prevTime;
	int64_t startTime;/*this is use as reference when we are adjusting new Periodic Interval*/
	int64_t nextRunTime;
	int64_t stopTime;
	int64_t clearTime;
	uint64_t startMask;
	uint64_t recordDispatchStartMask;
	int64_t nextRecordDistpatchTime;
}PRACT_Rte_t;

typedef struct
{
	char settings[PRACT_CFG_SETTINGS_RESOURCE_MAX_LEN];
	char startMask[PRACT_CFG_MASK_RESOURCE_LEN];
	char recordDispatchStartMask[PRACT_CFG_MASK_RESOURCE_LEN];
}PRACT_PlaceHolder_t;

extern const char *const *const PRACT_TEXT[];

#endif /* NBIOT_LWM2M_OBJECT_PERIODICACTIVITY_H_ */
