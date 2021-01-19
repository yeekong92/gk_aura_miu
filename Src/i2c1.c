/*
 * i2c.c
 *
 *  Created on: 16 Oct 2020
 *      Author: muhammad.ahmad@georgekent.net
 */

#include "common.h"
#include "i2c1.h"

I2C_HandleTypeDef eHi2c1;

HAL_StatusTypeDef I2C1_Init(void)
{
	if(HAL_I2C_STATE_RESET== HAL_I2C_GetState(&eHi2c1))//peripheral not yet initialized
	{
		  LL_GPIO_InitTypeDef GPIO_InitStruct = {0};

		  MGT_EnablePortClock(I2C1_SDA_GPIO_Port);
		  GPIO_InitStruct.Pin= I2C1_SDA_Pin;
		  GPIO_InitStruct.Mode= LL_GPIO_MODE_ALTERNATE;
		  GPIO_InitStruct.Speed= LL_GPIO_SPEED_FREQ_VERY_HIGH;
		  GPIO_InitStruct.OutputType= LL_GPIO_OUTPUT_OPENDRAIN;
		  GPIO_InitStruct.Pull= LL_GPIO_PULL_UP;
		  GPIO_InitStruct.Alternate= LL_GPIO_AF_4;
		  LL_GPIO_Init(I2C1_SDA_GPIO_Port, &GPIO_InitStruct);

		  MGT_EnablePortClock(I2C1_SCL_GPIO_Port);
		  GPIO_InitStruct.Pin= I2C1_SCL_Pin;
		  GPIO_InitStruct.Mode= LL_GPIO_MODE_ALTERNATE;
		  GPIO_InitStruct.Speed= LL_GPIO_SPEED_FREQ_VERY_HIGH;
		  GPIO_InitStruct.OutputType= LL_GPIO_OUTPUT_OPENDRAIN;
		  GPIO_InitStruct.Pull= LL_GPIO_PULL_UP;
		  GPIO_InitStruct.Alternate= LL_GPIO_AF_4;
		  LL_GPIO_Init(I2C1_SCL_GPIO_Port, &GPIO_InitStruct);

	    /* I2C1 clock enable */
	    __HAL_RCC_I2C1_CLK_ENABLE();
	    __HAL_RCC_I2C1_FORCE_RESET( );//TODO necessary? added cos of nucleo board
	    __HAL_RCC_I2C1_RELEASE_RESET( );//TODO necessary? added cos of nucleo board
		eHi2c1.Instance= I2C1;
		eHi2c1.Init.Timing= I2C1_CFG_TIMING;
		eHi2c1.Init.OwnAddress1= 0;
		eHi2c1.Init.AddressingMode= I2C_ADDRESSINGMODE_7BIT;
		eHi2c1.Init.DualAddressMode= I2C_DUALADDRESS_DISABLE;
		eHi2c1.Init.OwnAddress2= 0;
		eHi2c1.Init.OwnAddress2Masks= I2C_OA2_NOMASK;
		eHi2c1.Init.GeneralCallMode= I2C_GENERALCALL_DISABLE;
		eHi2c1.Init.NoStretchMode= I2C_NOSTRETCH_DISABLE;
		if(HAL_OK!= HAL_I2C_Init(&eHi2c1))
		{
			return HAL_ERROR;
		}

		if(HAL_OK!= HAL_I2CEx_ConfigAnalogFilter(&eHi2c1, I2C_ANALOGFILTER_ENABLE))//TODO necessary? added cos of CUBEMX
		{
			return HAL_ERROR;
		}

		if(HAL_OK!= HAL_I2CEx_ConfigDigitalFilter(&eHi2c1, 0))//TODO necessary? added cos of CUBEMX
		{
			return HAL_ERROR;
		}
	}

	return HAL_OK;
}

HAL_StatusTypeDef I2C1_DeInit( void )
{
	HAL_StatusTypeDef _status= HAL_I2C_DeInit(&eHi2c1);

    __HAL_RCC_I2C1_CLK_DISABLE();

	return _status;
}

HAL_StatusTypeDef I2C1_MemWrite(uint16_t _devAddr, uint16_t _memAddress, uint16_t _memAddSize, uint8_t *_pData, uint16_t _size, uint32_t _timeout)
{
	return HAL_I2C_Mem_Write(&eHi2c1, _devAddr, _memAddress, _memAddSize, (uint8_t *)_pData, _size, _timeout);
}

HAL_StatusTypeDef I2C1_MemRead(uint16_t _devAddr, uint16_t _memAddress, uint16_t _memAddSize, uint8_t *_pData, uint16_t _size, uint32_t _timeout)
{
	return HAL_I2C_Mem_Read(&eHi2c1, _devAddr, _memAddress, _memAddSize, _pData, _size, _timeout );
}

HAL_StatusTypeDef I2C1_Write(uint16_t _devAddr, uint8_t *_pData, uint16_t _size, uint32_t _timeout)
{
  return HAL_I2C_Master_Transmit(&eHi2c1, _devAddr, _pData, _size, _timeout);
}

HAL_StatusTypeDef I2C1_Read(uint16_t _devAddr, uint8_t *_pData, uint16_t _size, uint32_t _timeout)
{
  return HAL_I2C_Master_Receive(&eHi2c1, _devAddr, _pData, _size, _timeout);
}

bool I2C1_IsNacked( void )
{
	return (HAL_I2C_ERROR_AF== eHi2c1.ErrorCode)? true: false;
}

HAL_StatusTypeDef I2C1_IsDeviceReady( const uint8_t _devAddr, const uint32_t _trials, const uint16_t _timeout)
{
  return  HAL_I2C_IsDeviceReady(&eHi2c1, _devAddr, _trials, _timeout );
}
