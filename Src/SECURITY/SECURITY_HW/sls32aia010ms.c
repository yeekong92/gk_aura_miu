/*
 * sls32aia010ms.c
 *
 *  Created on: 19 Jan 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#include "common.h"
#include "sls32aia010ms.h"
#include "i2c2.h"
#include "ioctrl.h"

static ErrorStatus SLS32AIA_Register_Write(uint8_t _reg, uint8_t *_pBuffer, uint16_t _size);
static ErrorStatus SLS32AIA_Register_Read(uint8_t _reg, uint8_t *_pBuffer, uint16_t _size);

__IO ITStatus SLS32AIA_Interrupt_ALRT= RESET;
void (*SLS32AIA_Callback_ALRT)(void)= NULL;

static ErrorStatus SLS32AIA_Register_Write(uint8_t _reg, uint8_t *_pBuffer, uint16_t _size)
{
	if(HAL_OK!= I2C2_MemWrite(SLS32AIA_CFG_I2C_ADDRESS, (uint16_t)_reg, I2C_MEMADD_SIZE_8BIT, _pBuffer, _size, SLS32AIA_CFG_I2C_TIMEOUT_MAX))
	{
		if(HAL_OK!= I2C2_MemWrite(SLS32AIA_CFG_I2C_ADDRESS, (uint16_t)_reg, I2C_MEMADD_SIZE_8BIT, _pBuffer, _size, SLS32AIA_CFG_I2C_TIMEOUT_MAX))
		{
			if(HAL_OK!= I2C2_MemWrite(SLS32AIA_CFG_I2C_ADDRESS, (uint16_t)_reg, I2C_MEMADD_SIZE_8BIT, _pBuffer, _size, SLS32AIA_CFG_I2C_TIMEOUT_MAX))
			{
				I2C2_DeInit();
				I2C2_Init();
				return ERROR;
			}
		}
	}

	return SUCCESS;
}

static ErrorStatus SLS32AIA_Register_Read(uint8_t _reg, uint8_t *_pBuffer, uint16_t _size)
{
	if(HAL_OK!= I2C2_MemRead(SLS32AIA_CFG_I2C_ADDRESS, (uint16_t)_reg, I2C_MEMADD_SIZE_8BIT, _pBuffer, _size, SLS32AIA_CFG_I2C_TIMEOUT_MAX))
	{
		if(HAL_OK!= I2C2_MemRead(SLS32AIA_CFG_I2C_ADDRESS, (uint16_t)_reg, I2C_MEMADD_SIZE_8BIT, _pBuffer, _size, SLS32AIA_CFG_I2C_TIMEOUT_MAX))
		{
			if(HAL_OK!= I2C2_MemRead(SLS32AIA_CFG_I2C_ADDRESS, (uint16_t)_reg, I2C_MEMADD_SIZE_8BIT, _pBuffer, _size, SLS32AIA_CFG_I2C_TIMEOUT_MAX))
			{
				I2C2_DeInit();
				I2C2_Init();
				return ERROR;
			}
		}
	}

	return SUCCESS;
}

ErrorStatus SLS32AIA_Register_WriteSingle(uint8_t _reg, uint16_t _value)
{
	return SLS32AIA_Register_Write(_reg, (uint8_t *)(&_value), 2);
}

ErrorStatus SLS32AIA_Register_ReadSingle(uint8_t _reg, uint16_t *_value)
{
	*_value= 0;
	return SLS32AIA_Register_Read(_reg, (uint8_t *)_value, 2);
}

void SLS32AIA_Callback_Set(void* _callback)
{
	SLS32AIA_Callback_ALRT= _callback;
}

void SLS32AIA_Reset(void)
{
	IOCTRL_SEReset_Enable( false);
	UTILI_usDelay( SLS32AIA_CFG_RST_LOW_TIME_US);
	IOCTRL_SEReset_Enable( true);
	UTILI_usDelay( SLS32AIA_CFG_STARTUP_TIME_US);
}

void SLS32AIA_Init(void)
{
	IOCTRL_SEOnOff_Init(false);
	IOCTRL_SEOnOff_Enable(true);
	IOCTRL_SEReset_Init(true);
	I2C2_Init();

	SLS32AIA_Reset();

	uint16_t _value= 0x0f;
	SLS32AIA_Register_ReadSingle(0x83, &_value);
}

void SLS32AIA_Task(void)
{

}

bool SLS32AIA_KeepAwake(void)
{
	return false;
}
