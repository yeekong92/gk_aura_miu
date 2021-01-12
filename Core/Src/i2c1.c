/*
 * i2c.c
 *
 *  Created on: 16 Oct 2020
 *      Author: muhammad.ahmad@georgekent.net
 */

#include "i2c1.h"

I2C_HandleTypeDef eHi2c1;
//DMA_HandleTypeDef hdma_i2c1_tx;
//DMA_HandleTypeDef hdma_i2c1_rx;

HAL_StatusTypeDef I2C1_Init(void)
{
	if(HAL_I2C_STATE_RESET== HAL_I2C_GetState(&eHi2c1))//peripheral not yet initialized
	{
		eHi2c1.Instance= I2C1;
		eHi2c1.Init.Timing= 0x00000708;/* 0x00000708 for 100K */
		//eHi2c1.Init.Timing= 0x00000000;/*0x00000000 for fastmodeplus*/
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

		//HAL_I2CEx_EnableFastModePlus(I2C_FASTMODEPLUS_I2C1);/*for fastmodeplus*/
	}

	return HAL_OK;
}

HAL_StatusTypeDef I2C1_DeInit( void )
{
	return HAL_I2C_DeInit(&eHi2c1);
}

HAL_StatusTypeDef I2C1_MemWrite(uint16_t _devAddr, uint16_t _memAddress, uint16_t _memAddSize, uint8_t *_pData, uint16_t _size, uint32_t _timeout)
{
	return HAL_I2C_Mem_Write(&eHi2c1, _devAddr, _memAddress, _memAddSize, (uint8_t *)_pData, _size, _timeout);
}

HAL_StatusTypeDef I2C1_MemRead(uint16_t _devAddr, uint16_t _memAddress, uint16_t _memAddSize, uint8_t *_pData, uint16_t _size, uint32_t _timeout)
{
	return HAL_I2C_Mem_Read(&eHi2c1, _devAddr, _memAddress, _memAddSize, _pData, _size, _timeout );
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

void HAL_I2C_MspInit(I2C_HandleTypeDef* i2cHandle)
{
  if(i2cHandle->Instance==I2C1)
  {
	  LL_GPIO_InitTypeDef GPIO_InitStruct = {0};

	  LL_AHB2_GRP1_EnableClock(LL_AHB2_GRP1_PERIPH_GPIOA);

	  GPIO_InitStruct.Pin= I2C1_SDA_Pin;
	  GPIO_InitStruct.Mode= LL_GPIO_MODE_ALTERNATE;
	  GPIO_InitStruct.Speed= LL_GPIO_SPEED_FREQ_VERY_HIGH;
	  GPIO_InitStruct.OutputType= LL_GPIO_OUTPUT_OPENDRAIN;
	  GPIO_InitStruct.Pull= LL_GPIO_PULL_UP;
	  GPIO_InitStruct.Alternate= LL_GPIO_AF_4;
	  LL_GPIO_Init(I2C1_SDA_GPIO_Port, &GPIO_InitStruct);

	  LL_AHB2_GRP1_EnableClock(LL_AHB2_GRP1_PERIPH_GPIOB);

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

//    /* I2C1 DMA Init */
//    /* I2C1_TX Init */
//    hdma_i2c1_tx.Instance = DMA1_Channel6;
//    hdma_i2c1_tx.Init.Request = DMA_REQUEST_6;
//    hdma_i2c1_tx.Init.Direction = DMA_MEMORY_TO_PERIPH;
//    hdma_i2c1_tx.Init.PeriphInc = DMA_PINC_DISABLE;
//    hdma_i2c1_tx.Init.MemInc = DMA_MINC_ENABLE;
//    hdma_i2c1_tx.Init.PeriphDataAlignment = DMA_PDATAALIGN_BYTE;
//    hdma_i2c1_tx.Init.MemDataAlignment = DMA_MDATAALIGN_BYTE;
//    hdma_i2c1_tx.Init.Mode = DMA_NORMAL;
//    hdma_i2c1_tx.Init.Priority = DMA_PRIORITY_LOW;
//    if (HAL_DMA_Init(&hdma_i2c1_tx) != HAL_OK)
//    {
//      _Error_Handler(__FILE__, __LINE__);
//    }
//
//    __HAL_LINKDMA(i2cHandle,hdmatx,hdma_i2c1_tx);
//
//    /* I2C1_RX Init */
//    hdma_i2c1_rx.Instance = DMA1_Channel3;
//    hdma_i2c1_rx.Init.Request = DMA_REQUEST_6;
//    hdma_i2c1_rx.Init.Direction = DMA_PERIPH_TO_MEMORY;
//    hdma_i2c1_rx.Init.PeriphInc = DMA_PINC_DISABLE;
//    hdma_i2c1_rx.Init.MemInc = DMA_MINC_ENABLE;
//    hdma_i2c1_rx.Init.PeriphDataAlignment = DMA_PDATAALIGN_BYTE;
//    hdma_i2c1_rx.Init.MemDataAlignment = DMA_MDATAALIGN_BYTE;
//    hdma_i2c1_rx.Init.Mode = DMA_NORMAL;
//    hdma_i2c1_rx.Init.Priority = DMA_PRIORITY_LOW;
//    if (HAL_DMA_Init(&hdma_i2c1_rx) != HAL_OK)
//    {
//      _Error_Handler(__FILE__, __LINE__);
//    }
//
//    __HAL_LINKDMA(i2cHandle,hdmarx,hdma_i2c1_rx);
  }
}

void HAL_I2C_MspDeInit(I2C_HandleTypeDef* i2cHandle)
{
  if(i2cHandle->Instance==I2C1)
  {
    __HAL_RCC_I2C1_CLK_DISABLE();
    //comment to save code size HAL_GPIO_DeInit(GPIOA, I2C_SCL_Pin|I2C_SDA_Pin);

//    HAL_DMA_DeInit(i2cHandle->hdmatx);
//    HAL_DMA_DeInit(i2cHandle->hdmarx);
  }
}


//void I2C_Init(void)
//{
//
//  LL_I2C_InitTypeDef I2C_InitStruct = {0};
//
//  LL_GPIO_InitTypeDef GPIO_InitStruct = {0};
//
//  LL_AHB2_GRP1_EnableClock(LL_AHB2_GRP1_PERIPH_GPIOA);
//  LL_AHB2_GRP1_EnableClock(LL_AHB2_GRP1_PERIPH_GPIOB);
//
//  GPIO_InitStruct.Pin= LL_GPIO_PIN_10;
//  GPIO_InitStruct.Mode= LL_GPIO_MODE_ALTERNATE;
//  GPIO_InitStruct.Speed= LL_GPIO_SPEED_FREQ_VERY_HIGH;
//  GPIO_InitStruct.OutputType= LL_GPIO_OUTPUT_OPENDRAIN;
//  GPIO_InitStruct.Pull= LL_GPIO_PULL_UP;
//  GPIO_InitStruct.Alternate= LL_GPIO_AF_4;
//  LL_GPIO_Init(GPIOA, &GPIO_InitStruct);
//
//  GPIO_InitStruct.Pin= LL_GPIO_PIN_8;
//  GPIO_InitStruct.Mode= LL_GPIO_MODE_ALTERNATE;
//  GPIO_InitStruct.Speed= LL_GPIO_SPEED_FREQ_VERY_HIGH;
//  GPIO_InitStruct.OutputType= LL_GPIO_OUTPUT_OPENDRAIN;
//  GPIO_InitStruct.Pull= LL_GPIO_PULL_UP;
//  GPIO_InitStruct.Alternate= LL_GPIO_AF_4;
//  LL_GPIO_Init(GPIOB, &GPIO_InitStruct);
//
//  LL_APB1_GRP1_EnableClock(LL_APB1_GRP1_PERIPH_I2C1);
//  LL_I2C_Disable(I2C1);
//
//  LL_I2C_EnableAutoEndMode(I2C1);
//  LL_I2C_DisableOwnAddress2(I2C1);
//  LL_I2C_DisableGeneralCall(I2C1);
//  LL_I2C_EnableClockStretching(I2C1);
//  I2C_InitStruct.PeripheralMode = LL_I2C_MODE_I2C;
//  I2C_InitStruct.Timing = 0x00000E14;
//  I2C_InitStruct.AnalogFilter = LL_I2C_ANALOGFILTER_ENABLE;
//  I2C_InitStruct.DigitalFilter = 0;
//  I2C_InitStruct.OwnAddress1 = 0;
//  I2C_InitStruct.TypeAcknowledge = LL_I2C_ACK;
//  I2C_InitStruct.OwnAddrSize = LL_I2C_OWNADDRESS1_7BIT;
//  LL_I2C_Init(I2C1, &I2C_InitStruct);
//  LL_I2C_SetOwnAddress2(I2C1, 0, LL_I2C_OWNADDRESS2_NOMASK);
//
//
//  /*Configure TX DMA*/
//  /* (1) Enable the clock of DMA1 */
//  LL_AHB1_GRP1_EnableClock(LL_AHB1_GRP1_PERIPH_DMA1);
//
//  /* (2) Configure NVIC for DMA1 */
//  NVIC_SetPriority(DMA1_Channel6_IRQn, 0);
//  NVIC_EnableIRQ(DMA1_Channel6_IRQn);
//
//  /* (3) Configure the DMA1 functional parameters */
//  LL_DMA_SetPeriphRequest(DMA1, LL_DMA_CHANNEL_6, LL_DMA_REQUEST_3);
//  LL_DMA_SetPeriphAddress(DMA1, LL_DMA_CHANNEL_6,  (uint32_t)LL_I2C_DMA_GetRegAddr(I2C1, LL_I2C_DMA_REG_DATA_TRANSMIT));
//  LL_DMA_ConfigTransfer(DMA1, LL_DMA_CHANNEL_6, LL_DMA_DIRECTION_MEMORY_TO_PERIPH | \
//		  	  	  	  	  	  	  	  	  	  	LL_DMA_PRIORITY_MEDIUM            | \
//                                                LL_DMA_MODE_NORMAL                | \
//                                                LL_DMA_PERIPH_NOINCREMENT         | \
//                                                LL_DMA_MEMORY_INCREMENT           | \
//                                                LL_DMA_PDATAALIGN_BYTE            | \
//                                                LL_DMA_MDATAALIGN_BYTE);
//
//  /* (4) Enable DMA1 interrupts complete/error */
//  LL_DMA_EnableIT_TC(DMA1, LL_DMA_CHANNEL_6);
//  LL_DMA_EnableIT_TE(DMA1, LL_DMA_CHANNEL_6);
//
//
//  /*Configure RX DMA*/
//  /* (2) Configure NVIC for DMA1 */
//  NVIC_SetPriority(DMA1_Channel7_IRQn, 0);
//  NVIC_EnableIRQ(DMA1_Channel7_IRQn);
//
//  /* (3) Configure the DMA1 functional parameters */
//  LL_DMA_SetPeriphRequest(DMA1, LL_DMA_CHANNEL_7, LL_DMA_REQUEST_3);
//  LL_DMA_SetPeriphAddress(DMA1, LL_DMA_CHANNEL_7,  (uint32_t)LL_I2C_DMA_GetRegAddr(I2C1, LL_I2C_DMA_REG_DATA_RECEIVE));
//  LL_DMA_ConfigTransfer(DMA1, LL_DMA_CHANNEL_7, LL_DMA_DIRECTION_PERIPH_TO_MEMORY | \
//		  	  	  	  	  	  	  	  	  	  	LL_DMA_PRIORITY_MEDIUM            | \
//                                                LL_DMA_MODE_NORMAL                | \
//												LL_DMA_PERIPH_NOINCREMENT         | \
//												LL_DMA_MEMORY_INCREMENT           | \
//                                                LL_DMA_PDATAALIGN_BYTE            | \
//                                                LL_DMA_MDATAALIGN_BYTE);
//
//  /* (4) Enable DMA1 interrupts complete/error */
//  LL_DMA_EnableIT_TC(DMA1, LL_DMA_CHANNEL_7);
//  LL_DMA_EnableIT_TE(DMA1, LL_DMA_CHANNEL_7);
//
//  LL_I2C_EnableDMAReq_TX(I2C1);
//  LL_I2C_EnableDMAReq_RX(I2C1);
//  LL_I2C_Enable(I2C1);
//}
