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
}LOGGER_LogType_t;

typedef enum
{
	TRANSACTION_TYPE_WRITE= 0,
	TRANSACTION_TYPE_READ,
}LOGGER_TransactionType_t;

typedef struct
{
	LOGGER_LogType_t logType;
	LOGGER_TransactionType_t transactionType;
	uint8_t *logBuffer;
	uint32_t logIndex;
	uint32_t logCount;
	__IO bool transactionInQueue;
	__IO bool transactionInProgress;
	__IO bool transactionStatusOK;
	__IO bool transactionCompleted;
	void (*TransactionCompletedCb)(void);
}LOGGER_Transaction_t;

void LOGGER_App_Meter_PeriodicLog(void);
void LOGGER_App_Meter_TamperedLog(void);
void LOGGER_App_Radio(void);
ErrorStatus LOGGER_Test(void);
void LOGGER_SaveContext(void);
void LOGGER_RestoreContext(void);
uint8_t LOGGER_Status(void);
void LOGGER_Init(void);
void LOGGER_Task(void);
uint8_t LOGGER_TaskState(void);

#endif /* LOGGER_LOGGER_H_ */
