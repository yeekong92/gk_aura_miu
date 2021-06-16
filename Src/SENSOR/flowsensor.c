/*
 * flowsensor.c
 *
 *  Created on: 8 Feb 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#include "common.h"
#include "flowsensor.h"
#include "pulsecntr.h"

static FLOWSENSOR_Task_t eFlowsensor= {.enabled= false};

float FLOWSENSOR_Get(FLOWSENSOR_t _type)
{
	float _value= -1;

	switch(_type)
	{
		case FLOWSENSOR_FLOWRATE:
			_value= eFlowsensor.flowrate;
			break;

		case FLOWSENSOR_FLOWRATEMIN:
			_value= eFlowsensor.flowrateMin;
			break;

		case FLOWSENSOR_FLOWRATEMAX:
			_value= eFlowsensor.flowrateMax;
			break;

		case FLOWSENSOR_FLOWRATESLOW:
			_value= eFlowsensor.flowrateSlow;
			break;

		case FLOWSENSOR_BACKFLOW:
			_value= eFlowsensor.backflow;
			break;

		case FLOWSENSOR_BACKFLOWMAX:
			_value= eFlowsensor.backflowMax;
			break;

		default:
			break;
	}

	return _value;
}

void FLOWSENSOR_Init(void)
{
	if(0== config.sensors.flow.samplingPeriod_s)
	{
		return;
	}

	eFlowsensor.enabled= true;
	eFlowsensor.samplingPeriod= config.sensors.flow.samplingPeriod_s* 1000;
	eFlowsensor.flowrate= 0;
	eFlowsensor.flowrateMin= 0;
	eFlowsensor.flowrateMax= 0;
	eFlowsensor.flowrateSlow= 0;
	eFlowsensor.backflow= 0;
	eFlowsensor.backflowMax= 0;
	eFlowsensor.samplingTimeMultiplier= 1;/*default is 1*/
	eFlowsensor.previousPulse= PULSECNTR_Value();
	eFlowsensor.previousBackflow= PULSECNTR_BackflowValue();/*'clear' backflow*/

	MGT_SetTimeout(PipeSensor_TaskId, eFlowsensor.samplingPeriod);
}

void FLOWSENSOR_Task(void)
{
	if(false== eFlowsensor.enabled)
	{
		return;
	}

	/*calculate flowrate*/
	if(true== MGT_IsTimeout(PipeSensor_TaskId))
	{
		MGT_SetTimeout(PipeSensor_TaskId, eFlowsensor.samplingPeriod);

		int32_t _currentPulse= PULSECNTR_Value();

		eFlowsensor.flowrate= (_currentPulse- eFlowsensor.previousPulse)/ (eFlowsensor.samplingPeriod/ 1.0);

		if(eFlowsensor.previousPulse!= _currentPulse)
		{
			eFlowsensor.flowrateSlow=
					(_currentPulse- eFlowsensor.previousPulse)
					/ ((eFlowsensor.samplingPeriod* eFlowsensor.samplingTimeMultiplier)/ 1.0);
			eFlowsensor.samplingTimeMultiplier= 1;
		}
		else
		{
			if(3600 <(eFlowsensor.samplingPeriod* eFlowsensor.samplingTimeMultiplier))
			{
				/*if more than one hour no pulse we reset slow rate*/
				eFlowsensor.flowrateSlow= 0;
				eFlowsensor.samplingTimeMultiplier= 1;
			}
			else
			{
				/*no pulse diff since previous sample so we wait more*/
				eFlowsensor.samplingTimeMultiplier++;
			}
		}
		eFlowsensor.previousPulse= _currentPulse;

		if(eFlowsensor.flowrate> eFlowsensor.flowrateMax)
		{
			eFlowsensor.flowrateMax= eFlowsensor.flowrate;
		}

		if(
				(0!= eFlowsensor.flowrate)&&
				((eFlowsensor.flowrate< eFlowsensor.flowrateMin)|| (0== eFlowsensor.flowrateMin))/*we also don't want minRate to be zero*/
		  )
		{
			eFlowsensor.flowrateMin= eFlowsensor.flowrate;
		}
	}

	/*detect backflow*/
	if(PULSECNTR_BackflowValue()< eFlowsensor.previousBackflow)
	{
		eFlowsensor.previousBackflow= PULSECNTR_BackflowValue();/*non cumulative, reset when forward flow*/
	}
	eFlowsensor.backflow= (PULSECNTR_BackflowValue()- eFlowsensor.previousBackflow);

	if(eFlowsensor.backflow> eFlowsensor.backflowMax)
	{
		eFlowsensor.backflowMax= eFlowsensor.backflow;
	}
}

uint8_t FLOWSENSOR_TaskState(void)
{
	return TaskStateSleep;
}
