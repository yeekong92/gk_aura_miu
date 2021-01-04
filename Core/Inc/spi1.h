/*
 * spi.h
 *
 *  Created on: 16 Oct 2020
 *      Author: muhammad.ahamd@georgekent.net
 */

#ifndef INC_SPI1_H_
#define INC_SPI1_H_

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include "main.h"

#define CFG_SPI1_MAX_TRX_QUEUE 2

typedef struct
{
	__IO uint8_t *txBuffer;
	__IO uint8_t *rxBuffer;
	uint16_t bufferLen;
	__IO bool transactionInProgress;
	__IO bool transactionCompleted;
	void (*CSPin)(uint8_t _level);
	void (*TransactionCompletedCb)(void);
}SPI1_TransactionTypeDef;

uint8_t SPI1_QueueDepth(void);
ErrorStatus SPI1_Enqueue(SPI1_TransactionTypeDef *_msg);
SPI1_TransactionTypeDef *SPI1_Dequeue(void);
void SPI1_TransactionCpltCallback(void);
void SPI1_Init(void);

#endif /* INC_SPI1_H_ */
