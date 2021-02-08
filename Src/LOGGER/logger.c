/*
 * logger.c
 *
 *  Created on: 13 Jan 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#include "common.h"
#include "logger.h"
#include "m95m01.h"
#include "radiolog.h"
#include "devicelog.h"

LOGGER_Transaction_t		eNoTrx= {
												.transactionType= TRANSACTION_TYPE_READ,
												.logBuffer= NULL,
												.logIndex= 0,
												.logCount= 0,
												.transactionInProgress= false,
												.transactionStatusOK= false,
												.TransactionCompletedCb= NULL,
											};
LOGGER_Transaction_t 		*eLoggerTrxQueue[LOGGER_CFG_MAX_TRX_QUEUE];
LOGGER_Transaction_t 		*eCurrentLoggerTrx= &eNoTrx;
LOGGER_Transaction_t	 	eWriteLogTrx= {
														.transactionType= TRANSACTION_TYPE_WRITE,
														.TransactionCompletedCb= NULL,
												  };
uint8_t 						ucLoggerTrxQueueDepth= 0;
uint8_t 						ucLoggerTrxDequeueIndex= 0;

DEVICELOG_Log_t 			eMeterLog;
RADIOLOG_Log_t 			eRadioLog;

static uint32_t ulStatusChangedLogCount= 0;

uint8_t LOGGER_QueueDepth(void)
{
	return ucLoggerTrxQueueDepth;
}

ErrorStatus LOGGER_Enqueue(LOGGER_Transaction_t *_trx)
{
	/*TODO: boundary check for logs - so far logs task has no error checking :(*/
	if(LOGGER_CFG_MAX_TRX_QUEUE!= ucLoggerTrxQueueDepth)
	{
		_trx->transactionInQueue= true;
		_trx->transactionInProgress= false;
		_trx->transactionStatusOK= false;
		_trx->transactionCompleted= false;
		eLoggerTrxQueue[(ucLoggerTrxDequeueIndex+ ucLoggerTrxQueueDepth)% LOGGER_CFG_MAX_TRX_QUEUE]= _trx;
		ucLoggerTrxQueueDepth++;
		return SUCCESS;
	}

	return ERROR;
}

LOGGER_Transaction_t *LOGGER_Dequeue(void)
{
	LOGGER_Transaction_t *_trx= NULL;
	if(0!= ucLoggerTrxQueueDepth)
	{
		_trx= eLoggerTrxQueue[ucLoggerTrxDequeueIndex];
		_trx->transactionInQueue= false;
		ucLoggerTrxQueueDepth--;
		ucLoggerTrxDequeueIndex= (ucLoggerTrxDequeueIndex+ 1)% LOGGER_CFG_MAX_TRX_QUEUE;
	}
	return _trx;
}

void LOGGER_App_Meter_PeriodicLog(void)
{
	/*APP 1.a: SCHEDULED LOG*/
	if(RTCALARM_A_GetTick()>= config.log.nextLogTick)
	{
		if(true== LOGGERUTIL_StartTickPending())/*at this point start tick has already arrived*/
		{
			RTCALARM_A_Enable(config.log.tickType, config.log.tickMarker);
			LOGGERUTIL_SetStartTickPending(false);
		}

		if((false== eWriteLogTrx.transactionInQueue) && (false== eWriteLogTrx.transactionInProgress))
		{
			DEVICELOG_Construct(&eMeterLog);
			eWriteLogTrx.logType= LOG_TYPE_METER;
			eWriteLogTrx.logBuffer= (uint8_t *)&eMeterLog;
			if(SUCCESS== LOGGER_Enqueue(&eWriteLogTrx))/*successfully queued*/
			{
				config.log.device.currIndex++;
				config.log.nextLogTick+= config.log.logTickValue;
			}
		}
	}
}

void LOGGER_App_Meter_TamperedLog(void)
{
	/*APP 1.b: TAMPERED CAUSED LOG*/
	uint8_t _currStatusCode= 0;//SENSORS_GetStatusCode();
	if((false== LOGGERUTIL_StartTickPending())&& (true== LOGGERUTIL_DeviceStatusChanged()))/*in case of tampering*/
	{
		if((false== eWriteLogTrx.transactionInQueue) && (false== eWriteLogTrx.transactionInProgress))
		{
			DEVICELOG_Construct(&eMeterLog);
			eWriteLogTrx.logType= LOG_TYPE_METER;
			eWriteLogTrx.logBuffer= (uint8_t *)&eMeterLog;
			if(SUCCESS== LOGGER_Enqueue(&eWriteLogTrx))/*successfully queued*/
			{
				config.log.device.currIndex++;
				LOGGERUTIL_IncrementDeviceStatusChangedLogCount();
				LOGGERUTIL_ClearDeviceStatusChanged();
			}
		}
	}
}

void LOGGER_App_Radio(void)
{
//	static bool _bInPowerSavingMode= false;//nbiot.status.inPowerSavingMode;
//	static NBIOT_NetworkRegType _eRegStatus= 0xFF;//nbiot.status.cereg.regStatus;
//
//	if(nbiot.status.inPowerSavingMode!= _bInPowerSavingMode)
//	{
//		_bInPowerSavingMode= nbiot.status.inPowerSavingMode;
//		bDoRadioLog= true;
//	}
//
//	if(nbiot.status.cereg.regStatus!= _eRegStatus)
//	{
//		_eRegStatus= nbiot.status.cereg.regStatus;
//		bDoRadioLog= true;
//	}
//
//	/*APP 2: RADIO LOG*/
//	if(true== bDoRadioLog)
//	{
//		if((false== eWriteLogTrx.transactionInQueue) && (false== eWriteLogTrx.transactionInProgress))
//		{
//			RADIO_LOG_Construct(&eRadioLog);
//			eWriteLogTrx.logType= LOG_TYPE_RADIO;
//			eWriteLogTrx.logBuffer= (uint8_t *)&eRadioLog;
//			if(SUCCESS== LOGGER_Enqueue(&eWriteLogTrx))/*successfully queued*/
//			{
//				bDoRadioLog= false;
//				config.log.radio.currIndex++;
//			}
//		}
//	}
}

ErrorStatus LOGGER_Test(void)
{
	/*call this only once before program start to check eeprom*/
	LOGGER_Transaction_t _trx;
	uint8_t _logBufferDefault[sizeof(DEVICELOG_Log_t)];
	uint8_t _logBufferWrite[sizeof(DEVICELOG_Log_t)];
	uint8_t _logBufferRead[sizeof(DEVICELOG_Log_t)];
	uint32_t _logsInEEPROMCeilingIndex= config.log.device.logsInEEPROMCeilingIndex;

	config.log.device.logsInEEPROMCeilingIndex= 2;/*emulate no log in RAM*/

	/*1. read default data*/
	_trx.logIndex= 0;
	_trx.logCount= 1;
	_trx.logType= LOG_TYPE_METER;
	_trx.transactionType= 	TRANSACTION_TYPE_READ;
	_trx.logBuffer= 			_logBufferDefault;
	_trx.TransactionCompletedCb= NULL;
	LOGGER_Enqueue(&_trx);
	while(false== _trx.transactionCompleted)
	{
		LOGGER_Task();/*sue me for doing this here :p*/
	}

	/*2. set and write sample data*/
	int _multi= 0; for(int i=0; i< sizeof(_logBufferWrite); i++){ _logBufferWrite[i]= ++_multi* i; }
	_trx.transactionType= 	TRANSACTION_TYPE_WRITE;
	_trx.logBuffer= 			_logBufferWrite;
	LOGGER_Enqueue(&_trx);
	while(false== _trx.transactionCompleted)
	{
		LOGGER_Task();/*sue me for doing this here :p*/
	}

	/*3. read back and compare*/
	_trx.transactionType= 	TRANSACTION_TYPE_READ;
	_trx.logBuffer= 			_logBufferRead;
	LOGGER_Enqueue(&_trx);
	while(false== _trx.transactionCompleted)
	{
		LOGGER_Task();/*sue me for doing this here :p*/
	}
	for(int i= 0; i<sizeof(_logBufferWrite); i++)
	{
		if(_logBufferRead[i]!= _logBufferWrite[i])
		{
			config.log.device.logsInEEPROMCeilingIndex= _logsInEEPROMCeilingIndex;
			DBG_Print("LOGGER_Test_ERROR. \r\n");
			return ERROR;
		}
	}

	/*4. write back default data*/
	_trx.transactionType= 	TRANSACTION_TYPE_WRITE;
	_trx.logBuffer= 			_logBufferDefault;
	LOGGER_Enqueue(&_trx);
	while(false== _trx.transactionCompleted)
	{
		LOGGER_Task();/*sue me for doing this here :p*/
	}

	config.log.device.logsInEEPROMCeilingIndex= _logsInEEPROMCeilingIndex;

	DBG_Print("LOGGER_Test_SUCCESS. \r\n");
	return SUCCESS;
}

void LOGGER_SaveContext(void)
{
	DEVICELOG_SaveContext();
	//RADIOLOG_SaveContext();
}

void LOGGER_RestoreContext(void)
{
	DEVICELOG_RestoreContext();
	//RADIOLOG_RestoreContext();
}

void LOGGER_Init(void)
{
	M95M01_Init();
	LOGGERUTIL_Init();
	LOGGER_Test();
	LOGGERUTIL_ConfigureLogTickStart(true, true);
}

void LOGGER_Task(void)
{
	/*THIS PART IS THE TASK IT SELF*/
	//DEVICELOG_Test();
	M95M01_Task();
	M95M01_Task_Status _M95M01TaskStatus= M95M01_GetTaskStatus();
    if(M95M01_STATUS_BUSY== _M95M01TaskStatus)
    {
        return;
    }
    else
    {
		if(true== eCurrentLoggerTrx->transactionInProgress)
		{
			eCurrentLoggerTrx->transactionInProgress= false;
			eCurrentLoggerTrx->transactionStatusOK= (M95M01_STATUS_SUCCESS== _M95M01TaskStatus)? true: false;
			eCurrentLoggerTrx->transactionCompleted= true;
			if(NULL!= eCurrentLoggerTrx->TransactionCompletedCb)
			{
				eCurrentLoggerTrx->TransactionCompletedCb();
			}
			eCurrentLoggerTrx= &eNoTrx;
		}
    }

//    if(true== config.log.logIsConfigured)
//    {
//    	LOGGER_App_Meter_PeriodicLog();
//    	if(true== config.log.enableAdHocMeterAlarm)
//    	{
//        	LOGGER_App_Meter_TamperedLog();
//    	}
//    	LOGGER_App_Radio();
//    }

	/*READ/WRITE REQUEST FROM APP/OTHER TASK*/
    if((0!= LOGGER_QueueDepth())
    	&& (false== eCurrentLoggerTrx->transactionInProgress))
    {
    	eCurrentLoggerTrx= LOGGER_Dequeue();
    	switch(eCurrentLoggerTrx->logType)
    	{
    		case LOG_TYPE_METER:
    	    	if(TRANSACTION_TYPE_WRITE== eCurrentLoggerTrx->transactionType)
    	    	{
    	    		DEVICELOG_Write(*((DEVICELOG_Log_t *)(eCurrentLoggerTrx->logBuffer)));
    	    	}
    	    	else
    	    	{
    	    		DEVICELOG_ReadLog(eCurrentLoggerTrx->logIndex , eCurrentLoggerTrx->logCount, (DEVICELOG_Log_t *)(eCurrentLoggerTrx->logBuffer));
    	    	}
    			break;

    		case LOG_TYPE_RADIO:
//    	    	if(true== eCurrentLoggerTrx->isWriteTransaction)
//    	    	{
//    	    		RADIOLOG_Write((*(RADIO_LOG_Log_t *)(eCurrentLoggerTrx->logBuffer)));
//    	    	}
//    	    	else
//    	    	{
//    	    		RADIOLOG_ReadLog(eCurrentLoggerTrx->logIndex , eCurrentLoggerTrx->logCount, (RADIO_LOG_Log_t *)(eCurrentLoggerTrx->logBuffer));
//    	    	}
    			break;

    		default:
    			MGT_FailureHandler();
    			break;
    	}
    	eCurrentLoggerTrx->transactionInProgress= true;
    }
}

uint8_t LOGGER_TaskState(void)
{
	return M95M01_TaskState();
}
