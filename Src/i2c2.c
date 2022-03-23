/*
 * i2c2.c
 *
 *  Created on: 19 Jan 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#include "common.h"
#include "i2c2.h"

I2C_HandleTypeDef eHi2c2;

HAL_StatusTypeDef I2C2_Init(void)
{
	if(HAL_I2C_STATE_RESET== HAL_I2C_GetState(&eHi2c2))//peripheral not yet initialized
	{
		LL_GPIO_InitTypeDef GPIO_InitStruct;

		SYS_EnablePortClock(I2C2_SDA_GPIO_Port);
		GPIO_InitStruct.Pin= I2C2_SDA_Pin;
		GPIO_InitStruct.Mode= LL_GPIO_MODE_ALTERNATE;
		GPIO_InitStruct.Speed= LL_GPIO_SPEED_FREQ_VERY_HIGH;
		GPIO_InitStruct.OutputType= LL_GPIO_OUTPUT_OPENDRAIN;
		GPIO_InitStruct.Pull= LL_GPIO_PULL_NO;
		GPIO_InitStruct.Alternate= LL_GPIO_AF_4;
		LL_GPIO_Init(I2C2_SDA_GPIO_Port, &GPIO_InitStruct);

		SYS_EnablePortClock(I2C2_SCL_GPIO_Port);
		GPIO_InitStruct.Pin= I2C2_SCL_Pin;
		GPIO_InitStruct.Mode= LL_GPIO_MODE_ALTERNATE;
		GPIO_InitStruct.Speed= LL_GPIO_SPEED_FREQ_VERY_HIGH;
		GPIO_InitStruct.OutputType= LL_GPIO_OUTPUT_OPENDRAIN;
		GPIO_InitStruct.Pull= LL_GPIO_PULL_NO;
		GPIO_InitStruct.Alternate= LL_GPIO_AF_4;
		LL_GPIO_Init(I2C2_SCL_GPIO_Port, &GPIO_InitStruct);


	    /* I2C2 clock enable */
	    __HAL_RCC_I2C2_CLK_ENABLE();
	    __HAL_RCC_I2C2_FORCE_RESET( );//TODO necessary? added cos of nucleo board
	    __HAL_RCC_I2C2_RELEASE_RESET( );//TODO necessary? added cos of nucleo board
		eHi2c2.Instance= I2C2;
		eHi2c2.Init.Timing= I2C2_CFG_TIMING;
		eHi2c2.Init.OwnAddress1= 0;
		eHi2c2.Init.AddressingMode= I2C_ADDRESSINGMODE_7BIT;
		eHi2c2.Init.DualAddressMode= I2C_DUALADDRESS_DISABLE;
		eHi2c2.Init.OwnAddress2= 0;
		eHi2c2.Init.OwnAddress2Masks= I2C_OA2_NOMASK;
		eHi2c2.Init.GeneralCallMode= I2C_GENERALCALL_DISABLE;
		eHi2c2.Init.NoStretchMode= I2C_NOSTRETCH_DISABLE;
		if(HAL_OK!= HAL_I2C_Init(&eHi2c2))
		{
			return HAL_ERROR;
		}

		if(HAL_OK!= HAL_I2CEx_ConfigAnalogFilter(&eHi2c2, I2C_ANALOGFILTER_ENABLE))//TODO necessary? added cos of CUBEMX
		{
			return HAL_ERROR;
		}

		if(HAL_OK!= HAL_I2CEx_ConfigDigitalFilter(&eHi2c2, 0))//TODO necessary? added cos of CUBEMX
		{
			return HAL_ERROR;
		}
	}

	return HAL_OK;
}

HAL_StatusTypeDef I2C2_DeInit( void )
{
	HAL_StatusTypeDef _status= HAL_I2C_DeInit(&eHi2c2);

    __HAL_RCC_I2C2_CLK_DISABLE();

    return _status;
}

HAL_StatusTypeDef I2C2_MemWrite(uint16_t _devAddr, uint16_t _memAddress, uint16_t _memAddSize, uint8_t *_pData, uint16_t _size, uint32_t _timeout)
{
	return HAL_I2C_Mem_Write(&eHi2c2, _devAddr, _memAddress, _memAddSize, (uint8_t *)_pData, _size, _timeout);
}

HAL_StatusTypeDef I2C2_MemRead(uint16_t _devAddr, uint16_t _memAddress, uint16_t _memAddSize, uint8_t *_pData, uint16_t _size, uint32_t _timeout)
{
	return HAL_I2C_Mem_Read(&eHi2c2, _devAddr, _memAddress, _memAddSize, _pData, _size, _timeout );
}

HAL_StatusTypeDef I2C2_Write(uint16_t _devAddr, uint8_t *_pData, uint16_t _size, uint32_t _timeout)
{
  return HAL_I2C_Master_Transmit(&eHi2c2, _devAddr, _pData, _size, _timeout);
}

HAL_StatusTypeDef I2C2_Read(uint16_t _devAddr, uint8_t *_pData, uint16_t _size, uint32_t _timeout)
{
  return HAL_I2C_Master_Receive(&eHi2c2, _devAddr, _pData, _size, _timeout);
}

bool I2C2_IsNacked( void )
{
	return (HAL_I2C_ERROR_AF== eHi2c2.ErrorCode)? true: false;
}

HAL_StatusTypeDef I2C2_IsDeviceReady( const uint8_t _devAddr, const uint32_t _trials, const uint16_t _timeout)
{
  return  HAL_I2C_IsDeviceReady(&eHi2c2, _devAddr, _trials, _timeout );
}
