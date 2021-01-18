/*
 * lis2dh12.c
 *
 *  Created on: 18 Jan 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#include "lis2dh12.h"
#include "i2c1.h"

static ErrorStatus LIS2DH12_ReadReg(uint8_t _reg, uint8_t *_pBuffer, uint16_t _size);
static ErrorStatus LIS2DH12_WriteReg(uint8_t _reg, uint8_t *_pBuffer, uint16_t _size);

static ErrorStatus LIS2DH12_ReadReg(uint8_t _reg, uint8_t *_pBuffer, uint16_t _size)
{
	if(HAL_OK!= I2C1_MemRead(LIS2DH12_CFG_I2C_ADDRESS, (uint16_t)_reg, I2C_MEMADD_SIZE_8BIT, _pBuffer, _size, LIS2DH12_CFG_I2C_TIMEOUT_MAX))
	{
		if(HAL_OK!= I2C1_MemRead(LIS2DH12_CFG_I2C_ADDRESS, (uint16_t)_reg, I2C_MEMADD_SIZE_8BIT, _pBuffer, _size, LIS2DH12_CFG_I2C_TIMEOUT_MAX))
		{
			if(HAL_OK!= I2C1_MemRead(LIS2DH12_CFG_I2C_ADDRESS, (uint16_t)_reg, I2C_MEMADD_SIZE_8BIT, _pBuffer, _size, LIS2DH12_CFG_I2C_TIMEOUT_MAX))
			{
				I2C1_DeInit();
				I2C1_Init();
				return ERROR;
			}
		}
	}

	return SUCCESS;
}

static ErrorStatus LIS2DH12_WriteReg(uint8_t _reg, uint8_t *_pBuffer, uint16_t _size)
{
	if(HAL_OK!= I2C1_MemWrite(LIS2DH12_CFG_I2C_ADDRESS, (uint16_t)_reg, I2C_MEMADD_SIZE_8BIT, _pBuffer, _size, LIS2DH12_CFG_I2C_TIMEOUT_MAX))
	{
		if(HAL_OK!= I2C1_MemWrite(LIS2DH12_CFG_I2C_ADDRESS, (uint16_t)_reg, I2C_MEMADD_SIZE_8BIT, _pBuffer, _size, LIS2DH12_CFG_I2C_TIMEOUT_MAX))
		{
			if(HAL_OK!= I2C1_MemWrite(LIS2DH12_CFG_I2C_ADDRESS, (uint16_t)_reg, I2C_MEMADD_SIZE_8BIT, _pBuffer, _size, LIS2DH12_CFG_I2C_TIMEOUT_MAX))
			{
				I2C1_DeInit();
				I2C1_Init();
				return ERROR;
			}
		}
	}

	return SUCCESS;
}

ErrorStatus LIS2DH12_WriteRegSingle(uint8_t _reg, uint8_t _value)
{
	return LIS2DH12_WriteReg(_reg, &_value, 1);
}

ErrorStatus LIS2DH12_ReadRegSingle(uint8_t _reg, uint8_t *_value)
{
	*_value= 0;
	return LIS2DH12_ReadReg(_reg, _value, 1);
}

void LIS2DH12_Init(void)
{
	I2C1_Init();

	LL_EXTI_InitTypeDef EXTI_InitStruct;

	/*MEMS INT1*/
	MGT_EnablePortClock(MEMS_INT1_GPIO_Port);

	LL_APB2_GRP1_EnableClock(LL_APB2_GRP1_PERIPH_SYSCFG);
	LL_SYSCFG_SetEXTISource(MEMS_INT1_SYCFG_EXTI_Port, MEMS_INT1_SYCFG_EXTI_Line);

	LL_GPIO_SetPinPull(MEMS_INT1_GPIO_Port, MEMS_INT1_Pin, LL_GPIO_PULL_NO);
	LL_GPIO_SetPinMode(MEMS_INT1_GPIO_Port, MEMS_INT1_Pin, LL_GPIO_MODE_INPUT);

	EXTI_InitStruct.Line_0_31= MEMS_INT1_EXTI_Line;
	EXTI_InitStruct.LineCommand= ENABLE;
	EXTI_InitStruct.Mode= LL_EXTI_MODE_IT;
	EXTI_InitStruct.Trigger= LL_EXTI_TRIGGER_FALLING;
	LL_EXTI_Init(&EXTI_InitStruct);

	NVIC_SetPriority(MEMS_INT1_EXTI_IRQn, MGT_CFG_SENSOR_PRIORITY);
	NVIC_EnableIRQ(MEMS_INT1_EXTI_IRQn);


	/*MEMS INT2*/
	MGT_EnablePortClock(MEMS_INT2_GPIO_Port);

	LL_APB2_GRP1_EnableClock(LL_APB2_GRP1_PERIPH_SYSCFG);
	LL_SYSCFG_SetEXTISource(MEMS_INT2_SYCFG_EXTI_Port, MEMS_INT2_SYCFG_EXTI_Line);

	LL_GPIO_SetPinPull(MEMS_INT2_GPIO_Port, MEMS_INT2_Pin, LL_GPIO_PULL_NO);
	LL_GPIO_SetPinMode(MEMS_INT2_GPIO_Port, MEMS_INT2_Pin, LL_GPIO_MODE_INPUT);

	EXTI_InitStruct.Line_0_31= MEMS_INT2_EXTI_Line;
	EXTI_InitStruct.LineCommand= ENABLE;
	EXTI_InitStruct.Mode= LL_EXTI_MODE_IT;
	EXTI_InitStruct.Trigger= LL_EXTI_TRIGGER_FALLING;
	LL_EXTI_Init(&EXTI_InitStruct);

	NVIC_SetPriority(MEMS_INT2_EXTI_IRQn, MGT_CFG_SENSOR_PRIORITY);
	NVIC_EnableIRQ(MEMS_INT2_EXTI_IRQn);
}

void LIS2DH12_InitMode(void)
{
	switch(config.sensors.acceleroMode)
	{
		case LIS2DH12_MODE_CUSTOM:
			LIS2DH12_LoadRegisters();/*by default this registers array is based on LIS2DH12_SetupRemovalTilt and LIS2DH12_SetupFreeFall*/
		default:
			break;

		case LIS2DH12_MODE_6D_EXTENDED:
			LIS2DH12_SetDefaultRegisterValues();
			LIS2DH12_6DExtendedSetup();
			break;
	}
}

ErrorStatus LIS2DH12_6DExtendedSetup(void)
{
	LIS2DH12_WriteRegSingle(0x24, 0b00001000);/*latch int1*/
	LIS2DH12_WriteRegSingle(0x22, 0x40);
	LIS2DH12_WriteRegSingle(0x23, 0x00);
	LIS2DH12_WriteRegSingle(0x30, 0x7f);
	LIS2DH12_WriteRegSingle(0x32, config.sensors.accelero6DThreshold);
	LIS2DH12_WriteRegSingle(0x33, config.sensors.accelero6DThresClearance);
	//LIS2DH12_WriteRegSingle(0x32, LIS2DH12_6D_THRESHOLD);
	//LIS2DH12_WriteRegSingle(0x33, 0x06);
	LIS2DH12_WriteRegSingle(0x20, 0x3f);
	UTILI_usDelay(1000); /* Settling time 1 ms */

	return SUCCESS;
}

void LIS2DH12_6DExtendedCalibrate(void)
{
	int8_t _Acc;
	bool _isNegative;
	uint8_t _interruptMask= 0x7F;/*enable all 6D interrupt*/

	for(int i= 0; i< 3; i++)
	{
		_isNegative= false;
		LIS2DH12_ReadRegSingle(0x28+ (i* 2)+ 1, (uint8_t*)(&_Acc));/*read OUT_AXIS_H of particular axis*/
		if(0> _Acc)
		{
			_isNegative= true;
			_Acc*= -1;/*take absolute value(remove sign)*/
		}
		if((_Acc+ LIS2DH12_6D_THRESHOLD_CLEARANCE)>= LIS2DH12_6D_THRESHOLD)
		{
			/*not enough margin, need to disable that particular axis interrupt*/
			if(false== _isNegative)
			{
				_interruptMask&= ~(0x1<<((i* 2)+ 1));
			}
			else
			{
				_interruptMask&= ~(0x1<<((i* 2)));
			}
		}
	}
	LIS2DH12_WriteRegSingle(0x30, _interruptMask);
}

void LIS2DH12_ReadXYZ(void)
{
	uint8_t _regValues[6];

	for(int i= 0; i< 6; i++)
	{
		LIS2DH12_ReadRegSingle(0x28+ i, _regValues+ i);
	}

#if  ENABLE_DEBUG_PRINTF == 1
	char _string[256];
	int _len;
	tfp_sprintf(_string, "  X:%d, Y:%d, Z:%d\n",_regValues[1], _regValues[3], _regValues[5]);
	_len= strlen(_string);
	for(int i= 0; i< _len; i++)
	{
		pucDbgBuf[ucDbgTail++% DEBUG_IF_BUF_SIZE]= _string[i];
		//ucDbgTail++;
	}
#endif
}

ErrorStatus LIS2DH12_SetDefaultRegisterValues(void)
{
	/*we only interested on RW registers of LIS2DH12(see Register mapping)*/
	for(int i= 0x1E; i<= 0x26; i++)
	{
		uint8_t _val= 0x00;
		if(0x1e== i)
		{
			_val= 0b00010000;
		}

		if(0x20== i)
		{
			_val= 0b00000111;
		}

		if(SUCCESS!= LIS2DH12_WriteRegSingle(i, _val))
		{
			return ERROR;
		}
	}
	if(SUCCESS!= LIS2DH12_WriteRegSingle(0x2E, 0x00))
	{
		return ERROR;
	}
	if(SUCCESS!= LIS2DH12_WriteRegSingle(0x30, 0x00))
	{
		return ERROR;
	}
	for(int i= 0x32; i<= 0x34; i++)
	{
		if(SUCCESS!= LIS2DH12_WriteRegSingle(i, 0x00))
		{
			return ERROR;
		}
	}
	for(int i= 0x36; i<= 0x38; i++)
	{
		if(SUCCESS!= LIS2DH12_WriteRegSingle(i, 0x00))
		{
			return ERROR;
		}
	}
	for(int i= 0x3A; i<= 0x3F; i++)
	{
		if(SUCCESS!= LIS2DH12_WriteRegSingle(i, 0x00))
		{
			return ERROR;
		}
	}

	return SUCCESS;
}

ErrorStatus LIS2DH12_Registers_Write(uint8_t _buffer[])
{
	uint16_t regIndex= 0;

	/*we only interested on RW registers of LIS2DH12(see Register mapping)*/
	for(int i= 0x1E; i<= 0x26; i++)
	{
		if(SUCCESS!= LIS2DH12_WriteRegSingle(i, _buffer[regIndex++]))
		{
			return ERROR;
		}
	}
	if(SUCCESS!= LIS2DH12_WriteRegSingle(0x2E, _buffer[regIndex++]))
	{
		return ERROR;
	}
	if(SUCCESS!= LIS2DH12_WriteRegSingle(0x30, _buffer[regIndex++]))
	{
		return ERROR;
	}
	for(int i= 0x32; i<= 0x34; i++)
	{
		if(SUCCESS!= LIS2DH12_WriteRegSingle(i, _buffer[regIndex++]))
		{
			return ERROR;
		}
	}
	for(int i= 0x36; i<= 0x38; i++)
	{
		if(SUCCESS!= LIS2DH12_WriteRegSingle(i, _buffer[regIndex++]))
		{
			return ERROR;
		}
	}
	for(int i= 0x3A; i<= 0x3F; i++)
	{
		if(SUCCESS!= LIS2DH12_WriteRegSingle(i, _buffer[regIndex++]))
		{
			return ERROR;
		}
	}

	return SUCCESS;
}

ErrorStatus LIS2DH12_Registers_Read(uint8_t _buffer[])
{
	uint16_t regIndex= 0;
	for(int i=0; i<23; i++)
	{
		_buffer[i]= 0xFF;
	}

	/*we only interested on RW registers of LIS2DH12(see Register mapping)*/
	for(int i= 0x1E; i<= 0x26; i++)
	{
		if(SUCCESS!= LIS2DH12_ReadRegSingle(i, &_buffer[regIndex++]))
		{
			return ERROR;
		}
	}
	if(SUCCESS!= LIS2DH12_ReadRegSingle(0x2E, &_buffer[regIndex++]))
	{
		return ERROR;
	}
	if(SUCCESS!= LIS2DH12_ReadRegSingle(0x30, &_buffer[regIndex++]))
	{
		return ERROR;
	}
	for(int i= 0x32; i<= 0x34; i++)
	{
		if(SUCCESS!= LIS2DH12_ReadRegSingle(i, &_buffer[regIndex++]))
		{
			return ERROR;
		}
	}
	for(int i= 0x36; i<= 0x38; i++)
	{
		if(SUCCESS!= LIS2DH12_ReadRegSingle(i, &_buffer[regIndex++]))
		{
			return ERROR;
		}
	}
	for(int i= 0x3A; i<= 0x3F; i++)
	{
		if(SUCCESS!= LIS2DH12_ReadRegSingle(i, &_buffer[regIndex++]))
		{
			return ERROR;
		}
	}

	return SUCCESS;
}

ErrorStatus LIS2DH12_EnableTempSensor(bool _enable)
{
	uint8_t _en1En0;
	uint8_t _ctrl_reg4;

	LIS2DH12_ReadRegSingle(0x23, &_ctrl_reg4);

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
	LIS2DH12_WriteRegSingle(0x1F, _en1En0);
	LIS2DH12_WriteRegSingle(0x23, _ctrl_reg4);

	return SUCCESS;
}

int8_t LIS2DH12_ReadTempSensor(void)
{
	//uint8_t _statusRegAux;
	int8_t _outTempH;

	//LIS2DH12_ReadRegSingle(0x07, &_statusRegAux);
	LIS2DH12_ReadRegSingle(0x0D, (uint8_t*)(&_outTempH));

	return _outTempH;
}

bool LIS2DH12_KeepAwake(void)
{
	return false;
}
