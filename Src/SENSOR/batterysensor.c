/*
 * batterysensor.c
 *
 *  Created on: 19 Jan 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#include "common.h"
#include "batterysensor.h"
#include "max17260.h"

static void BATTSENSOR_SetCoulombCounter(void);
static uint32_t ulCapacityMultiplier= 0;
static float fMinCurrent= 99999;
static float fMaxCurrent= 0;

static void BATTSENSOR_SetCoulombCounter(void)
{
	/*init MAX17260 as coulomb counter*/
	uint16_t _value= 0;

	/*3. Set maximum design capacity.*/
	_value= 0xFFFF;
	MAX17260_Register_WriteSingle(DESIGN_CAP, _value);
	MAX17260_Register_ReadSingle(DESIGN_CAP, &_value);

	/*1. Write 0x07 to LearnCfg to let coulomb counter dominate.*/
	MAX17260_Register_ReadSingle(LEARN_CFG, &_value);
	_value&= ~(0b111<< 4);
	_value|= (0x7<< 4);
	MAX17260_Register_WriteSingle(LEARN_CFG, _value);

	/*2. Set SOC % threshold for alert(notify as overflow, increase multiplication counter).*/
	_value= (uint16_t)(98<< 8)| 2;/*if the percentage more than 99*/
	MAX17260_Register_WriteSingle(S_ALRT_TH, _value);

	/*3. Set alert for RepSOC register.*/
	MAX17260_Register_ReadSingle(MISC_CFG, &_value);
	_value&= ~(0b11<< 0);
	_value|= (0x00<< 0);
	MAX17260_Register_WriteSingle(MISC_CFG, _value);

	/* Enable Alert*/
	MAX17260_Register_ReadSingle(CONFIG, &_value);
	_value&= ~(0b1<< 3);
	_value|= (0x1<< 3);
	MAX17260_Register_WriteSingle(CONFIG, _value);
}

static void BATTSENSOR_LWInit(void)
{
	uint16_t _HibCFG;

	MAX17260_Register_ReadSingle(HIB_CFG, &_HibCFG);

	/*exit hibernate mode sequence*/
	MAX17260_Register_WriteSingle(SOFT_WAKEUP, 0x90);
	MAX17260_Register_WriteSingle(HIB_CFG, 0x00);
	MAX17260_Register_WriteSingle(SOFT_WAKEUP, 0x00);

	MAX17260_Register_WriteSingle(DESIGN_CAP, 0x7FF8);
	MAX17260_Register_WriteSingle(I_CHG_TERM, 0x1900);
	MAX17260_Register_WriteSingle(V_EMPTY, 0x783F);
	MAX17260_Register_WriteSingle(LEARN_CFG, 0x44F6);
	MAX17260_Register_WriteSingle(FILTER_CFG, 0xCEA4);
	MAX17260_Register_WriteSingle(C_OFF, 0xFFFF);
	MAX17260_Register_WriteSingle(C_GAIN, 0x0400);
	MAX17260_Register_WriteSingle(FULL_CAP, 0x9474);
	MAX17260_Register_WriteSingle(R_CELL, 0x0290);
	MAX17260_Register_WriteSingle(TIMER, 0x0000);
	MAX17260_Register_WriteSingle(TIMER_H, 0x0000);
	MAX17260_Register_WriteSingle(CONFIG, 0x2210);
	MAX17260_Register_WriteSingle(CONFIG2, 0x0658);
	MAX17260_Register_WriteSingle(MODEL_CFG, 0x8000);
	MAX17260_Register_WriteSingle(HIB_CFG, 0x8F0C);
}

void BATTSENSOR_OverflowCallback(void)
{
	ulCapacityMultiplier++;
}

bool BATTSENSOR_IsPOR(void)
{
	uint16_t _value;

	MAX17260_Register_ReadSingle(STATUS, &_value);

	return ((_value& 0b10)!= 0)? true: false;
}

void BATTSENSOR_ClearPOR(void)
{
	uint16_t _value;

	MAX17260_Register_ReadSingle(STATUS, &_value);
	MAX17260_Register_WriteSingle(STATUS, _value& (~(0b10)));
}

bool BATTSENSOR_IsDataNotReady(void)
{
	uint16_t _value;

	MAX17260_Register_ReadSingle(F_STAT, &_value);

	return ((_value& 0b1)!= 0)? true: false;
}

uint16_t BATTSENSOR_GetRawQH(void)
{
	uint16_t _value;

	MAX17260_Register_ReadSingle(QH, &_value);

	return _value;
}

uint32_t BATTSENSOR_GetQH(void)
{
	uint16_t _value= BATTSENSOR_GetRawQH();

	return (0x8000* ulCapacityMultiplier)+ (0xFFFF- _value);
}

uint16_t BATTSENSOR_GetRepCap(void)
{
	uint16_t _value;

	MAX17260_Register_ReadSingle(REP_CAP, &_value);

	return _value;
}

uint16_t BATTSENSOR_GetRepSOC(void)
{
	uint16_t _value;

	MAX17260_Register_ReadSingle(REP_SOC, &_value);

	return _value;
}

float BATTSENSOR_GetVCell(void)
{
	uint16_t _value;
	float _oneUnit= 0.000078125;

	MAX17260_Register_ReadSingle(V_CELL, &_value);

	return ((_value* _oneUnit)* 1000);
}

float BATTSENSOR_GetAvgVCell(void)
{
	uint16_t _value;
	float _oneUnit= 0.000078125;

	MAX17260_Register_ReadSingle(AVG_V_CELL, &_value);

	return ((_value* _oneUnit)* 1000);
}

float BATTSENSOR_GetCurrent(void)
{
	int16_t _value;
	float _oneUnit= (-0.0000015625/ BATTSENSOR_CFG_RSENSE_VALUE);/*5uV / RSense*/

	MAX17260_Register_ReadSingle(CURRENT, (uint16_t*)&_value);

	return ((_value* _oneUnit)* 1000000);
}

float BATTSENSOR_GetAvgCurrent(void)
{
	int16_t _value;
	float _oneUnit= (-0.0000015625/ BATTSENSOR_CFG_RSENSE_VALUE);/*5uV / RSense*/
	float _current;

	MAX17260_Register_ReadSingle(AVG_CURRENT, (uint16_t*)&_value);

	_current= ((_value* _oneUnit)* 1000000);

	if(0< _current)
	{
		if(fMinCurrent> _current)
		{
			fMinCurrent= _current;
		}
		else if(fMaxCurrent< _current)
		{
			fMaxCurrent= _current;
		}
	}

	return _current;
}

float BATTSENSOR_GetMinCurrent(void)
{
	return fMinCurrent;
}

float BATTSENSOR_GetMaxCurrent(void)
{
	return fMaxCurrent;
}

float BATTSENSOR_GetCurrentUsed(void)
{
	float _counter= BATTSENSOR_GetQH()/ 1.0;
	float _oneUnit= (0.000005/ BATTSENSOR_CFG_RSENSE_VALUE);/*5uV / RSense*/

	return (_counter* _oneUnit);
}

float BATTSENSOR_GetCapacity(void)
{
	float _counter= BATTSENSOR_GetQH()/ 1.0;
	float _oneUnit= (0.000005/ BATTSENSOR_CFG_RSENSE_VALUE);/*5uV / RSense*/

	return (BATTSENSOR_CFG_DESIGN_CAPACITY- BATTSENSOR_GetCurrentUsed());
}

float BATTSENSOR_GetCapacityPercentage(void)
{
	return ((BATTSENSOR_GetCapacity()/ BATTSENSOR_CFG_DESIGN_CAPACITY)* 100);
}

float BATTSENSOR_GetTemperature(void)
{
	int16_t _value;
	float _oneUnit= 1/ 256.0;

	MAX17260_Register_ReadSingle(TEMP, (uint16_t*)&_value);

	return (_value* _oneUnit);
}

float BATTSENSOR_GetAvgTemperature(void)
{
	int16_t _value;
	float _oneUnit= 1/ 256.0;

	MAX17260_Register_ReadSingle(AVG_TA, (uint16_t*)&_value);

	return (_value* _oneUnit);
}


void BATTSENSOR_Hibernate(bool _enable, BATTSENSOR_BattSensorGain_t _gain)
{
	MAX17260_Register_WriteSingle(HIB_CFG, (true== _enable)? 0x8F0C: 0x810C);
	MAX17260_Register_WriteSingle(C_GAIN, (LOW_BattSensorGain== _gain)? 0x02BC: 0x0400);
}

void BATTSENSOR_Init(void)
{
	MAX17260_Init();
	if(true== BATTSENSOR_IsPOR())
	{
		UTILI_WaitUntil(false, BATTSENSOR_IsDataNotReady(), NULL, 1000);
		//BATTSENSOR_SetCoulombCounter();
		BATTSENSOR_LWInit();
		BATTSENSOR_ClearPOR();
	}
}

void BATTSENSOR_Task(void)
{
	MAX17260_Task();
}

uint8_t BATTSENSOR_TaskState(void)
{
	return MAX17260_TaskState();
}
