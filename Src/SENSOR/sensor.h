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
	SENSOR_PBMAGCOUNT= 0,
	SENSOR_TAMPERINCOUNT,
	SENSOR_RSTAMPERCOUNT,
	SENSOR_INTERNAL_VOLTAGE,
	SENSOR_INTERNAL_MINVOLTAGE,
	SENSOR_INTERNAL_MAXVOLTAGE,
	SENSOR_INTERNAL_TEMPERATURE,
	SENSOR_INTERNAL_MINTEMPERATURE,
	SENSOR_INTERNAL_MAXTEMPERATURE,
	SENSOR_CELLCAPACITY,
	SENSOR_AVECURRENT,
	SENSOR_VCELL,
	SENSOR_VCELLAVG,
	SENSOR_POSITION_X,
	SENSOR_POSITION_Y,
	SENSOR_POSITION_Z,
	//SENSOR_TILTCOUNT,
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
}SENSOR_Obj_t;

typedef enum
{
	SENSOR_ALARM_PBMAGCOUNT,
	SENSOR_ALARM_TAMPERINCOUNT,
	SENSOR_ALARM_RSTAMPERCOUNT,
	SENSOR_ALARM_TILTCOUNT,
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

typedef enum
{
	SENSOR_OBJECT_GENERIC,
	SENSOR_OBJECT_TEMPERATURE,
	SENSOR_OBJECT_ACCELEROMETER,
	SENSOR_OBJECT_VOLTAGE,
	SENSOR_OBJECT_CURRENT,
	SENSOR_OBJECT_PUSHBUTTON,
}SENSOR_Object_Type_t;

typedef enum
{
	SENSOR_OBJECT_DATATYPE_FLOAT,
	SENSOR_OBJECT_DATATYPE_INTEGER,
	SENSOR_OBJECT_DATATYPE_STRING,
	SENSOR_OBJECT_DATATYPE_BOOL,
	SENSOR_OBJECT_DATATYPE_TIME,
}SENSOR_Object_DataType_t;

typedef struct
{
	uint16_t id;
	SENSOR_t sensor;
	SENSOR_Object_DataType_t dataType;
	union
	{
		float valueF;
		uint32_t valueI;
		const char* valueS;
		bool valueB;
		uint32_t valueT;
	};
}SENSOR_Resource_Value_t;

typedef struct
{
	uint16_t id;
	SENSOR_t sensor;
	float value;
}SENSOR_Resource_Value_Integer_t;

typedef struct
{
	uint16_t id;
	SENSOR_t sensor;
	float value;
}SENSOR_Resource_Value_Bool_t;

typedef struct
{
	uint16_t id;
	float value;
}SENSOR_Resource_Float_t;

typedef struct
{
	uint16_t id;
	float value;
}SENSOR_Resource_Range_t;

typedef struct
{
	uint16_t id;
	uint32_t value;
}SENSOR_Resource_Integer_t;

typedef struct
{
	uint16_t id;
	uint32_t value;
}SENSOR_Resource_Time_t;

typedef struct
{
	uint16_t id;
	const char* value;
}SENSOR_Resource_String_t;

typedef struct
{
	SENSOR_Resource_Value_t value;
	SENSOR_Resource_String_t units;
	SENSOR_Resource_Value_t minValue;
	SENSOR_Resource_Value_t maxValue;
	SENSOR_Resource_Range_t rangeMin;
	SENSOR_Resource_Range_t rangeMax;
	SENSOR_Resource_String_t applicationType;
	SENSOR_Resource_String_t sensorType;
	bool resetMinMax;
	SENSOR_Resource_Time_t timestamp;
	SENSOR_Resource_Float_t fracTimestamp;
	SENSOR_Resource_Integer_t qualityIndicator;
	SENSOR_Resource_Integer_t qualityLevel;
}SENSOR_Object_Generic_t;

typedef struct
{
	SENSOR_Resource_Value_t value;
	SENSOR_Resource_Value_t minValue;
	SENSOR_Resource_Value_t maxValue;
	SENSOR_Resource_Range_t rangeMin;
	SENSOR_Resource_Range_t rangeMax;
	SENSOR_Resource_String_t units;
	bool resetMinMax;
	SENSOR_Resource_String_t applicationType;
	SENSOR_Resource_Time_t timestamp;
	SENSOR_Resource_Float_t fracTimestamp;
	SENSOR_Resource_Integer_t qualityIndicator;
	SENSOR_Resource_Integer_t qualityLevel;
}SENSOR_Object_Temperature_t;

typedef struct
{
	SENSOR_Resource_Value_t valueX;
	SENSOR_Resource_Value_t valueY;
	SENSOR_Resource_Value_t valueZ;
	SENSOR_Resource_String_t units;
	SENSOR_Resource_Range_t rangeMin;
	SENSOR_Resource_Range_t rangeMax;
	SENSOR_Resource_String_t applicationType;
	SENSOR_Resource_Time_t timestamp;
	SENSOR_Resource_Float_t fracTimestamp;
	SENSOR_Resource_Integer_t qualityIndicator;
	SENSOR_Resource_Integer_t qualityLevel;
}SENSOR_Object_Accelerometer_t;

typedef struct
{
	SENSOR_Resource_Value_t value;
	SENSOR_Resource_String_t units;
	SENSOR_Resource_Value_t minValue;
	SENSOR_Resource_Value_t maxValue;
	SENSOR_Resource_Range_t rangeMin;
	SENSOR_Resource_Range_t rangeMax;
	bool resetMinMax;
	SENSOR_Resource_Float_t currentCalibration;
	SENSOR_Resource_String_t applicationType;
	SENSOR_Resource_Time_t timestamp;
	SENSOR_Resource_Float_t fracTimestamp;
	SENSOR_Resource_Integer_t qualityIndicator;
	SENSOR_Resource_Integer_t qualityLevel;
}SENSOR_Object_Voltage_t;

typedef struct
{
	SENSOR_Resource_Value_t value;
	SENSOR_Resource_String_t units;
	SENSOR_Resource_Value_t minValue;
	SENSOR_Resource_Value_t maxValue;
	SENSOR_Resource_Range_t rangeMin;
	SENSOR_Resource_Range_t rangeMax;
	bool resetMinMax;
	SENSOR_Resource_Float_t currentCalibration;
	SENSOR_Resource_String_t applicationType;
	SENSOR_Resource_Time_t timestamp;
	SENSOR_Resource_Float_t fracTimestamp;
	SENSOR_Resource_Integer_t qualityIndicator;
	SENSOR_Resource_Integer_t qualityLevel;
}SENSOR_Object_Current_t;

typedef struct
{
	SENSOR_Resource_Value_t value;
	SENSOR_Resource_String_t units;
	SENSOR_Resource_Value_t minValue;
	SENSOR_Resource_Value_t maxValue;
	SENSOR_Resource_Range_t rangeMin;
	SENSOR_Resource_Range_t rangeMax;
	bool resetMinMax;
	SENSOR_Resource_Float_t currentCalibration;
	SENSOR_Resource_String_t applicationType;
	SENSOR_Resource_Time_t timestamp;
	SENSOR_Resource_Float_t fracTimestamp;
	SENSOR_Resource_Integer_t qualityIndicator;
	SENSOR_Resource_Integer_t qualityLevel;
}SENSOR_Object_Rate_t;

typedef struct
{
	SENSOR_Resource_Value_Integer_t level;
	SENSOR_Resource_Value_t capacity;
	SENSOR_Resource_Value_t voltage;
	SENSOR_Resource_String_t type;
	SENSOR_Resource_Value_Integer_t lowThreshold;
	SENSOR_Resource_Value_Bool_t batteryIsLow;
	SENSOR_Resource_Value_Bool_t batteryShutdown;
	SENSOR_Resource_Value_Integer_t cycles;
	SENSOR_Resource_Value_Bool_t supplyLoss;
	SENSOR_Resource_Value_Integer_t supplyLossCount;
	bool resetSupplyLossCount;
	SENSOR_Resource_String_t supplyLossReason;
}SENSOR_Object_Battery_t;

typedef struct
{
	SENSOR_Resource_Value_t state;
	SENSOR_Resource_Value_t counter;
	SENSOR_Resource_String_t applicationType;
	SENSOR_Resource_Time_t timestamp;
	SENSOR_Resource_Float_t fracTimestamp;
}SENSOR_Object_PushButton_t;

typedef struct
{
	uint16_t objectId;
	float objectVersion;
	SENSOR_Object_Type_t objectType;
	SENSOR_Resource_Value_t resource[16];
}SENSOR_Object_t;


typedef enum
{
	SENSOR_ALARM_OBJECT_STATE_IDLE,
	SENSOR_ALARM_OBJECT_STATE_ARMED,
	SENSOR_ALARM_OBJECT_STATE_ACTIVATED,
	SENSOR_ALARM_OBJECT_STATE_CLEARED,
}SENSOR_Alarm_Object_State_t;

typedef struct
{
	bool enabled;
	SENSOR_t sensor;
	SENSOR_Alarm_Threshold_t thresholdType;
	float threshold;
	uint32_t debouncePeriod;
	uint32_t stayActivePeriod;
	SENSOR_Alarm_Object_State_t state;
	bool isArmed;
	bool isActive;
	uint32_t timestamp;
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
