/*
 * spi.c
 *
 *  Created on: 16 Oct 2020
 *      Author: muhammad.ahmad@georgekent.net
 */

#include "spi.h"

static void SPI_Transaction(void);

SPI_TransactionTypeDef 	eNoSpiTrx= {
										.txBuffer= NULL,
										.rxBuffer= NULL,
										.bufferLen= 0,
										.transactionInProgress= false,
										.transactionCompleted= false,
										.CSPin= NULL,
										.TransactionCompletedCb= NULL,
									};
SPI_TransactionTypeDef 	*eSpiTrxQueue[SPI_MAX_TRX_QUEUE];
SPI_TransactionTypeDef 	*eCurrentSpiTrx= &eNoSpiTrx;
uint8_t 				ucSpiTrxQueueDepth= 0;
uint8_t 				ucSpiTrxDequeueIndex= 0;

uint8_t SPI_QueueDepth(void)
{
	return ucSpiTrxQueueDepth;
}

ErrorStatus SPI_Enqueue(SPI_TransactionTypeDef *_trx)
{
	if(SPI_MAX_TRX_QUEUE!= ucSpiTrxQueueDepth)
	{
		_trx->transactionInProgress= false;
		_trx->transactionCompleted= false;
		eSpiTrxQueue[(ucSpiTrxDequeueIndex+ ucSpiTrxQueueDepth)% SPI_MAX_TRX_QUEUE]= _trx;
		ucSpiTrxQueueDepth++;

		if(false== eCurrentSpiTrx->transactionInProgress)/*can start immediately since we use DMA peripheral*/
		{
			eCurrentSpiTrx= SPI_Dequeue();
			SPI_Transaction();
		}
		return SUCCESS;
	}

	return ERROR;
}

SPI_TransactionTypeDef *SPI_Dequeue(void)
{
	SPI_TransactionTypeDef *_trx= NULL;
	if(0!= ucSpiTrxQueueDepth)
	{
		_trx= eSpiTrxQueue[ucSpiTrxDequeueIndex];
		ucSpiTrxQueueDepth--;
		ucSpiTrxDequeueIndex= (ucSpiTrxDequeueIndex+ 1)% SPI_MAX_TRX_QUEUE;
	}
	return _trx;
}

static void SPI_Transaction(void)
{
	if(NULL!= eCurrentSpiTrx->CSPin)
	{
		eCurrentSpiTrx->CSPin(0);
		UTILI_usDelay(2);/*at least 2us bt CS low and SCLK high for spirit1 module*/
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

void SPI_TransactionCpltCallback(void)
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

	if(0!= SPI_QueueDepth())
	{
		eCurrentSpiTrx= SPI_Dequeue();
		SPI_Transaction();
	}
	else
	{
		eCurrentSpiTrx= &eNoSpiTrx;
	}
}

void SPI_Init(void)
{
	static bool isInitialized= false;

	if(true== isInitialized)
	{
		return;
	}

	LL_SPI_InitTypeDef SPI_InitStruct= {0};
	LL_GPIO_InitTypeDef GPIO_InitStruct= {0};

	LL_APB2_GRP1_EnableClock(LL_APB2_GRP1_PERIPH_SPI1);
	LL_AHB2_GRP1_EnableClock(LL_AHB2_GRP1_PERIPH_GPIOA| LL_AHB2_GRP1_PERIPH_GPIOB);

	/*
	PA5 changed to PB3   ------> SPI1_SCK TODO: this still valid?
	PA6   ------> SPI1_MISO
	PA7   ------> SPI1_MOSI
	*/
	GPIO_InitStruct.Mode= 		LL_GPIO_MODE_ALTERNATE;
	GPIO_InitStruct.Speed= 		LL_GPIO_SPEED_FREQ_HIGH;
	GPIO_InitStruct.OutputType= LL_GPIO_OUTPUT_PUSHPULL;
	GPIO_InitStruct.Pull= 		LL_GPIO_PULL_NO;
	GPIO_InitStruct.Alternate= 	LL_GPIO_AF_0;
	GPIO_InitStruct.Pin= SPI_MISO_Pin;	LL_GPIO_Init(SPI_MISO_GPIO_Port, &GPIO_InitStruct);
	GPIO_InitStruct.Pin= SPI_MOSI_Pin;	LL_GPIO_Init(SPI_MOSI_GPIO_Port, &GPIO_InitStruct);
	GPIO_InitStruct.Pin= SPI_CLK_Pin;	LL_GPIO_Init(SPI_CLK_GPIO_Port, &GPIO_InitStruct);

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


/**
  * @brief SPI1 Initialization Function
  * @param None
  * @retval None
  */
void MX_SPI1_Init(void)
{

  /* USER CODE BEGIN SPI1_Init 0 */

  /* USER CODE END SPI1_Init 0 */

  LL_SPI_InitTypeDef SPI_InitStruct = {0};

  LL_GPIO_InitTypeDef GPIO_InitStruct = {0};

  /* Peripheral clock enable */
  LL_APB2_GRP1_EnableClock(LL_APB2_GRP1_PERIPH_SPI1);

  LL_AHB2_GRP1_EnableClock(LL_AHB2_GRP1_PERIPH_GPIOA);
  /**SPI1 GPIO Configuration
  PA5   ------> SPI1_SCK
  PA6   ------> SPI1_MISO
  PA7   ------> SPI1_MOSI
  */
  GPIO_InitStruct.Pin = LL_GPIO_PIN_5|LL_GPIO_PIN_6|LL_GPIO_PIN_7;
  GPIO_InitStruct.Mode = LL_GPIO_MODE_ALTERNATE;
  GPIO_InitStruct.Speed = LL_GPIO_SPEED_FREQ_VERY_HIGH;
  GPIO_InitStruct.OutputType = LL_GPIO_OUTPUT_PUSHPULL;
  GPIO_InitStruct.Pull = LL_GPIO_PULL_NO;
  GPIO_InitStruct.Alternate = LL_GPIO_AF_5;
  LL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /* USER CODE BEGIN SPI1_Init 1 */

  /* USER CODE END SPI1_Init 1 */
  /* SPI1 parameter configuration*/
  SPI_InitStruct.TransferDirection = LL_SPI_FULL_DUPLEX;
  SPI_InitStruct.Mode = LL_SPI_MODE_MASTER;
  SPI_InitStruct.DataWidth = LL_SPI_DATAWIDTH_4BIT;
  SPI_InitStruct.ClockPolarity = LL_SPI_POLARITY_LOW;
  SPI_InitStruct.ClockPhase = LL_SPI_PHASE_1EDGE;
  SPI_InitStruct.NSS = LL_SPI_NSS_SOFT;
  SPI_InitStruct.BaudRate = LL_SPI_BAUDRATEPRESCALER_DIV2;
  SPI_InitStruct.BitOrder = LL_SPI_MSB_FIRST;
  SPI_InitStruct.CRCCalculation = LL_SPI_CRCCALCULATION_DISABLE;
  SPI_InitStruct.CRCPoly = 7;
  LL_SPI_Init(SPI1, &SPI_InitStruct);
  LL_SPI_SetStandard(SPI1, LL_SPI_PROTOCOL_MOTOROLA);
  LL_SPI_EnableNSSPulseMgt(SPI1);
  /* USER CODE BEGIN SPI1_Init 2 */

  /* USER CODE END SPI1_Init 2 */

}


