/*
 * logger.h
 *
 *  Created on: 13 Jan 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#ifndef LOGGER_LOGGER_H_
#define LOGGER_LOGGER_H_

#include "main.h"

#define CFG_LOGGER_MAX_TRX_QUEUE 3

typedef enum
{
	LOG_TYPE_METER= 0,
	LOG_TYPE_RADIO,
	LOG_TYPE_EVENT,
	LOG_TYPE_MAX
}LOGGER_LogType;

typedef enum
{
	TRANSACTION_TYPE_WRITE= 0,
	TRANSACTION_TYPE_READ,
}LOGGER_TransactionType;

typedef struct
{
	LOGGER_LogType logType;
	LOGGER_TransactionType transactionType;
	uint8_t *logBuffer;
	uint32_t logIndex;
	uint32_t logCount;
	__IO bool transactionInQueue;
	__IO bool transactionInProgress;
	__IO bool transactionStatusOK;
	__IO bool transactionCompleted;
	void (*TransactionCompletedCb)(void);
}LOGGER_TransactionTypeDef;

#endif /* LOGGER_LOGGER_H_ */
