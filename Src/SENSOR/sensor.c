/*
 * sensor.c
 *
 *  Created on: 18 Jan 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#include "common.h"
#include "sensor.h"
#include "positionsensor.h"
#include "digitalsensor.h"
#include "tempsensor.h"
#include "batterysensor.h"

void SENSOR_Init(void)
{
	POSSENSOR_Init();
	DIGISENSOR_Init();
	TEMPSENSOR_Init(true, true);
	BATTSENSOR_Init();
}

uint32_t SENSOR_GetValue(SENSOR_TypeDef _sensorType)
{
	uint32_t _value= 0;
	switch(_sensorType)
	{
		case Tamper:
			_value= DIGISENSOR_GetCount_TamperIN();
			break;
		case MagnetTamper:
			_value= DIGISENSOR_GetCount_RSTamper();
			break;
		case Temperature:
			break;
		case BatteryVoltage:
			break;
		case CoulombCounter:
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

	return _value;
}

void SENSOR_ClearValue(SENSOR_TypeDef _sensorType)
{
	switch(_sensorType)
	{
		case Tamper:
			DIGISENSOR_ClearCount_TamperIN();
			break;
		case MagnetTamper:
			DIGISENSOR_ClearCount_RSTamper();
			break;
		case Temperature:
			break;
		case BatteryVoltage:
			break;
		case CoulombCounter:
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
uint32_t BATTSENSOR_GetQH(void);
uint16_t BATTSENSOR_GetRepCap(void);
uint16_t BATTSENSOR_GetRepSOC(void);

void SENSOR_Task(void)
{
	POSSENSOR_Task();
	DIGISENSOR_Task();
	TEMPSENSOR_Task();
	BATTSENSOR_Task();
//
//	if(true== MGT_IsAwake(Sensor_TaskId))
//	{
//		uint16_t _x, _y, _z;
//		POSSENSOR_Position_Read(&_x, &_y, &_z);
//		DBG_Print("\r\n------------------------------------\r\n");
//		DBG_Print("-------------- Counter: %u, CurrentConsumed: %u mA.\r\n", BATTSENSOR_GetQH(), (uint32_t)(BATTSENSOR_GetCurrentUsed()* 1000));
//		DBG_Print("-------------- RepCap: %u, RepSOC: %u %.\r\n", BATTSENSOR_GetRepSOC(), BATTSENSOR_GetRepCap());
//		DBG_Print("-------------- VCell: %u mV, AvgVCell: %u mV.\r\n", (int32_t)BATTSENSOR_GetVCell(), (int32_t)BATTSENSOR_GetAvgVCell());
//		DBG_Print("-------------- Current: %d uA, AvgCurrent: %d uA.\r\n", (int32_t)BATTSENSOR_GetCurrent(), (int32_t)BATTSENSOR_GetAvgCurrent());
//		DBG_Print("-------------- BTemp: %d C, BAvgTemp: %d C.\r\n", (int32_t)BATTSENSOR_GetTemperature(), (int32_t)BATTSENSOR_GetAvgTemperature());
//		DBG_Print("-------------- IntTemp: %d C, ExtTemp: %d C.\r\n", (int32_t)TEMPSENSOR_Read(Internal), (int32_t)TEMPSENSOR_Read(External));
//		DBG_Print("-------------- X: %u , Y: %u , Z: %u .\r\n", _x, _y, _z);
//		DBG_Print("------------------------------------\r\n");
//		MGT_Sleep(Sensor_TaskId, 20000);
//	}
}

bool SENSOR_KeepAwake(void)
{
	if(   (true== POSSENSOR_KeepAwake())
			||(true== DIGISENSOR_KeepAwake())
			||(true== TEMPSENSOR_KeepAwake())
			||(true== BATTSENSOR_KeepAwake())
	  )
	{
		return true;
	}
	return false;
}
