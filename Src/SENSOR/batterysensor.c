/*
 * currentsensor.c
 *
 *  Created on: 19 Jan 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#include "common.h"
#include "batterysensor.h"
#include "max17260.h"

BATTSENSOR_settings_t eSettings={
};

void BATTSENSOR_M5_WriteParameters(void)
{
	uint16_t _value= 0x5555;

	MAX17260_Register_ReadSingle(0x3A, &_value);
	MAX17260_Register_WriteSingle(0x3A, _value);
}

void BATTSENSOR_M5_ReadParameters(void)
{
	uint16_t _value= 0x5555;

	MAX17260_Register_ReadSingle(0x3A, &_value);
}

void BATTSENSOR_Init(void)
{
	MAX17260_Init();
	BATTSENSOR_M5_WriteParameters();
}

void BATTSENSOR_Task(void)
{
	MAX17260_Task();
}

bool BATTSENSOR_KeepAwake(void)
{
	return MAX17260_KeepAwake();
}
