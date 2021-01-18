/*
 * sensor.c
 *
 *  Created on: 18 Jan 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#include "sensor.h"
#include "digitalsensor.h"
#include "tempsensor.h"

void SENSOR_Init(void)
{
	DIGISENSOR_Init();
	TEMPSENSOR_Init(true, true);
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

void SENSOR_Task(void)
{
	DIGISENSOR_Task();
	TEMPSENSOR_Task();
}

bool SENSOR_KeepAwake(void)
{
	if(   (true== DIGISENSOR_KeepAwake())
		||(true== TEMPSENSOR_KeepAwake())
	  )
	{
		return true;
	}
	return false;
}
