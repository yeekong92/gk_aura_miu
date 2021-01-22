/*
 * tempsensor.c
 *
 *  Created on: 18 Jan 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#include "tempsensor.h"
#include "lis2dh12.h"
#include "mcuadc.h"

static void TEMPSENSOR_Internal_Init(void);
static ErrorStatus TEMPSENSOR_Internal_Enable(bool _enable);
static int8_t TEMPSENSOR_Internal_Read(void);
static void TEMPSENSOR_Internal_Task(void);
static void TEMPSENSOR_External_Init(void);
static ErrorStatus TEMPSENSOR_External_Enable(bool _enable);
static int16_t TEMPSENSOR_External_Read(void);
static void TEMPSENSOR_External_Task(void);

static void TEMPSENSOR_Internal_Init(void)
{
	MCUADC_Init();
}

static ErrorStatus TEMPSENSOR_Internal_Enable(bool _enable)
{
	return SUCCESS;
}

static int8_t TEMPSENSOR_Internal_Read(void)
{
	int8_t _temp= MCUADC_Temperature_GetValue();

	return _temp;
}

static void TEMPSENSOR_Internal_Task(void)
{
	MCUADC_Task();
}

static void TEMPSENSOR_External_Init(void)
{
	LIS2DH12_Init();
}

static ErrorStatus TEMPSENSOR_External_Enable(bool _enable)
{
	uint8_t _en1En0;
	uint8_t _ctrl_reg4;
	uint8_t _compare1, _compare2;


//	uint8_t _whoAmI;
//	LIS2DH12_Register_ReadSingle(0x0F, &_whoAmI);
//	if(0b00110011!= _whoAmI)
//	{
//		/*TODO: error hadler here*/
//		while(1);
//	}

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

	/*compare and verify*/
	LIS2DH12_Register_ReadSingle(0x1F, &_compare1);
	LIS2DH12_Register_ReadSingle(0x23, &_compare2);

	if((_compare1== _en1En0)&& (_compare2= _ctrl_reg4))
	{
		return SUCCESS;
	}

	return ERROR;
}

static int16_t TEMPSENSOR_External_Read(void)
{
	uint8_t _status;
	uint8_t _outTempL= 0xFF;
	uint8_t _outTempH= 0xFF;
	int16_t _temp;

	LIS2DH12_Register_ReadSingle(0x07, (&_status));
	LIS2DH12_Register_ReadSingle(0x0C, (&_outTempL));
	LIS2DH12_Register_ReadSingle(0x0D, (&_outTempH));

	_temp= ((_outTempL<< 8)|_outTempH);

	return _temp;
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
			_temp= (int8_t)TEMPSENSOR_Internal_Read();
			break;
		case External:
			_temp= (int8_t)TEMPSENSOR_External_Read();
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
	if(
		(true== LIS2DH12_KeepAwake())
		||(true== MCUADC_KeepAwake())
	   )
	{
		return true;
	}
	return false;
}
