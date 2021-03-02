/*
 * sensor.h
 *
 *  Created on: 18 Jan 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#ifndef SENSOR_SENSOR_H_
#define SENSOR_SENSOR_H_

#include "main.h"

typedef enum
{
	SENSOR_TAMPERCOUNT,
	SENSOR_MAGNETTAMPERCOUNT,
	SENSOR_INTERNAL_VOLTAGE,
	SENSOR_INTERNAL_MINVOLTAGE,
	SENSOR_INTERNAL_MAXVOLTAGE,
	SENSOR_INTERNAL_TEMPERATURE,
	SENSOR_INTERNAL_MINTEMPERATURE,
	SENSOR_INTERNAL_MAXTEMPERATURE,
	SENSOR_CELLCAPACITY,
	SENSOR_AVECURRENT,
	SENSOR_POSITION_X,
	SENSOR_POSITION_Y,
	SENSOR_POSITION_Z,
	SENSOR_PIPE_FLOWRATE,
	SENSOR_PIPE_MINFLOWRATE,
	SENSOR_PIPE_MAXFLOWRATE,
	SENSOR_PIPE_SLOWFLOWRATE,
	SENSOR_PIPE_BACKFLOW,
	SENSOR_PIPE_MAXBACKFLOW,
	SENSOR_MAX,
}SENSOR_t;

typedef enum
{
	SENSOR_OBJ_TAMPERCOUNT,
	SENSOR_OBJ_MAGNETTAMPERCOUNT,
	SENSOR_OBJ_VOLTAGE,
	SENSOR_OBJ_TEMPERATURE,
	SENSOR_OBJ_CELLCAPACITY,
	SENSOR_OBJ_AVECURRENT,
	SENSOR_OBJ_POSITION,
	SENSOR_OBJ_FLOWRATE,
	SENSOR_OBJ_BACKFLOW,
	SENSOR_OBJ_MAX,
}SENSOR_Object_Type_t;

typedef enum
{
	SENSOR_ALARM_TAMPERCOUNT,
	SENSOR_ALARM_MAGNETTAMPERCOUNT,
	SENSOR_ALARM_VOLTAGE,
	SENSOR_ALARM_TEMPERATURE,
	SENSOR_ALARM_CELLCAPACITY,
	SENSOR_ALARM_AVECURRENT,
	SENSOR_ALARM_POSITION_X,
	SENSOR_ALARM_POSITION_Y,
	SENSOR_ALARM_POSITION_Z,
	SENSOR_ALARM_PIPE_BURST,
	SENSOR_ALARM_PIPE_EMPTY,
	SENSOR_ALARM_PIPE_LEAK,
	SENSOR_ALARM_PIPE_BACKFLOW,
	SENSOR_ALARM_MAX,
}SENSOR_Alarm_t;

typedef enum
{
	SENSOR_ALARM_THRESHOLD_ABOVE= 0,
	SENSOR_ALARM_THRESHOLD_ABOVE_AND_EQUAL,
	SENSOR_ALARM_THRESHOLD_UNDER,
	SENSOR_ALARM_THRESHOLD_UNDER_AND_EQUAL,
}SENSOR_Alarm_Threshold_t;

typedef struct
{
	uint16_t id;
	float value;
}SENSOR_Value_Float_t;

typedef struct
{
	uint16_t id;
	uint32_t value;
}SENSOR_Value_Integer_t;

typedef struct
{
	uint16_t id;
	const char* value;
}SENSOR_Value_String_t;

typedef struct
{
	uint16_t objectId;

	SENSOR_Value_Float_t value;
	SENSOR_Value_Float_t valueX;
	SENSOR_Value_Float_t minValue;
	SENSOR_Value_Float_t valueY;
	SENSOR_Value_Float_t maxValue;
	SENSOR_Value_Float_t valueZ;
	SENSOR_Value_String_t units;
	SENSOR_Value_Float_t rangeMin;
	SENSOR_Value_Float_t rangeMax;
	SENSOR_Value_String_t application;
	SENSOR_Value_String_t type;
	bool reset;
	SENSOR_Value_Float_t timestamp;
	SENSOR_Value_Float_t fracTimestamp;
	SENSOR_Value_Integer_t qualityIndicator;
	SENSOR_Value_Integer_t qualityLevel;
}SENSOR_Object_t;

typedef struct
{
	bool enabled;
	bool isArmed;
	bool isActive;
	SENSOR_t sensor;
	uint32_t period;
	SENSOR_Alarm_Threshold_t thresholdType;
	float threshold;
	uint32_t samplingTimestamp;
	uint32_t samplingPeriod;
	uint32_t autoClearTimestamp;
	uint32_t autoClearPeriod;
}SENSOR_Alarm_Object_t;

float SENSOR_GetValue(SENSOR_t _sensorType);
void SENSOR_ClearValue(SENSOR_t _sensorType);
uint8_t SENSORS_GetStatusCode(void);
void SENSORS_SetStatusCode(uint8_t _value);
uint32_t SENSORS_GetAlarmFlags(void);
void SENSOR_Init(void);
void SENSOR_Task(void);
uint8_t SENSOR_TaskState(void);

#endif /* SENSOR_SENSOR_H_ */
