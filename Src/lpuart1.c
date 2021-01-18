/*
 * lpuart1.c
 *
 *  Created on: 23 Dec 2020
 *      Author: muhammad.ahamad@georgekent.net
 */

#include "common.h"
#include "lpuart1.h"

static void LPUART1_Start(uint32_t _baudrate);

__IO static bool bTxInProgress= false;
uint32_t ulLPUART1Baudrate= CFG_LPUART1_DFT_BAUDRATE;
uint32_t ulLPUART1ClockSource= LL_RCC_LPUART1_CLKSOURCE_LSE;


void LPUART1_Init(void)
{
	LL_GPIO_InitTypeDef GPIO_InitStruct;

	MGT_EnablePortClock(LPUART1_TX_GPIO_Port);
	GPIO_InitStruct.Pin = LPUART1_TX_Pin;
	GPIO_InitStruct.Mode = LL_GPIO_MODE_ALTERNATE;
	GPIO_InitStruct.OutputType = LL_GPIO_OUTPUT_PUSHPULL;
	GPIO_InitStruct.Pull = LL_GPIO_PULL_NO;
	GPIO_InitStruct.Speed = LL_GPIO_SPEED_FREQ_VERY_HIGH;
	GPIO_InitStruct.Alternate = LL_GPIO_AF_8;
	LL_GPIO_Init(LPUART1_TX_GPIO_Port, &GPIO_InitStruct);

	MGT_EnablePortClock(LPUART1_RX_GPIO_Port);
	GPIO_InitStruct.Pin = LPUART1_RX_Pin;
	GPIO_InitStruct.Mode = LL_GPIO_MODE_ALTERNATE;
	GPIO_InitStruct.OutputType = LL_GPIO_OUTPUT_OPENDRAIN;
	GPIO_InitStruct.Pull = LL_GPIO_PULL_NO;
	GPIO_InitStruct.Speed = LL_GPIO_SPEED_FREQ_VERY_HIGH;
	GPIO_InitStruct.Alternate = LL_GPIO_AF_8;
	LL_GPIO_Init(LPUART1_RX_GPIO_Port, &GPIO_InitStruct);

	/*
	DMA
	*/
	LL_AHB1_GRP1_EnableClock(LL_AHB1_GRP1_PERIPH_DMA2);

    NVIC_SetPriority(DMA2_Channel6_IRQn, MGT_CFG_NBIOT_PRIORITY);
    NVIC_EnableIRQ(DMA2_Channel6_IRQn);

	/* LPUART1_TX DMA Init */
	LL_DMA_SetPeriphRequest(DMA2, LL_DMA_CHANNEL_6, LL_DMA_REQUEST_4);
    LL_DMA_SetPeriphAddress(DMA2, LL_DMA_CHANNEL_6, (uint32_t)&LPUART1->TDR);
	LL_DMA_ConfigTransfer(DMA2, LL_DMA_CHANNEL_6, 	LL_DMA_DIRECTION_MEMORY_TO_PERIPH/*Direction*/ |
													LL_DMA_MODE_NORMAL/*Mode*/                   |
													LL_DMA_PERIPH_NOINCREMENT/*PeriphOrM2MSrcIncMode*/  |
													LL_DMA_MEMORY_INCREMENT/*MemoryOrM2MDstIncMode*/  |
													LL_DMA_PDATAALIGN_BYTE/*PeriphOrM2MSrcDataSize*/ |
													LL_DMA_MDATAALIGN_BYTE/*MemoryOrM2MDstDataSize*/ |
													LL_DMA_PRIORITY_LOW/*DMA_InitStruct->Priority*/);
	LL_DMA_EnableIT_TC(DMA2, LL_DMA_CHANNEL_6);

	LPUART1_Start(CFG_LPUART1_DFT_BAUDRATE);
}

static void LPUART1_Start(uint32_t _baudrate)
{
	LL_LPUART_InitTypeDef LPUART_InitStruct;

	LL_APB1_GRP2_EnableClock(LL_APB1_GRP2_PERIPH_LPUART1);
	ulLPUART1Baudrate= _baudrate;
	if(9600== _baudrate)
	{
		ulLPUART1ClockSource= LL_RCC_LPUART1_CLKSOURCE_LSE;
	}
	else
	{
		ulLPUART1ClockSource= LL_RCC_LPUART1_CLKSOURCE_PCLK1;
	}
	LL_RCC_SetLPUARTClockSource(ulLPUART1ClockSource);

    NVIC_SetPriority(LPUART1_IRQn, MGT_CFG_NBIOT_PRIORITY);
    NVIC_EnableIRQ(LPUART1_IRQn);

	LPUART_InitStruct.BaudRate = _baudrate;
	LPUART_InitStruct.DataWidth = LL_LPUART_DATAWIDTH_8B;
	LPUART_InitStruct.StopBits = LL_LPUART_STOPBITS_1;
	LPUART_InitStruct.Parity = LL_LPUART_PARITY_NONE;
	LPUART_InitStruct.TransferDirection = LL_LPUART_DIRECTION_TX_RX;
	LPUART_InitStruct.HardwareFlowControl = LL_LPUART_HWCONTROL_NONE;
	LL_LPUART_DeInit(LPUART1);
	LL_LPUART_Init(LPUART1, &LPUART_InitStruct);

	LL_LPUART_EnableDMAReq_TX(LPUART1);/*send using dma*/
	LL_LPUART_EnableIT_RXNE(LPUART1);/*receive using isr*/
	LL_LPUART_Enable(LPUART1);

    LL_LPUART_SetWKUPType(LPUART1, LL_LPUART_WAKEUP_ON_RXNE);/*wakeup on receive complete byte*/
    while(0== LL_LPUART_IsActiveFlag_REACK(LPUART1))/* wait receive enable acknowledge, to make sure receiver is ready before entering stop mode*/
    {

    }

	if(LL_RCC_LPUART1_CLKSOURCE_LSE== ulLPUART1ClockSource)
	{
	    SET_BIT(LPUART1->CR3, USART_CR3_UCESM);/*enable clock in stop mode to be able to use lpuart to wake up from stop mode. refer datasheet*/
	}
    LL_LPUART_EnableInStopMode(LPUART1);/*enable lpuart in stop mode to be able to wake up cpu*/
}

void LPUART1_ReInit(uint32_t _baudrate)
{
	LL_DMA_ClearFlag_TC6(DMA2);
	LL_DMA_DisableChannel(DMA2, LL_DMA_CHANNEL_6);
	LPUART1_Start(_baudrate);
}

uint32_t LPUART1_GetBaudrate(void)
{
	return ulLPUART1Baudrate;
}

uint32_t LPUART1_GetAccurateBaudrate(void)
{
	return LL_LPUART_GetBaudRate(LPUART1, LL_RCC_GetLPUARTClockFreq(ulLPUART1ClockSource));
}

void LPUART1_SetPinoutsOpenDrain(bool _set)
{
	LL_GPIO_InitTypeDef GPIO_InitStruct;

	if(true== _set)
	{
		GPIO_InitStruct.Pin= LPUART1_TX_Pin;
		GPIO_InitStruct.Mode= LL_GPIO_MODE_ALTERNATE;
		GPIO_InitStruct.OutputType= LL_GPIO_OUTPUT_OPENDRAIN;
		GPIO_InitStruct.Pull= LL_GPIO_PULL_NO;
		GPIO_InitStruct.Speed= LL_GPIO_SPEED_FREQ_LOW;
		GPIO_InitStruct.Alternate= LL_GPIO_AF_8;
		LL_GPIO_Init(LPUART1_TX_GPIO_Port, &GPIO_InitStruct);

		GPIO_InitStruct.Pin = LPUART1_RX_Pin;
		LL_GPIO_Init(LPUART1_RX_GPIO_Port, &GPIO_InitStruct);
	}
	else
	{
		GPIO_InitStruct.Pin = LPUART1_TX_Pin;
		GPIO_InitStruct.Mode = LL_GPIO_MODE_ALTERNATE;
		GPIO_InitStruct.OutputType = LL_GPIO_OUTPUT_PUSHPULL;
		GPIO_InitStruct.Pull = LL_GPIO_PULL_NO;
		GPIO_InitStruct.Speed = LL_GPIO_SPEED_FREQ_VERY_HIGH;
		GPIO_InitStruct.Alternate = LL_GPIO_AF_8;
		LL_GPIO_Init(LPUART1_TX_GPIO_Port, &GPIO_InitStruct);

		GPIO_InitStruct.Pin = LPUART1_RX_Pin;
		GPIO_InitStruct.Mode = LL_GPIO_MODE_ALTERNATE;
		GPIO_InitStruct.OutputType = LL_GPIO_OUTPUT_OPENDRAIN;
		GPIO_InitStruct.Pull = LL_GPIO_PULL_NO;
		GPIO_InitStruct.Speed = LL_GPIO_SPEED_FREQ_VERY_HIGH;
		GPIO_InitStruct.Alternate = LL_GPIO_AF_8;
		LL_GPIO_Init(LPUART1_RX_GPIO_Port, &GPIO_InitStruct);
	}
}

ErrorStatus LPUART1_Transmit(__IO char* _string)
{
	if(false== LPUART1_IsTransmitInProgress())
	{
		uint16_t _len= strlen((char *)_string);
		bTxInProgress= true;

		for(int i= 0; i< _len; i++)
		{
			DBG_PrintByte( _string[i]);
		}

		LL_DMA_SetMemoryAddress(DMA2, LL_DMA_CHANNEL_6, (uint32_t )_string);
		LL_DMA_SetDataLength(DMA2, LL_DMA_CHANNEL_6, _len);
		LL_DMA_EnableChannel(DMA2, LL_DMA_CHANNEL_6);

		return SUCCESS;
	}

	return ERROR;
}

void LPUART1_TransmitCpltCallback(void)
{
	if(true== bTxInProgress)
	{
		bTxInProgress= false;
	}
	LL_DMA_DisableChannel(DMA2, LL_DMA_CHANNEL_6);
}

bool LPUART1_IsTransmitInProgress(void)
{
	return ((false== LL_LPUART_IsActiveFlag_TC(LPUART1))|| bTxInProgress);/*just because dma complete, doesnt mean uart tx is complete.*/
}

__WEAK void LPUART1_ReceiveCallback(uint8_t _data8)
{
}

void LPUART1_RequestReceiveDataFlush(void)
{
	LL_LPUART_RequestRxDataFlush(LPUART1);
}
