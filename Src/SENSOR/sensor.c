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
#include "pipesensor.h"

void SENSOR_Init(void)
{
	POSSENSOR_Init();
	DIGISENSOR_Init();
	INTSENSOR_Init();
	BATTSENSOR_Init();
}

uint32_t SENSOR_GetValue(SENSOR_t _sensorType)
{
	uint32_t _value= 0;

	switch(_sensorType)
	{
		case TamperCount:
			_value= DIGISENSOR_TamperIN_GetCount();
			break;
		case MagnetTamperCount:
			_value= DIGISENSOR_RSTamper_GetCount();
			break;
		case IntVoltage:
			_value= INTSENSOR_Voltage_Get();
			break;
		case IntVoltageMin:
			_value= INTSENSOR_Voltage_GetMin();
			break;
		case IntVoltageMax:
			_value= INTSENSOR_Voltage_GetMax();
			break;
		case IntTemperature:
			_value= INTSENSOR_Temperature_Get();
			break;
		case IntTemperatureMin:
			_value= INTSENSOR_Temperature_GetMin();
			break;
		case IntTemperatureMax:
			_value= INTSENSOR_Temperature_GetMax();
			break;
		case CellCapacity:
			BATTSENSOR_GetCapacity();
			break;
		case PositionX:
			_value= POSSENSOR_X_Get();
			break;
		case PositionY:
			_value= POSSENSOR_Y_Get();
			break;
		case PositionZ:
			_value= POSSENSOR_Z_Get();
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
		case TamperCount:
			DIGISENSOR_TamperIN_ClearCount();
			break;
		case MagnetTamperCount:
			DIGISENSOR_RSTamper_ClearCount();
			break;
		case IntVoltage:
			break;
		case IntTemperature:
			break;
		case CellCapacity:
			break;
		case PositionX:
			break;
		case PositionY:
			break;
		case PositionZ:
			break;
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
	_statusCode|= (true== DIGISENSOR_RSTamper_GetFlag())? 1<< 1: 0;
	_statusCode|= (true== PIPESENSE_BackFlow_GetFlag())? 1<< 2: 0;
	_statusCode|= (true== INTSENSOR_Voltage_GetFlag())? 1<< 3: 0;
	_statusCode|= (true== DIGISENSOR_TamperIN_GetFlag())? 1<< 4: 0;
	_statusCode|= (true== PIPESENSE_Burst_GetFlag())? 1<< 5: 0;
	_statusCode|= (true== PIPESENSE_NoConsumption_GetFlag())? 1<< 6: 0;
	_statusCode|= (true== PIPESENSE_Leakage_GetFlag())? 1<< 7: 0;

	return (_statusCode& config.sensors.statusEnabledMask);
}

void SENSORS_SetStatusCode(uint8_t _value)
{
	POSSENSOR_Tilt_SetFlag((0b00000001& _value)? true: false);
	DIGISENSOR_RSTamper_SetFlag((0b00000010& _value)? true: false);
	PIPESENSE_BackFlow_SetFlag((0b00000100& _value)? true: false);
	INTSENSOR_Voltage_SetFlag((0b00001000& _value)? true: false);
	DIGISENSOR_TamperIN_SetFlag((0b00010000& _value)? true: false);
	PIPESENSE_Burst_SetFlag((0b00100000& _value)? true: false);
	PIPESENSE_NoConsumption_SetFlag((0b01000000& _value)? true: false);
	PIPESENSE_Leakage_SetFlag((0b10000000& _value)? true: false);
}

void SENSOR_Task(void)
{
	POSSENSOR_Task();
	DIGISENSOR_Task();
	INTSENSOR_Task();
	BATTSENSOR_Task();

	if(true== MGT_IsAwake(Sensor_TaskId))
	{
		uint16_t _x, _y, _z;
		POSSENSOR_XYZ_Get(&_x, &_y, &_z);
		DBG_Print("\r\n------------------------------------\r\n");
		DBG_Print("-------------- Counter: %u, CurrentConsumed: %u mA.\r\n", BATTSENSOR_GetQH(), (uint32_t)(BATTSENSOR_GetCurrentUsed()* 1000));
		DBG_Print("-------------- RepCap: %u, RepSOC: %u %.\r\n", BATTSENSOR_GetRepSOC(), BATTSENSOR_GetRepCap());
		DBG_Print("-------------- VCell: %u mV, AvgVCell: %u mV.\r\n", (int32_t)BATTSENSOR_GetVCell(), (int32_t)BATTSENSOR_GetAvgVCell());
		DBG_Print("-------------- Current: %d uA, AvgCurrent: %d uA.\r\n", (int32_t)BATTSENSOR_GetCurrent(), (int32_t)BATTSENSOR_GetAvgCurrent());
		DBG_Print("-------------- BTemp: %d C, BAvgTemp: %d C.\r\n", (int32_t)BATTSENSOR_GetTemperature(), (int32_t)BATTSENSOR_GetAvgTemperature());
		DBG_Print("-------------- IntTemp: %d C.\r\n", (int32_t)INTSENSOR_Temperature_Get());
		DBG_Print("-------------- X: %u , Y: %u , Z: %u .\r\n", _x, _y, _z);
		DBG_Print("------------------------------------\r\n");
		MGT_Sleep(Sensor_TaskId, 20000);
	}
}

uint8_t SENSOR_TaskState(void)
{
	if(   (true== POSSENSOR_TaskState())
			||(true== DIGISENSOR_TaskState())
			||(true== INTSENSOR_TaskState())
			||(true== BATTSENSOR_TaskState())
	  )
	{
		return true;
	}
	return false;
}
