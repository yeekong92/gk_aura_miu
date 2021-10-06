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
	PBMAGCOUNT_Sensor= 0,
	TAMPERINCOUNT_Sensor,
	RSTAMPERCOUNT_Sensor,
	INTERNAL_VOLTAGE_Sensor,
	INTERNAL_MINVOLTAGE_Sensor,
	INTERNAL_MAXVOLTAGE_Sensor,
	INTERNAL_TEMPERATURE_Sensor,
	INTERNAL_MINTEMPERATURE_Sensor,
	INTERNAL_MAXTEMPERATURE_Sensor,
	CELLCAPACITY_Sensor,
	AVECURRENT_Sensor,
	VCELL_Sensor,
	VCELLAVG_Sensor,
	POSITION_X_Sensor,
	POSITION_Y_Sensor,
	POSITION_Z_Sensor,
	TILTCOUNT_Sensor,
	PIPE_FLOWRATE_Sensor,
	PIPE_MINFLOWRATE_Sensor,
	PIPE_MAXFLOWRATE_Sensor,
	PIPE_SLOWFLOWRATE_Sensor,
	PIPE_BACKFLOW_Sensor,
	PIPE_MAXBACKFLOW_Sensor,
	MAX_Sensor,
}SENSOR_Sensor_t;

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
	SENSOR_ALARM_THRESHOLD_NONE= 0,
	SENSOR_ALARM_THRESHOLD_ABOVE,
	SENSOR_ALARM_THRESHOLD_ABOVE_AND_EQUAL,
	SENSOR_ALARM_THRESHOLD_UNDER,
	SENSOR_ALARM_THRESHOLD_UNDER_AND_EQUAL,
	SENSOR_ALARM_THRESHOLD_EQUAL,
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
	SENSOR_Sensor_t sensor;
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
	SENSOR_Sensor_t sensor;
	float value;
}SENSOR_Resource_Value_Integer_t;

typedef struct
{
	uint16_t id;
	SENSOR_Sensor_t sensor;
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

float SENSOR_GetValue(SENSOR_Sensor_t _sensorType);
void SENSOR_ClearValue(SENSOR_Sensor_t _sensorType);
uint8_t SENSORS_GetStatusCode(void);
void SENSORS_SetStatusCode(uint8_t _value);
void SENSOR_Init(void);
void SENSOR_Task(void);
uint8_t SENSOR_TaskState(void);

#endif /* SENSOR_SENSOR_H_ */
