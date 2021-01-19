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
#include "currentsensor.h"

void SENSOR_Init(void)
{
	DIGISENSOR_Init();
	TEMPSENSOR_Init(true, true);
	CURRSENSOR_Init();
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
uint32_t CURRSENSOR_GetQH(void);
uint16_t CURRSENSOR_GetRepCap(void);
uint16_t CURRSENSOR_GetRepSOC(void);

void SENSOR_Task(void)
{
	DIGISENSOR_Task();
	TEMPSENSOR_Task();
	CURRSENSOR_Task();

	if(true== MGT_IsAwake(Sensor_TaskId))
	{
		float CURRSENSOR_GetVCell(void);
		float CURRSENSOR_GetAvgVCell(void);
		float CURRSENSOR_GetCurrent(void);
		float CURRSENSOR_GetAvgCurrent(void);
		DBG_Print("-------------- Counter: %u, CurrentConsumed: %u mA.\r\n", CURRSENSOR_GetQH(), (uint32_t)(CURRSENSOR_GetCurrentUsed()* 1000));
		DBG_Print("-------------- RepCap: %u, RepSOC: %u %.\r\n", CURRSENSOR_GetRepSOC(), CURRSENSOR_GetRepCap());
		DBG_Print("-------------- VCell: %u mV, AvgVCell: %u mV.\r\n", (uint32_t)CURRSENSOR_GetVCell(), (uint32_t)CURRSENSOR_GetAvgVCell());
		DBG_Print("-------------- Current: %u uA, AvgCurrent: %u uA.\r\n", (uint32_t)CURRSENSOR_GetCurrent(), (uint32_t)CURRSENSOR_GetAvgCurrent());
		MGT_Sleep(Sensor_TaskId, 15000);
	}
}

bool SENSOR_KeepAwake(void)
{
	if(   (true== DIGISENSOR_KeepAwake())
		||(true== TEMPSENSOR_KeepAwake())
		||(true== CURRSENSOR_KeepAwake())
	  )
	{
		return true;
	}
	return false;
}
