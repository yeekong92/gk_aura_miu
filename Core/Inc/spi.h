/*
 * spi.h
 *
 *  Created on: 16 Oct 2020
 *      Author: muhammad.ahamd@georgekent.net
 */

#ifndef INC_SPI_H_
#define INC_SPI_H_

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include "main.h"

#define SPI_MAX_TRX_QUEUE 2

typedef struct
{
	__IO uint8_t *txBuffer;
	__IO uint8_t *rxBuffer;
	uint16_t bufferLen;
	__IO bool transactionInProgress;
	__IO bool transactionCompleted;
	void (*CSPin)(uint8_t _level);
	void (*TransactionCompletedCb)(void);
}SPI_TransactionTypeDef;

uint8_t SPI_QueueDepth(void);
ErrorStatus SPI_Enqueue(SPI_TransactionTypeDef *_msg);
SPI_TransactionTypeDef *SPI_Dequeue(void);
void SPI_TransactionCpltCallback(void);
void SPI_Init(void);

#endif /* INC_SPI_H_ */
