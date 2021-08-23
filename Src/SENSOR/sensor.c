/*
 * sensor.c
 *
 *  Created on: 18 Jan 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#include "common.h"
#include "sensor.h"
#include "internalsensor.h"
#include "positionsensor.h"
#include "digitalsensor.h"
#include "batterysensor.h"
#include "flowsensor.h"

static SENSOR_Alarm_Object_t *pAlarm;

float SENSOR_GetValue(SENSOR_t _sensorType)
{
	float _value= -1;

	switch(_sensorType)
	{
		case SENSOR_PBMAGCOUNT:
			_value= DIGISENSOR_PBMag_GetCount();
			break;
		case SENSOR_TAMPERINCOUNT:
			_value= DIGISENSOR_TamperIN_GetCount();
			break;
		case SENSOR_RSTAMPERCOUNT:
			_value= DIGISENSOR_RSTamper_GetCount();
			break;
		case SENSOR_INTERNAL_VOLTAGE:
			_value= INTSENSOR_Voltage_Get();
			break;
		case SENSOR_INTERNAL_MINVOLTAGE:
			_value= INTSENSOR_Voltage_GetMin();
			break;
		case SENSOR_INTERNAL_MAXVOLTAGE:
			_value= INTSENSOR_Voltage_GetMax();
			break;
		case SENSOR_INTERNAL_TEMPERATURE:
			_value= INTSENSOR_Temperature_Get();
			break;
		case SENSOR_INTERNAL_MINTEMPERATURE:
			_value= INTSENSOR_Temperature_GetMin();
			break;
		case SENSOR_INTERNAL_MAXTEMPERATURE:
			_value= INTSENSOR_Temperature_GetMax();
			break;
		case SENSOR_CELLCAPACITY:
			_value= BATTSENSOR_GetCapacity();
			break;
		case SENSOR_AVECURRENT:
			_value= BATTSENSOR_GetAvgCurrent();
			break;
		case SENSOR_VCELL:
			_value= BATTSENSOR_GetVCell();
			break;
		case SENSOR_VCELLAVG:
			_value= BATTSENSOR_GetAvgVCell();
			break;
		case SENSOR_POSITION_X:
			_value= POSSENSOR_X_Get();
			break;
		case SENSOR_POSITION_Y:
			_value= POSSENSOR_Y_Get();
			break;
		case SENSOR_POSITION_Z:
			_value= POSSENSOR_Z_Get();
			break;
//		case SENSOR_TILTCOUNT:
//			_value= POSSENSOR_Tilt_GetCount();
//			break;
		case SENSOR_PIPE_FLOWRATE:
			_value= FLOWSENSOR_Get(FLOWSENSOR_FLOWRATE);
			break;
		case SENSOR_PIPE_MINFLOWRATE:
			_value= FLOWSENSOR_Get(FLOWSENSOR_FLOWRATEMIN);
			break;
		case SENSOR_PIPE_MAXFLOWRATE:
			_value= FLOWSENSOR_Get(FLOWSENSOR_FLOWRATEMAX);
			break;
		case SENSOR_PIPE_SLOWFLOWRATE:
			_value= FLOWSENSOR_Get(FLOWSENSOR_FLOWRATESLOW);
			break;
		case SENSOR_PIPE_BACKFLOW:
			_value= FLOWSENSOR_Get(FLOWSENSOR_BACKFLOW);
			break;
		case SENSOR_PIPE_MAXBACKFLOW:
			_value= FLOWSENSOR_Get(FLOWSENSOR_BACKFLOWMAX);
			break;
		default:
			break;
	}

	return _value;
}

void SENSOR_ClearValue(SENSOR_t _sensorType)
{
	switch(_sensorType)
	{
		case SENSOR_PBMAGCOUNT:
			DIGISENSOR_PBMag_ClearCount();
			DIGISENSOR_PBMag_SetFlag(false);
			break;
		case SENSOR_TAMPERINCOUNT:
			DIGISENSOR_TamperIN_ClearCount();
			DIGISENSOR_TamperIN_SetFlag(false);
			break;
		case SENSOR_RSTAMPERCOUNT:
			DIGISENSOR_RSTamper_ClearCount();
			DIGISENSOR_RSTamper_SetFlag(false);
			break;
//		case SENSOR_TILTCOUNT:
//			POSSENSOR_Tilt_ClearCount();
//			POSSENSOR_Tilt_SetFlag(false);
//			break;
		default:
			break;
	}
}

uint8_t SENSORS_GetStatusCode(void)
{
	/* 0: tilt
	 * 1: magnet tamper
	 * 2: backflow
	 * 3: low battery
	 * 4: normal tamper
	 * 5: burst pipe
	 * 6: empty pipe
	 * 7: leak
	 * */
	uint8_t _statusCode= 0;

	_statusCode|= (true== POSSENSOR_Tilt_GetFlag())? 1<< 0: 0;
	_statusCode|= ((true== DIGISENSOR_RSTamper_GetFlag())||(true== DIGISENSOR_PBMag_GetFlag()))? 1<< 1: 0;
	//_statusCode|= (true== FLOWSENSOR_BackFlow_GetFlag())? 1<< 2: 0;
	_statusCode|= (true== INTSENSOR_Voltage_GetFlag())? 1<< 3: 0;
	_statusCode|= (true== DIGISENSOR_TamperIN_GetFlag())? 1<< 4: 0;
	//_statusCode|= (true== FLOWSENSOR_Burst_GetFlag())? 1<< 5: 0;
	//_statusCode|= (true== FLOWSENSOR_NoConsumption_GetFlag())? 1<< 6: 0;
	//_statusCode|= (true== FLOWSENSOR_Leakage_GetFlag())? 1<< 7: 0;

	return _statusCode;//(_statusCode& config.sensors.statusEnabledMask);
}

void SENSORS_SetStatusCode(uint8_t _value)
{
	POSSENSOR_Tilt_SetFlag((0b00000001& _value)? true: false);
	DIGISENSOR_RSTamper_SetFlag((0b00000010& _value)? true: false);
	DIGISENSOR_PBMag_SetFlag((0b00000010& _value)? true: false);
	//FLOWSENSOR_BackFlow_SetFlag((0b00000100& _value)? true: false);
	INTSENSOR_Voltage_SetFlag((0b00001000& _value)? true: false);
	DIGISENSOR_TamperIN_SetFlag((0b00010000& _value)? true: false);
	//FLOWSENSOR_Burst_SetFlag((0b00100000& _value)? true: false);
	//FLOWSENSOR_NoConsumption_SetFlag((0b01000000& _value)? true: false);
	//FLOWSENSOR_Leakage_SetFlag((0b10000000& _value)? true: false);
}

uint32_t SENSORS_GetAlarmFlags(void)
{
	uint32_t _flags= 0;

	for(int i= 0; i< SENSOR_ALARM_MAX; i++)
	{
		_flags|= (true== pAlarm[i].isActive)? (1<< i): 0;
	}

	return _flags;
}

SENSOR_Alarm_Object_t SENSORS_GetAlarmStruct(SENSOR_Alarm_t _alarm)
{
	return pAlarm[_alarm];
}

void SENSOR_Init(void)
{
	POSSENSOR_Init();
	DIGISENSOR_Init();
	INTSENSOR_Init();
	BATTSENSOR_Init();
	FLOWSENSOR_Init();

	pAlarm= config.sensors.alarm;
}

void SENSOR_Task(void)
{
	static int i= 0;
	static uint32_t prevTick= 0;

	POSSENSOR_Task();
	DIGISENSOR_Task();
	INTSENSOR_Task();
	BATTSENSOR_Task();
	FLOWSENSOR_Task();

	if(MGT_GetTick()!= prevTick)
	{
		prevTick= MGT_GetTick();

		for(; i< SENSOR_ALARM_MAX; )
		{
			if(true== pAlarm[i].enabled)
			{
				switch(pAlarm[i].thresholdType)
				{
					case SENSOR_ALARM_THRESHOLD_ABOVE:
						pAlarm[i].isArmed= (SENSOR_GetValue(pAlarm[i].sensor)> pAlarm[i].threshold)? true: false;
						break;

					case SENSOR_ALARM_THRESHOLD_ABOVE_AND_EQUAL:
						pAlarm[i].isArmed= (SENSOR_GetValue(pAlarm[i].sensor)>= pAlarm[i].threshold)? true: false;
						break;

					case SENSOR_ALARM_THRESHOLD_UNDER:
						pAlarm[i].isArmed= (SENSOR_GetValue(pAlarm[i].sensor)< pAlarm[i].threshold)? true: false;
						break;

					case SENSOR_ALARM_THRESHOLD_UNDER_AND_EQUAL:
						pAlarm[i].isArmed= (SENSOR_GetValue(pAlarm[i].sensor)<= pAlarm[i].threshold)? true: false;
						break;

					default:
						break;
				}

				switch(pAlarm[i].state)
				{
					case SENSOR_ALARM_OBJECT_STATE_IDLE:
						if(true== pAlarm[i].isArmed)
						{
							pAlarm[i].timestamp= MGT_GetTick();/*start sampling*/
							pAlarm[i].state= SENSOR_ALARM_OBJECT_STATE_ARMED;
						}
						break;

					case SENSOR_ALARM_OBJECT_STATE_ARMED:
						if(true== pAlarm[i].isArmed)/*if still, armed wait for debouncing*/
						{
							if((MGT_GetTick()- pAlarm[i].timestamp)>= pAlarm[i].debouncePeriod)
							{
								pAlarm[i].isActive= true;
								pAlarm[i].timestamp= MGT_GetTick();
								pAlarm[i].state= SENSOR_ALARM_OBJECT_STATE_ACTIVATED;
								DBG_Print("pAlarm[%d] activated. StatusCode:%d\r\n", i, SENSORS_GetStatusCode());
							}
						}
						else/*no longer armed, clear everything*/
						{
							pAlarm[i].state= SENSOR_ALARM_OBJECT_STATE_IDLE;
						}
						break;

					case SENSOR_ALARM_OBJECT_STATE_ACTIVATED:
						if((MGT_GetTick()- pAlarm[i].timestamp)>= pAlarm[i].stayActivePeriod)/*check for stay active period*/
						{
							SENSOR_ClearValue(pAlarm[i].sensor);
							pAlarm[i].state= SENSOR_ALARM_OBJECT_STATE_CLEARED;
							DBG_Print("pAlarm[%d] cleared. StatusCode:%d\r\n", i, SENSORS_GetStatusCode());
						}
						break;

					default:
						pAlarm[i].state= SENSOR_ALARM_OBJECT_STATE_IDLE;
						break;
				}
			}
			break;
		}

		if(i++== SENSOR_ALARM_MAX)
		{
			i= 0;
		}
	}


//	if(true== MGT_IsAwake(Sensor_TaskId))
//	{
//		uint16_t _x, _y, _z;
//		POSSENSOR_XYZ_Get(&_x, &_y, &_z);
//		DBG_Print("\r\n------------------------------------\r\n");
//		DBG_Print("-------------- Counter: %u, CurrentConsumed: %u mA.\r\n", BATTSENSOR_GetQH(), (uint32_t)(BATTSENSOR_GetCurrentUsed()* 1000));
//		DBG_Print("-------------- RepCap: %u, RepSOC: %u %.\r\n", BATTSENSOR_GetRepSOC(), BATTSENSOR_GetRepCap());
//		DBG_Print("-------------- VCell: %u mV, AvgVCell: %u mV.\r\n", (int32_t)BATTSENSOR_GetVCell(), (int32_t)BATTSENSOR_GetAvgVCell());
//		DBG_Print("-------------- Current: %d uA, AvgCurrent: %d uA.\r\n", (int32_t)BATTSENSOR_GetCurrent(), (int32_t)BATTSENSOR_GetAvgCurrent());
//		DBG_Print("-------------- BTemp: %d C, BAvgTemp: %d C.\r\n", (int32_t)BATTSENSOR_GetTemperature(), (int32_t)BATTSENSOR_GetAvgTemperature());
//		DBG_Print("-------------- IntTemp: %d C.\r\n", (int32_t)INTSENSOR_Temperature_Get());
//		DBG_Print("-------------- X: %u , Y: %u , Z: %u .\r\n", _x, _y, _z);
//		DBG_Print("------------------------------------\r\n");
//		MGT_Sleep(Sensor_TaskId, 20000);
//	}
}

uint8_t SENSOR_TaskState(void)
{
	return (POSSENSOR_TaskState()| DIGISENSOR_TaskState()| INTSENSOR_TaskState()| BATTSENSOR_TaskState()| FLOWSENSOR_TaskState());
}
