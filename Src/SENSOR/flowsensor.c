/*
 * flowsensor.c
 *
 *  Created on: 8 Feb 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#include "common.h"
#include "flowsensor.h"
#include "pulsecntr.h"

static void FLOWSENSOR_SetTimeout(uint32_t _ms);
static bool FLOWSENSOR_IsTimeout(void);

static FLOWSENSOR_Task_t eFlowsensor= {.enabled= false};

static void FLOWSENSOR_SetTimeout(uint32_t _ms)
{
	MGT_SetTimeout(FLOWSENSOR_TaskId, _ms);
}

static bool FLOWSENSOR_IsTimeout(void)
{
	return MGT_IsTimeout(FLOWSENSOR_TaskId);
}

float FLOWSENSOR_Get(FLOWSENSOR_FlowStats_t _type)
{
	float _value= -1;

	switch(_type)
	{
		case FLOWRATE_FlowStats:
			_value= eFlowsensor.flowrate;
			break;

		case FLOWRATEMIN_FlowStats:
			_value= eFlowsensor.flowrateMin;
			break;

		case FLOWRATEMAX_FlowStats:
			_value= eFlowsensor.flowrateMax;
			break;

		case FLOWRATESLOW_FlowStats:
			_value= eFlowsensor.flowrateSlow;
			break;

		case BACKFLOW_FlowStats:
			_value= eFlowsensor.currentBackflowValue;
			break;

		case BACKFLOWMAX_FlowStats:
			_value= eFlowsensor.backflowMax;
			break;

		default:
			break;
	}

	return _value;
}

static void FLOWSENSOR_DetectBackFlow(void)
{
	int32_t _currValue= PULSECNTR_Value();
	PULSECNTR_CounterDirection_t _currDir=  PULSECNTR_Direction();
	static uint32_t _prevBackflowValue= 0;
	static uint32_t _remainingBackflowValue= 0;

	if(UNKNOWN_CounterDirection== eFlowsensor.previousDirection)
	{
		if(FORWARD_CounterDirection== _currDir)
		{
			eFlowsensor.previousDirection= BACKWARD_CounterDirection;
			eFlowsensor.previousValue= eFlowsensor.previousBackflowMarker= _currValue- 1;
		}
		else if(BACKWARD_CounterDirection== _currDir)
		{
			eFlowsensor.previousDirection= FORWARD_CounterDirection;
			eFlowsensor.previousValue= eFlowsensor.previousBackflowMarker= _currValue+ 1;
		}
	}

	if(BACKWARD_CounterDirection== _currDir)
	{
		if(FORWARD_CounterDirection== eFlowsensor.previousDirection)/*backward transition*/
		{
			eFlowsensor.previousDirection= _currDir;
		}

		uint32_t _thisBackflowValue= (eFlowsensor.previousBackflowMarker- _currValue);

		eFlowsensor.currentBackflowValue= _thisBackflowValue+ _remainingBackflowValue;

		if(_prevBackflowValue< _thisBackflowValue)
		{
			eFlowsensor.totalBackflowPulse+= (_thisBackflowValue- _prevBackflowValue);
			_prevBackflowValue= _thisBackflowValue;
		}

		if((eFlowsensor.currentBackflowValue- eFlowsensor.backflowValueMarker)>= eFlowsensor.backflowThreshold)
		{
			eFlowsensor.backflowDetected= true;
			eFlowsensor.backflowMaskBit= 1;
		}
	}
	else if(FORWARD_CounterDirection== _currDir)
	{
		if(BACKWARD_CounterDirection== eFlowsensor.previousDirection)/*forward transition*/
		{
			_prevBackflowValue= 0;
			eFlowsensor.previousDirection= _currDir;
		}

		if(_currValue> eFlowsensor.previousValue)
		{
			int32_t _currBackflowValue= eFlowsensor.currentBackflowValue- (_currValue- eFlowsensor.previousValue);
			_remainingBackflowValue= eFlowsensor.currentBackflowValue= (_currBackflowValue> 0)? _currBackflowValue: 0;
			eFlowsensor.backflowValueMarker= eFlowsensor.currentBackflowValue;
		}

		eFlowsensor.previousBackflowMarker= _currValue;
	}

	eFlowsensor.previousValue= _currValue;
}

bool FLOWSENSOR_GetBackFlowFlag(void)
{
	return eFlowsensor.backflowDetected;
}

uint32_t FLOWSENSOR_GetCurrentBackFlowValue(void)
{
	return eFlowsensor.currentBackflowValue;
}

void FLOWSENSOR_SetBackFlowFlag(bool _flag)
{
	if(false== _flag)
	{
		eFlowsensor.backflowValueMarker= eFlowsensor.currentBackflowValue;
	}
	eFlowsensor.backflowDetected= _flag;
	eFlowsensor.backflowMaskBit= (true== _flag)? 1: 0;
}

uint8_t FLOWSENSOR_GetBackFlowMaskBit(void)
{
	return eFlowsensor.backflowMaskBit;
}

void FLOWSENSOR_Init(void)
{
	if(0== config.sensors.flow.samplingPeriod_s)
	{
		return;
	}

	eFlowsensor.enabled= true;
	eFlowsensor.samplingPeriod_ms= config.sensors.flow.samplingPeriod_s* 1000;
	eFlowsensor.flowrate= 0;
	eFlowsensor.flowrateMin= 0;
	eFlowsensor.flowrateMax= 0;
	eFlowsensor.flowrateSlow= 0;
	eFlowsensor.backflow= 0;
	eFlowsensor.backflowMax= 0;
	eFlowsensor.samplingTimeMultiplier= 1;/*default is 1*/
	eFlowsensor.previousPulse= PULSECNTR_Value();
	eFlowsensor.previousValue= PULSECNTR_Value();
	eFlowsensor.previousBackflowMarker= PULSECNTR_Value();
	eFlowsensor.previousDirection= PULSECNTR_Direction();
	eFlowsensor.backflowValueMarker= 0;
	eFlowsensor.currentBackflowValue= 0;
	eFlowsensor.backflowDetected= false;
	eFlowsensor.backflowMaskBit= 0;

	FLOWSENSOR_SetTimeout(eFlowsensor.samplingPeriod_ms);
}

void FLOWSENSOR_Task(void)
{
	if(false== eFlowsensor.enabled)
	{
		return;
	}

	FLOWSENSOR_DetectBackFlow();

	/*calculate flowrate*/
	if(true== FLOWSENSOR_IsTimeout())
	{
		FLOWSENSOR_SetTimeout(eFlowsensor.samplingPeriod_ms);

		int32_t _currentPulse= PULSECNTR_Value();

		eFlowsensor.flowrate= (_currentPulse- eFlowsensor.previousPulse)/ (eFlowsensor.samplingPeriod_ms/ 1000.0);

		if(eFlowsensor.previousPulse!= _currentPulse)
		{
			eFlowsensor.flowrateSlow=
					(_currentPulse- eFlowsensor.previousPulse)
					/ ((eFlowsensor.samplingPeriod_ms* eFlowsensor.samplingTimeMultiplier)/ 1.0);
			eFlowsensor.samplingTimeMultiplier= 1;
		}
		else
		{
			if(3600 <(eFlowsensor.samplingPeriod_ms* eFlowsensor.samplingTimeMultiplier))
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
				(0< eFlowsensor.flowrate)&&/*we don't want zero and negative rate*/
				((eFlowsensor.flowrate< eFlowsensor.flowrateMin)|| (0== eFlowsensor.flowrateMin))/*we also don't want minRate to be zero*/
		  )
		{
			eFlowsensor.flowrateMin= eFlowsensor.flowrate;
		}

		//DBG_Print("#stat:mag2: display > curr:%d currentBf:%d flow:%d slowflow:%d\r\n",
		//		_currentPulse, eFlowsensor.currentBackflowValue, (uint32_t)eFlowsensor.flowrate, (uint32_t)eFlowsensor.flowrateSlow);
	}

}

uint8_t FLOWSENSOR_TaskState(void)
{
	return SLEEP_TaskState;
}
