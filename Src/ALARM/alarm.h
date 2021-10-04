/*
 * alarm.h
 *
 *  Created on: 4 Oct 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#ifndef ALARM_ALARM_H_
#define ALARM_ALARM_H_

#include "main.h"
#include "sensor.h"

typedef enum
{
	RUN_AlarmOpState,
	BACKOFF_AlarmOpState,
	MAX_AlarmOpState,
}ALARM_AlarmOpState_t;

typedef enum
{
	PBMAGCOUNT_AlarmType,
	TAMPERINCOUNT_AlarmType,
	RSTAMPERCOUNT_AlarmType,
	VOLTAGE_AlarmType,
	TEMPERATURE_AlarmType,
	CELLCAPACITY_AlarmType,
	AVECURRENT_AlarmType,
	POSITION_X_AlarmType,
	POSITION_Y_AlarmType,
	POSITION_Z_AlarmType,
	TILTCOUNT_AlarmType,
	PIPE_BURST_AlarmType,
	PIPE_EMPTY_AlarmType,
	PIPE_LEAK_AlarmType,
	PIPE_BACKFLOW_AlarmType,
	MAX_AlarmType,
}ALARM_AlarmType_t;

typedef enum
{
	NONE_AlarmThreshold= 0,
	ABOVE_AlarmThreshold,
	ABOVE_AND_EQUAL_AlarmThreshold,
	UNDER_AlarmThreshold,
	UNDER_AND_EQUAL_AlarmThreshold,
	EQUAL_AlarmThreshold,
}ALARM_AlarmThreshold_t;

typedef enum
{
	IDLE_AlarmObjectState,
	ARMED_AlarmObjectState,
	ACTIVATED_AlarmObjectState,
	CLEARED_AlarmObjectState,
}ALRAM_AlarmObjectState_t;

typedef struct
{
	bool enabled;
	SENSOR_t sensor;
	ALARM_AlarmThreshold_t threshold1Type;
	float threshold1;
	ALARM_AlarmThreshold_t threshold2Type;
	float threshold2;
	ALARM_AlarmThreshold_t threshold12Type;
	uint32_t debouncePeriod_ms;
	uint32_t stayActivePeriod_ms;
	ALRAM_AlarmObjectState_t state;
	bool isArmed;
	bool isActive;
	uint32_t timestamp;
}ALARM_AlarmObject_t;

uint32_t ALARM_GetActiveBitmap(void);
ALARM_AlarmObject_t ALARM_Get(ALARM_AlarmType_t _type);
void ALARM_Init(void);
void ALARM_Task(void);
uint8_t ALARM_TaskState(void);

#endif /* ALARM_ALARM_H_ */
