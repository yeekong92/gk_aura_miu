/*
 * nbiotlwm2mobject.c
 *
 *  Created on: 3 Mar 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#include "common.h"
#include "ipsoobject.h"
#include "sensor.h"

float IPSOOBJ_GetResource(IPSOOBJ_Resource_Type_t _type)
{
	float _value= -1;
	switch(_type)
	{
		case IPSOOBJ_RESOURCE_TYPE_PBMAGCOUNT:
			_value= SENSOR_GetValue(PBMAGCOUNT_Sensor);
			break;
		case IPSOOBJ_RESOURCE_TYPE_TAMPERINCOUNT:
			_value= SENSOR_GetValue(TAMPERINCOUNT_Sensor);
			break;
		case IPSOOBJ_RESOURCE_TYPE_RSTAMPERCOUNT:
			_value= SENSOR_GetValue(RSTAMPERCOUNT_Sensor);
			break;
		case IPSOOBJ_RESOURCE_TYPE_VOLTAGE:
			_value= SENSOR_GetValue(INTERNAL_VOLTAGE_Sensor);
			break;
		case IPSOOBJ_RESOURCE_TYPE_MINVOLTAGE:
			_value= SENSOR_GetValue(INTERNAL_MINVOLTAGE_Sensor);
			break;
		case IPSOOBJ_RESOURCE_TYPE_MAXVOLTAGE:
			_value= SENSOR_GetValue(INTERNAL_MAXVOLTAGE_Sensor);
			break;
		case IPSOOBJ_RESOURCE_TYPE_TEMPERATURE:
			_value= SENSOR_GetValue(INTERNAL_TEMPERATURE_Sensor);
			break;
		case IPSOOBJ_RESOURCE_TYPE_MINTEMPERATURE:
			_value= SENSOR_GetValue(INTERNAL_MINTEMPERATURE_Sensor);
			break;
		case IPSOOBJ_RESOURCE_TYPE_MAXTEMPERATURE:
			_value= SENSOR_GetValue(INTERNAL_MAXTEMPERATURE_Sensor);
			break;
		case IPSOOBJ_RESOURCE_TYPE_CELLCAPACITY:
			_value= SENSOR_GetValue(CELLCAPACITY_Sensor);
			break;
		case IPSOOBJ_RESOURCE_TYPE_AVECURRENT:
			_value= SENSOR_GetValue(AVECURRENT_Sensor);
			break;
		case IPSOOBJ_RESOURCE_TYPE_POSITION_X:
			_value= SENSOR_GetValue(POSITION_X_Sensor);
			break;
		case IPSOOBJ_RESOURCE_TYPE_POSITION_Y:
			_value= SENSOR_GetValue(POSITION_Y_Sensor);
			break;
		case IPSOOBJ_RESOURCE_TYPE_POSITION_Z:
			_value= SENSOR_GetValue(POSITION_Z_Sensor);
			break;
		case IPSOOBJ_RESOURCE_TYPE_FLOWRATE:
			_value= SENSOR_GetValue(PIPE_FLOWRATE_Sensor);
			break;
		case IPSOOBJ_RESOURCE_TYPE_MINFLOWRATE:
			_value= SENSOR_GetValue(PIPE_MINFLOWRATE_Sensor);
			break;
		case IPSOOBJ_RESOURCE_TYPE_MAXFLOWRATE:
			_value= SENSOR_GetValue(PIPE_MAXFLOWRATE_Sensor);
			break;
		case IPSOOBJ_RESOURCE_TYPE_SLOWFLOWRATE:
			_value= SENSOR_GetValue(PIPE_SLOWFLOWRATE_Sensor);
			break;
		case IPSOOBJ_RESOURCE_TYPE_BACKFLOW:
			_value= SENSOR_GetValue(PIPE_BACKFLOW_Sensor);
			break;
		case IPSOOBJ_RESOURCE_TYPE_MAXBACKFLOW:
			_value= SENSOR_GetValue(PIPE_MAXBACKFLOW_Sensor);
			break;
		case IPSOOBJ_RESOURCE_TYPE_TIMESTAMP:
			_value= 120000;
			break;
		case IPSOOBJ_RESOURCE_TYPE_FRACTIMESTAMP:
			_value= 0.23;
			break;
		case IPSOOBJ_RESOURCE_TYPE_QUALITYINDICATOR:
			_value= 5;
			break;
		case IPSOOBJ_RESOURCE_TYPE_QUALITYLEVEL:
			_value= 100;
			break;
		default:
			break;
	}
	return _value;
}

void IPSOOBJ_ResetMinMax(void *_param)
{

}

void IPSOOBJ_Init(void)
{

}

void IPSOOBJ_Task(void)
{

}

uint8_t IPSOOBJ_TaskState(void)
{
	return SLEEP_TaskState;
}
