/*
 * pipesensor.c
 *
 *  Created on: 8 Feb 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#include "common.h"
#include "pipesensor.h"
#include "pulsecntr.h"

static void PIPESENSE_BackFlow_Detect(void);
static void PIPESENSE_Burst_Detect(void);
static void PIPESENSE_NoConsumption_Detect(void);
static void PIPESENSE_Leakage_Detect(void);

static PIPESENSE_t ePipesense= {.enabled= false};

static uint32_t ulSamplingTimeMultiplier= 1;/*default is 1*/
static int32_t ulPreviousPulse= 0;
static uint32_t ulPreviousBackflowValue;
static uint32_t ulBurstSamplingInterval= 0;/*in seconds*/
static uint32_t ulNoConsumptionSamplingInterval= 0;/*in seconds*/
static uint32_t ulLeakageSamplingInterval= 0;/*in seconds*/

static bool bBackFlowDetected= false;
static bool bBurstDetected= false;
static bool bNoConsumptionDetected= false;
static bool bLeakageDetected= false;

static bool bBackFlowFlag= false;
static bool bBurstFlag= false;
static bool bNoConsumptionFlag= false;
static bool bLeakageFlag= false;


static void PIPESENSE_BackFlow_Detect(void)
{
	if((TRACSENSw== config.pulseCntr.mode)||(TRACSENS== config.pulseCntr.mode)|| (TRACSENSi== config.pulseCntr.mode))/*exclusive for TRACSENS encoder*/
	{
		if(PULSECNTR_BackflowValue()< ulPreviousBackflowValue)
		{
			ulPreviousBackflowValue= PULSECNTR_BackflowValue();/*non cumulative, reset when forward flow*/
		}
		config.sensors.pipe.backwardPulse= (PULSECNTR_BackflowValue()- ulPreviousBackflowValue);
	}

	if((PULSECNTR_BackflowValue()- ulPreviousBackflowValue)>= config.sensors.pipe.backflowThreshold)
	{
		bBackFlowDetected= true;
		bBackFlowFlag= true;
	}
}

uint32_t PIPESENSE_BackFlow_GetCurrentValue(void)
{
	return (PULSECNTR_BackflowValue()- ulPreviousBackflowValue);
}


bool PIPESENSE_BackFlow_GetFlag(void)
{
	return bBackFlowFlag;
}

void PIPESENSE_BackFlow_SetFlag(bool _flag)
{
	if(false== _flag)
	{
		ulPreviousBackflowValue= PULSECNTR_BackflowValue();/*'clear' backflow*/
	}
	bBackFlowFlag= _flag;
}

static void PIPESENSE_Burst_Detect(void)
{
	if(ulBurstSamplingInterval> (config.sensors.pipe.burstSamplingInterval/ config.sensors.pipe.rateSeconds))
	{
		/*raise flag*/
		bBurstDetected= true;
		bBurstFlag= true;
		ulBurstSamplingInterval= 0;/*reset*/
	}
	else if(config.sensors.pipe.burstThreshold> (config.sensors.pipe.rate* config.pulseCntr.literPerPulse))
	{
		bBurstDetected= false;
		ulBurstSamplingInterval= 0;/*reset*/
	}
	else
	{
		ulBurstSamplingInterval++;
	}
}

bool PIPESENSE_Burst_GetFlag(void)
{
	return bBurstFlag;
}

void PIPESENSE_Burst_SetFlag(bool _flag)
{
	bBurstFlag= _flag;
}

static void PIPESENSE_NoConsumption_Detect(void)
{
	if(ulNoConsumptionSamplingInterval> (config.sensors.pipe.noConsumpSamplingInterval/ config.sensors.pipe.rateSeconds))
	{
		/*raise flag*/
		bNoConsumptionDetected= true;
		bNoConsumptionFlag= true;
		ulNoConsumptionSamplingInterval= 0;/*reset*/
	}
	else if(0< (config.sensors.pipe.rate* config.pulseCntr.literPerPulse))
	{
		bNoConsumptionDetected= false;
		ulNoConsumptionSamplingInterval= 0;/*reset*/
	}
	else
	{
		ulNoConsumptionSamplingInterval++;
	}
}

bool PIPESENSE_NoConsumption_GetFlag(void)
{
	return bNoConsumptionFlag;
}

void PIPESENSE_NoConsumption_SetFlag(bool _flag)
{
	bNoConsumptionFlag= _flag;
}

static void PIPESENSE_Leakage_Detect(void)
{
	if(ulLeakageSamplingInterval> (config.sensors.pipe.leakageSamplingInterval/ config.sensors.pipe.rateSeconds))
	{
		bLeakageDetected= true;
		bLeakageFlag= true;
		ulLeakageSamplingInterval= 0;/*reset*/
	}
	else if((config.sensors.pipe.leakageThreshold< (config.sensors.pipe.slowRate* config.pulseCntr.literPerPulse))|| (0== (config.sensors.pipe.slowRate* config.pulseCntr.literPerPulse)))
	{
		bLeakageDetected= false;
		ulLeakageSamplingInterval= 0;/*reset*/
	}
	else
	{
		ulLeakageSamplingInterval++;;
	}
}

bool PIPESENSE_Leakage_GetFlag(void)
{
	return bLeakageFlag;
}

void PIPESENSE_Leakage_SetFlag(bool _flag)
{
	bLeakageFlag= _flag;
}

void PIPESENSE_Init(void)
{
	if(0== config.sensors.pipe.rateSeconds)
	{
		return;
	}
	ulSamplingTimeMultiplier= 1;/*default is 1*/
	ulPreviousPulse= PULSECNTR_Value();
	ulPreviousBackflowValue= PULSECNTR_BackflowValue();/*'clear' backflow*/
	ulBurstSamplingInterval= 0;/*in seconds*/
	ulNoConsumptionSamplingInterval= 0;/*in seconds*/
	ulLeakageSamplingInterval= 0;/*in seconds*/

	bBackFlowDetected= false;
	bBurstDetected= false;
	bNoConsumptionDetected= false;
	bLeakageDetected= false;

	bBackFlowFlag= 0;
	bBurstFlag= 0;
	bNoConsumptionFlag= 0;
	bLeakageFlag= 0;

	ePipesense.enabled= true;
	ePipesense.samplingPeriod= config.sensors.pipe.rateSeconds;
	ePipesense.flowrate= 0;
	ePipesense.flowrateMin= 0;
	ePipesense.flowrateMax= 0;
	ePipesense.flowrateSlow= 0;

	MGT_SetTimeout(PipeSensor_TaskId, config.sensors.pipe.rateSeconds);
}

void PIPESENSOR_Task(void)
{
	if(false== ePipesense.enabled)
	{
		return;
	}

	PIPESENSE_BackFlow_Detect();

	if(true== MGT_IsTimeout(PipeSensor_TaskId))
	{
		MGT_SetTimeout(PipeSensor_TaskId, ePipesense.samplingPeriod);

		int32_t _currentPulse= PULSECNTR_Value();

		ePipesense.flowrate= (_currentPulse- ulPreviousPulse)/ (ePipesense.samplingPeriod/ 1.0);

		if(ulPreviousPulse!= _currentPulse)
		{
			ePipesense.flowrateSlow=
					(_currentPulse- ulPreviousPulse)
					/ ((ePipesense.samplingPeriod* ulSamplingTimeMultiplier)/ 1.0);
			ulSamplingTimeMultiplier= 1;
		}
		else
		{
			if(3600 <(ePipesense.samplingPeriod* ulSamplingTimeMultiplier))
			{
				/*if more than one hour no pulse we reset slow rate*/
				ePipesense.flowrateSlow= 0;
				ulSamplingTimeMultiplier= 1;
			}
			else
			{
				/*no pulse diff since previous sample so we wait more*/
				ulSamplingTimeMultiplier++;
			}
		}
		ulPreviousPulse= _currentPulse;

		if(ePipesense.flowrate> ePipesense.flowrateMax)
		{
			ePipesense.flowrateMax= ePipesense.flowrate;
		}

		if(
				(0!= ePipesense.flowrate)&&
				((ePipesense.flowrate< ePipesense.flowrateMin)|| (0== ePipesense.flowrateMin))/*we also don't want minRate to be zero*/
		  )
		{
			ePipesense.flowrateMin= ePipesense.flowrate;
		}

		PIPESENSE_Burst_Detect();
		PIPESENSE_NoConsumption_Detect();
		PIPESENSE_Leakage_Detect();
	}
}

uint8_t PIPESENSOR_TaskState(void)
{
	return TaskStateSleep;
}
