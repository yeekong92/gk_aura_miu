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

void BATTSENSOR_OverflowCallback(void)
{
	ulCapacityMultiplier++;
}

uint32_t BATTSENSOR_GetQH(void)
{
	uint16_t _value;

	MAX17260_Register_ReadSingle(QH, &_value);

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
	float _oneUnit= (0.0000015625/ BATTSENSOR_CFG_RSENSE_VALUE);/*5uV / RSense*/

	MAX17260_Register_ReadSingle(CURRENT, (uint16_t*)&_value);

	return ((_value* _oneUnit)* 1000000);
}

float BATTSENSOR_GetAvgCurrent(void)
{
	int16_t _value;
	float _oneUnit= (0.0000015625/ BATTSENSOR_CFG_RSENSE_VALUE);/*5uV / RSense*/

	MAX17260_Register_ReadSingle(AVG_CURRENT, (uint16_t*)&_value);

	return ((_value* _oneUnit)* 1000000);
}

float BATTSENSOR_GetCurrentUsed(void)
{
	float _counter= BATTSENSOR_GetQH()/ 1.0;
	float _oneUnit= (0.000005/ BATTSENSOR_CFG_RSENSE_VALUE);/*5uV / RSense*/

	return (_counter* _oneUnit);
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

void BATTSENSOR_Init(void)
{
	MAX17260_Init();
	BATTSENSOR_SetCoulombCounter();
}

/*
Sorry for the delay.
I think the method you said is okay. You could use the 0.2ohm Rsense and overflow the capacity 12 or more times.

The MAX17260 has SOC Alert function. You could use SOC Alert to remind the MCU the overflow of the QH register. The Smn bit of Status (00h) register will be set to 1 when the SOC is belows the SAlrtTh thresholds.

You could find the LearnCfg (28h) register from the User Guide of MAX17260. The LS(Learn Stage) value controls the influence of the voltage fuel gauge on the mixing algorithm. Learn Stage defaults to 0h, making the voltage fuel gauge dominate. Learn Stage then advances to 7h over the course of two full cell cycles to make the coulomb counter dominate. Host software can write the Learn Stage value to 7h to advance to the final stage at any time.

For the lisocl2 19Ah primary battery application, you could write the Learn Stage value to 7h, write the DesignCap value to 1.6Ah. As the coulomb counter dominates the RepSoc it's okay to use the RepSoc as the SOC alert.
*/


void BATTSENSOR_Task(void)
{
	MAX17260_Task();
}

uint8_t BATTSENSOR_TaskState(void)
{
	return MAX17260_TaskState();
}
