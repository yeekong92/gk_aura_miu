/*
 * logger.h
 *
 *  Created on: 13 Jan 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#ifndef LOGGER_LOGGER_H_
#define LOGGER_LOGGER_H_

#include "main.h"

typedef enum
{
	LOG_TYPE_DEVICE= 0,
	LOG_TYPE_RADIO,
	LOG_TYPE_EVENT,
	LOG_TYPE_MAX
}LOGGER_LogType_t;

typedef enum
{
	TRANSACTION_TYPE_DEVICELOG_WRITE= 0,
	TRANSACTION_TYPE_DEVICELOG_READ,
	TRANSACTION_TYPE_CUSTOMLOG_WRITE,
	TRANSACTION_TYPE_CUSTOMLOG_READ,
}LOGGER_TransactionType_t;

typedef struct
{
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

typedef enum
{
	NONE_LoggerTLVTag= 0,
	GET_PERIODIC_LOG_LoggerTLVTag,
	SET_PERIODIC_LOG_LoggerTLVTag,
	GET_TAMPER_LOG_LoggerTLVTag,
	SET_TAMPER_LOG_LoggerTLVTag,
}LOGGER_LoggerTLVTag_t;

#define LOGGER_CFG_MAX_TRX_QUEUE 	3
#define LOGGER_CFG_EEPROM_TIMEOUT	1000
#define LOGGER_CFG_MAX_RETRY_COUNT	2

uint8_t LOGGER_QueueDepth(void);
ErrorStatus LOGGER_Enqueue(LOGGER_Transaction_t *_trx);
LOGGER_Transaction_t *LOGGER_Dequeue(void);
void LOGGER_Device_StartPeriodicLog(RTC_TickType_t _tickType, uint32_t _tickSize, RTC_AlarmStartMarker_t _startTime);
void LOGGER_Device_StartTamperLog(bool _start);
void LOGGER_App_Radio(void);
ErrorStatus LOGGER_Test(void);
void LOGGER_SaveContext(void);
void LOGGER_RestoreContext(void);
void LOGGER_TLVRequest(TLV_t *_tlv);
void LOGGER_Init(void);
void LOGGER_Task(void);
uint8_t LOGGER_TaskState(void);

#endif /* LOGGER_LOGGER_H_ */
