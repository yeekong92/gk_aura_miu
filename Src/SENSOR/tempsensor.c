/*
 * tempsensor.c
 *
 *  Created on: 18 Jan 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#include "tempsensor.h"
#include "lis2dh12.h"

static void TEMPSENSOR_Internal_Init(void);
static ErrorStatus TEMPSENSOR_Internal_Enable(bool _enable);
static int8_t TEMPSENSOR_Internal_Read(void);
static void TEMPSENSOR_Internal_Task(void);
static void TEMPSENSOR_External_Init(void);
static ErrorStatus TEMPSENSOR_External_Enable(bool _enable);
static int8_t TEMPSENSOR_External_Read(void);
static void TEMPSENSOR_External_Task(void);

static void TEMPSENSOR_Internal_Init(void)
{
}

static ErrorStatus TEMPSENSOR_Internal_Enable(bool _enable)
{
	return SUCCESS;
}

static int8_t TEMPSENSOR_Internal_Read(void)
{
	int8_t _temp= 0;

	return _temp;
}

static void TEMPSENSOR_Internal_Task(void)
{
}

static void TEMPSENSOR_External_Init(void)
{
	LIS2DH12_Init();
}

static ErrorStatus TEMPSENSOR_External_Enable(bool _enable)
{
	uint8_t _en1En0;
	uint8_t _ctrl_reg4;

	LIS2DH12_Register_ReadSingle(0x23, &_ctrl_reg4);

	if(true== _enable)
	{
		_en1En0= 0b11000000;
		_ctrl_reg4|= 0b10000000;
	}
	else
	{
		_en1En0= 0b0000000;
		_ctrl_reg4&= 0b01111111;
	}
	LIS2DH12_Register_WriteSingle(0x1F, _en1En0);
	LIS2DH12_Register_WriteSingle(0x23, _ctrl_reg4);

	return SUCCESS;
}

static int8_t TEMPSENSOR_External_Read(void)
{
	int8_t _outTempH= 0;

	LIS2DH12_Register_ReadSingle(0x0D, (uint8_t*)(&_outTempH));

	return _outTempH;
}

static void TEMPSENSOR_External_Task(void)
{
	/*temperature is by demand*/
}

int8_t TEMPSENSOR_Read(TEMPSENSOR_TypeDef _type)
{
	int8_t _temp= 0;

	switch(_type)
	{
		case Internal:
			_temp= TEMPSENSOR_Internal_Read();
			break;
		case External:
			_temp= TEMPSENSOR_External_Read();
			break;
		default:
			break;
	}

	return _temp;
}

void TEMPSENSOR_Init(bool _enableInternal, bool _enableExternal)
{
	if(true== _enableInternal)
	{
		TEMPSENSOR_Internal_Init();
		TEMPSENSOR_Internal_Enable(true);
	}

	if(true== _enableExternal)
	{
		TEMPSENSOR_External_Init();
		TEMPSENSOR_External_Enable(true);
	}
}

void TEMPSENSOR_Task(void)
{
	TEMPSENSOR_Internal_Task();
	TEMPSENSOR_External_Task();
}

bool TEMPSENSOR_KeepAwake(void)
{
	if(true== LIS2DH12_KeepAwake())
	{
		return true;
	}
	return false;
}
