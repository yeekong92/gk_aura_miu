/*
 * sensor.c
 *
 *  Created on: 18 Jan 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#include "common.h"
#include "sensor.h"
#include "digitalsensor.h"
#include "tempsensor.h"
#include "batterysensor.h"

void SENSOR_Init(void)
{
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
	DIGISENSOR_Task();
	TEMPSENSOR_Task();
	BATTSENSOR_Task();

	if(true== MGT_IsAwake(Sensor_TaskId))
	{
		float BATTSENSOR_GetVCell(void);
		float BATTSENSOR_GetAvgVCell(void);
		float BATTSENSOR_GetCurrent(void);
		float BATTSENSOR_GetAvgCurrent(void);
		DBG_Print("-------------- Counter: %u, CurrentConsumed: %u mA.\r\n", BATTSENSOR_GetQH(), (uint32_t)(BATTSENSOR_GetCurrentUsed()* 1000));
		DBG_Print("-------------- RepCap: %u, RepSOC: %u %.\r\n", BATTSENSOR_GetRepSOC(), BATTSENSOR_GetRepCap());
		DBG_Print("-------------- VCell: %u mV, AvgVCell: %u mV.\r\n", (uint32_t)BATTSENSOR_GetVCell(), (uint32_t)BATTSENSOR_GetAvgVCell());
		DBG_Print("-------------- Current: %u uA, AvgCurrent: %u uA.\r\n", (uint32_t)BATTSENSOR_GetCurrent(), (uint32_t)BATTSENSOR_GetAvgCurrent());
		MGT_Sleep(Sensor_TaskId, 15000);
	}
}

bool SENSOR_KeepAwake(void)
{
	if(   (true== DIGISENSOR_KeepAwake())
		||(true== TEMPSENSOR_KeepAwake())
		||(true== BATTSENSOR_KeepAwake())
	  )
	{
		return true;
	}
	return false;
}
