/*
 * spi1.c
 *
 *  Created on: 16 Oct 2020
 *      Author: muhammad.ahmad@georgekent.net
 */

#include "common.h"
#include "spi1.h"
#include "utili.h"

static void SPI1_Transaction(void);

SPI1_Transaction_t 	eNoSpiTrx= {
										.txBuffer= NULL,
										.rxBuffer= NULL,
										.bufferLen= 0,
										.transactionInProgress= false,
										.transactionCompleted= false,
										.CSPin= NULL,
										.TransactionCompletedCb= NULL,
									};
SPI1_Transaction_t 	*eSpiTrxQueue[SPI1_CFG_MAX_TRX_QUEUE];
SPI1_Transaction_t 	*eCurrentSpiTrx= &eNoSpiTrx;
uint8_t 				ucSpiTrxQueueDepth= 0;
uint8_t 				ucSpiTrxDequeueIndex= 0;

uint8_t SPI1_QueueDepth(void)
{
	return ucSpiTrxQueueDepth;
}

ErrorStatus SPI1_Enqueue(SPI1_Transaction_t *_trx)
{
	if(SPI1_CFG_MAX_TRX_QUEUE!= ucSpiTrxQueueDepth)
	{
		_trx->transactionInProgress= false;
		_trx->transactionCompleted= false;
		eSpiTrxQueue[(ucSpiTrxDequeueIndex+ ucSpiTrxQueueDepth)% SPI1_CFG_MAX_TRX_QUEUE]= _trx;
		ucSpiTrxQueueDepth++;

		if(false== eCurrentSpiTrx->transactionInProgress)/*can start immediately since we use DMA peripheral*/
		{
			eCurrentSpiTrx= SPI1_Dequeue();
			SPI1_Transaction();
		}
		return SUCCESS;
	}

	return ERROR;
}

SPI1_Transaction_t *SPI1_Dequeue(void)
{
	SPI1_Transaction_t *_trx= NULL;
	if(0!= ucSpiTrxQueueDepth)
	{
		_trx= eSpiTrxQueue[ucSpiTrxDequeueIndex];
		ucSpiTrxQueueDepth--;
		ucSpiTrxDequeueIndex= (ucSpiTrxDequeueIndex+ 1)% SPI1_CFG_MAX_TRX_QUEUE;
	}
	return _trx;
}

static void SPI1_Transaction(void)
{
	LL_DMA_DisableChannel(DMA1, LL_DMA_CHANNEL_2);
	LL_DMA_DisableChannel(DMA1, LL_DMA_CHANNEL_3);

	if(NULL!= eCurrentSpiTrx->CSPin)
	{
		eCurrentSpiTrx->CSPin(0);
		UTILI_usDelay(200 +200);/*at least 2us bt CS low and SCLK high for spirit1 module*//*TODO: scrutinize this. even for eeprom*/
	}
	eCurrentSpiTrx->transactionCompleted= false;
	eCurrentSpiTrx->transactionInProgress= true;
	LL_DMA_SetMemoryAddress(DMA1, LL_DMA_CHANNEL_3, (uint32_t )(eCurrentSpiTrx->txBuffer));
	LL_DMA_SetDataLength(DMA1, LL_DMA_CHANNEL_3, eCurrentSpiTrx->bufferLen);
	LL_DMA_SetMemoryAddress(DMA1, LL_DMA_CHANNEL_2, (uint32_t )(eCurrentSpiTrx->rxBuffer));
	LL_DMA_SetDataLength(DMA1, LL_DMA_CHANNEL_2, eCurrentSpiTrx->bufferLen);
	LL_DMA_EnableChannel(DMA1, LL_DMA_CHANNEL_2);/*enable Rx first to avoid missing Rx data when Tx*/
	LL_DMA_EnableChannel(DMA1, LL_DMA_CHANNEL_3);
}

void SPI1_TransactionCpltCallback(void)
{
	LL_DMA_DisableChannel(DMA1, LL_DMA_CHANNEL_2);
	LL_DMA_DisableChannel(DMA1, LL_DMA_CHANNEL_3);

	if(NULL!= eCurrentSpiTrx->CSPin)
	{
		eCurrentSpiTrx->CSPin(1);
	}
	eCurrentSpiTrx->transactionCompleted= true;
	eCurrentSpiTrx->transactionInProgress= false;
	if(NULL!= eCurrentSpiTrx->TransactionCompletedCb)
	{
		eCurrentSpiTrx->TransactionCompletedCb();
	}

	if(0!= SPI1_QueueDepth())
	{
		eCurrentSpiTrx= SPI1_Dequeue();
		SPI1_Transaction();
	}
	else
	{
		eCurrentSpiTrx= &eNoSpiTrx;
	}
}

void SPI1_Init(void)
{
	static bool isInitialized= false;

	if(true== isInitialized)
	{
		return;
	}

	LL_SPI_InitTypeDef SPI_InitStruct= {0};
	LL_GPIO_InitTypeDef GPIO_InitStruct= {0};

	SYS_EnablePortClock(SPI1_MISO_GPIO_Port);
	GPIO_InitStruct.Pin= SPI1_MISO_Pin;
	GPIO_InitStruct.Mode= 		LL_GPIO_MODE_ALTERNATE;
	GPIO_InitStruct.Speed= 		LL_GPIO_SPEED_FREQ_HIGH;
	GPIO_InitStruct.OutputType= LL_GPIO_OUTPUT_OPENDRAIN;
	GPIO_InitStruct.Pull= 		LL_GPIO_PULL_DOWN;
	GPIO_InitStruct.Alternate= 	LL_GPIO_AF_5;
	LL_GPIO_Init(SPI1_MISO_GPIO_Port, &GPIO_InitStruct);

	SYS_EnablePortClock(SPI1_MOSI_GPIO_Port);
	GPIO_InitStruct.Pin= SPI1_MOSI_Pin;
	GPIO_InitStruct.Mode= 		LL_GPIO_MODE_ALTERNATE;
	GPIO_InitStruct.Speed= 		LL_GPIO_SPEED_FREQ_HIGH;
	GPIO_InitStruct.OutputType= LL_GPIO_OUTPUT_PUSHPULL;
	GPIO_InitStruct.Pull= 		LL_GPIO_PULL_NO;
	GPIO_InitStruct.Alternate= 	LL_GPIO_AF_5;
	LL_GPIO_Init(SPI1_MOSI_GPIO_Port, &GPIO_InitStruct);

	SYS_EnablePortClock(SPI1_SCK_GPIO_Port);
	GPIO_InitStruct.Pin= SPI1_SCK_Pin;
	GPIO_InitStruct.Mode= 		LL_GPIO_MODE_ALTERNATE;
	GPIO_InitStruct.Speed= 		LL_GPIO_SPEED_FREQ_HIGH;
	GPIO_InitStruct.OutputType= LL_GPIO_OUTPUT_PUSHPULL;
	GPIO_InitStruct.Pull= 		LL_GPIO_PULL_NO;
	GPIO_InitStruct.Alternate= 	LL_GPIO_AF_5;
	LL_GPIO_Init(SPI1_SCK_GPIO_Port, &GPIO_InitStruct);

	/*
	DMA
	*/
	LL_AHB1_GRP1_EnableClock(LL_AHB1_GRP1_PERIPH_DMA1);

	NVIC_SetPriority(DMA1_Channel2_IRQn, 1);
	NVIC_EnableIRQ(DMA1_Channel2_IRQn);

	/* SPI1_TX DMA Init */
	LL_DMA_SetPeriphRequest(DMA1, LL_DMA_CHANNEL_3, LL_DMA_REQUEST_1);/*DMA channel 3 remapped to SPI1_TX*/
    LL_DMA_SetPeriphAddress(DMA1, LL_DMA_CHANNEL_3, (uint32_t)&SPI1->DR);
	LL_DMA_ConfigTransfer(DMA1, LL_DMA_CHANNEL_3, 	LL_DMA_DIRECTION_MEMORY_TO_PERIPH/*Direction*/ |
													LL_DMA_MODE_NORMAL/*Mode*/                   |
													LL_DMA_PERIPH_NOINCREMENT/*PeriphOrM2MSrcIncMode*/  |
													LL_DMA_MEMORY_INCREMENT/*MemoryOrM2MDstIncMode*/  |
													LL_DMA_PDATAALIGN_BYTE/*PeriphOrM2MSrcDataSize*/ |
													LL_DMA_MDATAALIGN_BYTE/*MemoryOrM2MDstDataSize*/ |
													LL_DMA_PRIORITY_LOW/*DMA_InitStruct->Priority*/);

	/* SPI1_RX DMA Init */
	LL_DMA_SetPeriphRequest(DMA1, LL_DMA_CHANNEL_2, LL_DMA_REQUEST_1);/*DMA channel 2 remapped to SPI1_RX*/
    LL_DMA_SetPeriphAddress(DMA1, LL_DMA_CHANNEL_2, (uint32_t)&SPI1->DR);
	LL_DMA_ConfigTransfer(DMA1, LL_DMA_CHANNEL_2, 	LL_DMA_DIRECTION_PERIPH_TO_MEMORY/*Direction*/ |
													LL_DMA_MODE_NORMAL/*Mode*/                   |
													LL_DMA_PERIPH_NOINCREMENT/*PeriphOrM2MSrcIncMode*/  |
													LL_DMA_MEMORY_INCREMENT/*MemoryOrM2MDstIncMode*/  |
													LL_DMA_PDATAALIGN_BYTE/*PeriphOrM2MSrcDataSize*/ |
													LL_DMA_MDATAALIGN_BYTE/*MemoryOrM2MDstDataSize*/ |
													LL_DMA_PRIORITY_LOW/*DMA_InitStruct->Priority*/);

	LL_DMA_EnableIT_TC(DMA1, LL_DMA_CHANNEL_2);/* Only for Rx - basically after Tx + Rx is completed. */

	/*
	SPI
	*/
	LL_APB2_GRP1_EnableClock(LL_APB2_GRP1_PERIPH_SPI1);

	SPI_InitStruct.TransferDirection=	LL_SPI_FULL_DUPLEX;
	SPI_InitStruct.Mode= 				LL_SPI_MODE_MASTER;
	SPI_InitStruct.DataWidth= 			LL_SPI_DATAWIDTH_8BIT;
	SPI_InitStruct.ClockPolarity= 		LL_SPI_POLARITY_LOW;
	SPI_InitStruct.ClockPhase= 			LL_SPI_PHASE_1EDGE;
	SPI_InitStruct.NSS= 				LL_SPI_NSS_SOFT;
	SPI_InitStruct.BaudRate= 			LL_SPI_BAUDRATEPRESCALER_DIV2;
	SPI_InitStruct.BitOrder= 			LL_SPI_MSB_FIRST;
	SPI_InitStruct.CRCCalculation= 		LL_SPI_CRCCALCULATION_DISABLE;
	SPI_InitStruct.CRCPoly= 			7;
	LL_SPI_Init(SPI1, &SPI_InitStruct);

	LL_SPI_SetStandard(SPI1, LL_SPI_PROTOCOL_MOTOROLA);
	LL_SPI_EnableDMAReq_TX(SPI1);
	LL_SPI_EnableDMAReq_RX(SPI1);
	LL_SPI_Enable(SPI1);

	isInitialized= true;
}

