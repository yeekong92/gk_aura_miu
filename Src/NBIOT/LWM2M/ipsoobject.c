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
			_value= SENSOR_GetValue(SENSOR_PBMAGCOUNT);
			break;
		case IPSOOBJ_RESOURCE_TYPE_TAMPERINCOUNT:
			_value= SENSOR_GetValue(SENSOR_TAMPERINCOUNT);
			break;
		case IPSOOBJ_RESOURCE_TYPE_RSTAMPERCOUNT:
			_value= SENSOR_GetValue(SENSOR_RSTAMPERCOUNT);
			break;
		case IPSOOBJ_RESOURCE_TYPE_VOLTAGE:
			_value= SENSOR_GetValue(SENSOR_INTERNAL_VOLTAGE);
			break;
		case IPSOOBJ_RESOURCE_TYPE_MINVOLTAGE:
			_value= SENSOR_GetValue(SENSOR_INTERNAL_MINVOLTAGE);
			break;
		case IPSOOBJ_RESOURCE_TYPE_MAXVOLTAGE:
			_value= SENSOR_GetValue(SENSOR_INTERNAL_MAXVOLTAGE);
			break;
		case IPSOOBJ_RESOURCE_TYPE_TEMPERATURE:
			_value= SENSOR_GetValue(SENSOR_INTERNAL_TEMPERATURE);
			break;
		case IPSOOBJ_RESOURCE_TYPE_MINTEMPERATURE:
			_value= SENSOR_GetValue(SENSOR_INTERNAL_MINTEMPERATURE);
			break;
		case IPSOOBJ_RESOURCE_TYPE_MAXTEMPERATURE:
			_value= SENSOR_GetValue(SENSOR_INTERNAL_MAXTEMPERATURE);
			break;
		case IPSOOBJ_RESOURCE_TYPE_CELLCAPACITY:
			_value= SENSOR_GetValue(SENSOR_CELLCAPACITY);
			break;
		case IPSOOBJ_RESOURCE_TYPE_AVECURRENT:
			_value= SENSOR_GetValue(SENSOR_AVECURRENT);
			break;
		case IPSOOBJ_RESOURCE_TYPE_POSITION_X:
			_value= SENSOR_GetValue(SENSOR_POSITION_X);
			break;
		case IPSOOBJ_RESOURCE_TYPE_POSITION_Y:
			_value= SENSOR_GetValue(SENSOR_POSITION_Y);
			break;
		case IPSOOBJ_RESOURCE_TYPE_POSITION_Z:
			_value= SENSOR_GetValue(SENSOR_POSITION_Z);
			break;
		case IPSOOBJ_RESOURCE_TYPE_FLOWRATE:
			_value= SENSOR_GetValue(SENSOR_PIPE_FLOWRATE);
			break;
		case IPSOOBJ_RESOURCE_TYPE_MINFLOWRATE:
			_value= SENSOR_GetValue(SENSOR_PIPE_MINFLOWRATE);
			break;
		case IPSOOBJ_RESOURCE_TYPE_MAXFLOWRATE:
			_value= SENSOR_GetValue(SENSOR_PIPE_MAXFLOWRATE);
			break;
		case IPSOOBJ_RESOURCE_TYPE_SLOWFLOWRATE:
			_value= SENSOR_GetValue(SENSOR_PIPE_SLOWFLOWRATE);
			break;
		case IPSOOBJ_RESOURCE_TYPE_BACKFLOW:
			_value= SENSOR_GetValue(SENSOR_PIPE_BACKFLOW);
			break;
		case IPSOOBJ_RESOURCE_TYPE_MAXBACKFLOW:
			_value= SENSOR_GetValue(SENSOR_PIPE_MAXBACKFLOW);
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
	return TaskStateSleep;
}
