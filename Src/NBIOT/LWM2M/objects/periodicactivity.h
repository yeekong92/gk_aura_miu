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
#include "mask.h"

#define PRACT_CFG_RECORD_RESOURCE_MAX_COUNT		64
#define PRACT_CFG_SETTINGS_RESOURCE_MAX_LEN		20
#define PRACT_CFG_SETTINGS_RESOURCE_DEFAULT		"-"
#define PRACT_CFG_MASK_RESOURCE_LEN				MASK_CFG_MASK_STRING_SIZE /*"YYYY/MM/DD HH:mm:ss.SSS"*/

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
	RUN_MASK_PractResource,
	STOP_MASK_PractResource,
	ALERT_MASK_PractResource,
	CLEAR_MASK_PractResource,
	RECORD_PractResource,
	RECORD_HEAD_PractResource,
	RECORD_TAIL_PractResource,
	RECORD_CURR_PractResource,
	STATUS_PractResource,
	MAX_PractResource,
}PRACT_PractResource_t;

typedef enum
{
	DISABLED_PractState= 0,
	ENABLED_PractState,
	RUNNING_PractState,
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
	uint32_t timestamp;
	float value;
}PRACT_Record_t;

typedef struct
{
	bool enabled;
	QUEUE_FIFO_t queue;
	PRACT_PractState_t state;
	PRACT_Settings_t settings;
	MASK_DateTime_t runMask;
	MASK_DateTime_t stopMask;
	MASK_DateTime_t alertMask;
	MASK_DateTime_t clearMask;
	int64_t runTime;
	int64_t stopTime;
	int64_t alertTime;
	int64_t clearTime;
	PRACT_Record_t records[PRACT_CFG_RECORD_RESOURCE_MAX_COUNT];
}PRACT_Rte_t;

typedef struct
{
	char settings[PRACT_CFG_SETTINGS_RESOURCE_MAX_LEN];
	char runMask[PRACT_CFG_MASK_RESOURCE_LEN];
	char stopMask[PRACT_CFG_MASK_RESOURCE_LEN];
	char alertMask[PRACT_CFG_MASK_RESOURCE_LEN];
	char clearMask[PRACT_CFG_MASK_RESOURCE_LEN];
}PRACT_PlaceHolder_t;

extern const char *const *const PRACT_TEXT[];

#endif /* NBIOT_LWM2M_OBJECT_PERIODICACTIVITY_H_ */
