/*
 * lis2dh12.c
 *
 *  Created on: 18 Jan 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#include "common.h"
#include "lis2dh12.h"
#include "i2c1.h"

static ErrorStatus LIS2DH12_Register_Write(uint8_t _reg, uint8_t *_pBuffer, uint16_t _size);
static ErrorStatus LIS2DH12_Register_Read(uint8_t _reg, uint8_t *_pBuffer, uint16_t _size);

__IO ITStatus LIS2DH12_Interrupt_INT1= RESET;
__IO ITStatus LIS2DH12_Interrupt_INT2= RESET;
void (*LIS2DH12_Callback_INT1)(void)= NULL;
void (*LIS2DH12_Callback_INT2)(void)= NULL;

static ErrorStatus LIS2DH12_Register_Write(uint8_t _reg, uint8_t *_pBuffer, uint16_t _size)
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

static ErrorStatus LIS2DH12_Register_Read(uint8_t _reg, uint8_t *_pBuffer, uint16_t _size)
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

ErrorStatus LIS2DH12_Register_WriteSingle(uint8_t _reg, uint8_t _value)
{
	return LIS2DH12_Register_Write(_reg, &_value, 1);
}

ErrorStatus LIS2DH12_Register_ReadSingle(uint8_t _reg, uint8_t *_value)
{
	*_value= 0;
	return LIS2DH12_Register_Read(_reg, _value, 1);
}

ErrorStatus LIS2DH12_Register_WriteAll(uint8_t _buffer[])
{
	uint16_t regIndex= 0;

	/*we only interested on RW registers of LIS2DH12(see Register mapping)*/
	for(int i= 0x1E; i<= 0x26; i++)
	{
		if(SUCCESS!= LIS2DH12_Register_WriteSingle(i, _buffer[regIndex++]))
		{
			return ERROR;
		}
	}
	if(SUCCESS!= LIS2DH12_Register_WriteSingle(0x2E, _buffer[regIndex++]))
	{
		return ERROR;
	}
	if(SUCCESS!= LIS2DH12_Register_WriteSingle(0x30, _buffer[regIndex++]))
	{
		return ERROR;
	}
	for(int i= 0x32; i<= 0x34; i++)
	{
		if(SUCCESS!= LIS2DH12_Register_WriteSingle(i, _buffer[regIndex++]))
		{
			return ERROR;
		}
	}
	for(int i= 0x36; i<= 0x38; i++)
	{
		if(SUCCESS!= LIS2DH12_Register_WriteSingle(i, _buffer[regIndex++]))
		{
			return ERROR;
		}
	}
	for(int i= 0x3A; i<= 0x3F; i++)
	{
		if(SUCCESS!= LIS2DH12_Register_WriteSingle(i, _buffer[regIndex++]))
		{
			return ERROR;
		}
	}

	return SUCCESS;
}

ErrorStatus LIS2DH12_Register_ReadAll(uint8_t _buffer[])
{
	uint16_t regIndex= 0;
	for(int i=0; i<23; i++)
	{
		_buffer[i]= 0xFF;
	}

	/*we only interested on RW registers of LIS2DH12(see Register mapping)*/
	for(int i= 0x1E; i<= 0x26; i++)
	{
		if(SUCCESS!= LIS2DH12_Register_ReadSingle(i, &_buffer[regIndex++]))
		{
			return ERROR;
		}
	}
	if(SUCCESS!= LIS2DH12_Register_ReadSingle(0x2E, &_buffer[regIndex++]))
	{
		return ERROR;
	}
	if(SUCCESS!= LIS2DH12_Register_ReadSingle(0x30, &_buffer[regIndex++]))
	{
		return ERROR;
	}
	for(int i= 0x32; i<= 0x34; i++)
	{
		if(SUCCESS!= LIS2DH12_Register_ReadSingle(i, &_buffer[regIndex++]))
		{
			return ERROR;
		}
	}
	for(int i= 0x36; i<= 0x38; i++)
	{
		if(SUCCESS!= LIS2DH12_Register_ReadSingle(i, &_buffer[regIndex++]))
		{
			return ERROR;
		}
	}
	for(int i= 0x3A; i<= 0x3F; i++)
	{
		if(SUCCESS!= LIS2DH12_Register_ReadSingle(i, &_buffer[regIndex++]))
		{
			return ERROR;
		}
	}

	return SUCCESS;
}

ErrorStatus LIS2DH12_Register_WriteDefault(void)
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

		if(SUCCESS!= LIS2DH12_Register_WriteSingle(i, _val))
		{
			return ERROR;
		}
	}
	if(SUCCESS!= LIS2DH12_Register_WriteSingle(0x2E, 0x00))
	{
		return ERROR;
	}
	if(SUCCESS!= LIS2DH12_Register_WriteSingle(0x30, 0x00))
	{
		return ERROR;
	}
	for(int i= 0x32; i<= 0x34; i++)
	{
		if(SUCCESS!= LIS2DH12_Register_WriteSingle(i, 0x00))
		{
			return ERROR;
		}
	}
	for(int i= 0x36; i<= 0x38; i++)
	{
		if(SUCCESS!= LIS2DH12_Register_WriteSingle(i, 0x00))
		{
			return ERROR;
		}
	}
	for(int i= 0x3A; i<= 0x3F; i++)
	{
		if(SUCCESS!= LIS2DH12_Register_WriteSingle(i, 0x00))
		{
			return ERROR;
		}
	}

	return SUCCESS;
}

void LIS2DH12_Callback_SetINT1(void* _callback)
{
	LIS2DH12_Callback_INT1= _callback;
}

void LIS2DH12_Callback_SetINT2(void* _callback)
{
	LIS2DH12_Callback_INT2= _callback;
}

void LIS2DH12_INT1_Clear(void)
{
	uint8_t _regValue= 0;
	LIS2DH12_Register_ReadSingle(0x31, &_regValue);/*read to clear if latch is enabled(reg 0x24)*/
	LIS2DH12_Interrupt_INT1= RESET;
}

void LIS2DH12_INT2_Clear(void)
{
	uint8_t _regValue= 0;
	LIS2DH12_Register_ReadSingle(0x35, &_regValue);/*read to clear if latch is enabled(reg 0x24)*/
	LIS2DH12_Interrupt_INT2= RESET;
}

void LIS2DH12_Init(void)
{
	static bool isInitialized= false;

	if(true== isInitialized)
	{
		return;
	}

	isInitialized= true;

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
	EXTI_InitStruct.Trigger= LL_EXTI_TRIGGER_RISING;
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
	EXTI_InitStruct.Trigger= LL_EXTI_TRIGGER_RISING;
	LL_EXTI_Init(&EXTI_InitStruct);

	NVIC_SetPriority(MEMS_INT2_EXTI_IRQn, MGT_CFG_SENSOR_PRIORITY);
	NVIC_EnableIRQ(MEMS_INT2_EXTI_IRQn);
}

void LIS2DH12_Task(void)
{
	if(SET== LIS2DH12_Interrupt_INT1)
	{
		LIS2DH12_Interrupt_INT1= RESET;

		if(NULL!= LIS2DH12_Callback_INT1)
		{
			LIS2DH12_Callback_INT1();
		}
	}

	if(SET== LIS2DH12_Interrupt_INT2)
	{
		LIS2DH12_Interrupt_INT2= RESET;

		if(NULL!= LIS2DH12_Callback_INT2)
		{
			LIS2DH12_Callback_INT2();
		}
	}
}

uint8_t LIS2DH12_TaskState(void)
{
	return false;
}
