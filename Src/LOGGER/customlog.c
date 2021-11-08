/*
 * customlog.c
 *
 *  Created on: 8 Nov 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#include "common.h"
#include "customlog.h"
#include "logger.h"

__IO static uint8_t pucWriteBuf[DEVICELOG_CFG_WRITE_BUFF_SIZE];/*Logs are stored in RAM for faster access. When overflowed logs are pushed to EEPROM*/
__IO static DEVICELOG_Rte_t *pRte;


__IO static M95M01_Transaction_t		eNoTrx= {
								.type=  M95M01_TYPE_WRITE,
								.state.write= M95M01_WRITE_STATE_IDLE,
								.partition= M95M01_PARTITION_NONE,
								.dataPtr= NULL,
								.dataLen= 0,
								.dataAddress= 0,
								.timeout= 0,
								.retryCounter= 0,
								.status= M95M01_STATUS_SUCCESS,
								.transactionInQueue= false,
								.transactionInProgress= false,
								.transactionCompleted= false,
								.TransactionCompletedCb= NULL,
							};
/*sTrx is use to perform Periodic and Tamper log transaction(DeviceLog Application)*/
__IO static DEVICELOG_Trx_t sTrx= {
		.M95M01Trx.timeout= DEVICELOG_CFG_EEPROM_TIMEOUT,
		.M95M01Trx.retryCounter= DEVICELOG_CFG_MAX_RETRY_COUNT,
		.M95M01Trx.TransactionCompletedCb= DEVICELOG_AppWrite_Callback,
};
M95M01_Transaction_t 	*pM95M01WriteTrx= &eNoTrx;
M95M01_Transaction_t 	*pM95M01ReadTrx= &eNoTrx;

void DEVICELOG_AppWrite_Callback(void)
{
	if(DeviceLog_TrxType== sTrx.type)
	{
		pRte->logCount+= 1;
		pRte->periodicLogCount+= 1;
	}
	else if(TamperLog_TrxType== sTrx.type)
	{
		pRte->logCount+= 1;
		pRte->tamperLogCount+= 1;
	}

	//DBG_Print("DEVICELOG_pRte->logCount: %d. PeriodicLog:% d. TamperLog:% d.\r\n", pRte->logCount, pRte->periodicLogCount, pRte->tamperLogCount);

    pRte->logsInEEPROMCeilingIndex+= 1;
    pRte->logsInEEPROMFloorIndex= ((pRte->logsInEEPROMCeilingIndex> DEVICELOG_CFG_MAX_LOGS_IN_EEPROM)? pRte->logsInEEPROMCeilingIndex- DEVICELOG_CFG_MAX_LOGS_IN_EEPROM: 0);
    pRte->currentEEPROMAddress= (pRte->currentEEPROMAddress+ sizeof(DEVICELOG_Log_t)); /*overflow is automatically rollover in eeprom job*/
}

ErrorStatus DEVICELOG_WriteLog(M95M01_Transaction_t *_trx, DEVICELOG_Log_t _log)
{
	return DEVICELOG_WriteLogs(_trx, &_log, 1);
}

ErrorStatus CUSTLOG_Push(CUSTLOG_Instance_t *_instance)//M95M01_Transaction_t *_trx, DEVICELOG_Log_t _log[], uint16_t _logCount)
{
	if(
		(true== pM95M01WriteTrx->transactionInProgress)
		||(true== pM95M01WriteTrx->transactionInQueue)
	)
	{
		return ERROR;
	}

	uint16_t _len= (_logCount* sizeof(DEVICELOG_Log_t));
	if(_len> sizeof(pucWriteBuf))
	{
		return ERROR;
	}
	else
	{
		memcpy(pucWriteBuf, _log, _len);
	}

	pM95M01WriteTrx= _trx;
	pM95M01WriteTrx->type= M95M01_TYPE_WRITE;
	pM95M01WriteTrx->partition= M95M01_PARTITION_DEVICELOG;
	pM95M01WriteTrx->dataPtr= (uint8_t*)pucWriteBuf;
	pM95M01WriteTrx->dataLen= _len;
	pM95M01WriteTrx->dataAddress= pRte->currentEEPROMAddress;
	pM95M01WriteTrx->retryCounter= DEVICELOG_CFG_MAX_RETRY_COUNT;

    return M95M01_Enqueue(pM95M01WriteTrx );
}

ErrorStatus DEVICELOG_ReadLogs(M95M01_Transaction_t *_trx, uint32_t _logIndex, uint32_t _logCount, DEVICELOG_Log_t *_logBuf)
{
	if(
		(true== pM95M01ReadTrx->transactionInProgress)
		||(true== pM95M01ReadTrx->transactionInQueue)
	)
	{
		return ERROR;
	}

	pM95M01ReadTrx= _trx;
	pM95M01ReadTrx->type= M95M01_TYPE_READ;
	pM95M01ReadTrx->partition= M95M01_PARTITION_DEVICELOG;
	pM95M01ReadTrx->dataPtr= (uint8_t *) _logBuf;
	pM95M01ReadTrx->dataLen= (uint16_t)(_logCount* sizeof(DEVICELOG_Log_t));
	pM95M01ReadTrx->dataAddress= (_logIndex* sizeof(DEVICELOG_Log_t));

    return M95M01_Enqueue(_trx );
}


static void DEVICELOG_PeriodicLogTask(void)
{
	DEVICELOG_PeriodicLogSync();

	if(RTCALARM_A_GetTick()< pRte->nextTick)
	{
		return;
	}

	if(true== bWaitForStartTick)
	{
		/*at this point start tick has arrived. now reconfigure the alarm accordingly.*/
		RTCALARM_A_Enable(eTickType, eStartTime);
		bWaitForStartTick= false;
	}

	/*at this point we received new tick */
	if((false== sTrx.M95M01Trx.transactionInQueue)&& (false== sTrx.M95M01Trx.transactionInProgress))
	{
		DEVICELOG_Construct(&eDeviceLog);
		if(SUCCESS== DEVICELOG_WriteLog(&sTrx.M95M01Trx, eDeviceLog))/*successfully queued*/
		{
			sTrx.type= DeviceLog_TrxType;
			pRte->nextTick+= ulTickSize;
		}
	}
}

static void DEVICELOG_TamperLogTask(void)
{
	uint8_t _currStatusCode= SENSORS_GetStatusCode();
	if(_currStatusCode!= ucPrevStatusCode)
	{
		if(_currStatusCode> ucPrevStatusCode)/*only care for new flag set, not cleared*/
		{
			if((false== sTrx.M95M01Trx.transactionInQueue)&& (false== sTrx.M95M01Trx.transactionInProgress))
			{
				DEVICELOG_Construct(&eDeviceLog);
				if(SUCCESS== DEVICELOG_WriteLog(&sTrx.M95M01Trx, eDeviceLog))/*successfully queued*/
				{
					sTrx.type= TamperLog_TrxType;
					ucPrevStatusCode= _currStatusCode;
				}
			}
		}
		else
		{
			ucPrevStatusCode= _currStatusCode;
		}
	}
}

void DEVICELOG_Init(void)
{
	pRte= (DEVICELOG_Rte_t *)(&config.log.device.rte);
	M95M01_Init();
	RTCALARM_Init();
}

void DEVICELOG_Task(void)
{
	if(true== bPeriodicLogEnabled)
	{
		DEVICELOG_PeriodicLogTask();
	}

	if(true== bTamperLogEnabled)
	{
		DEVICELOG_TamperLogTask();
	}

	if(
		(true== pM95M01WriteTrx->transactionInProgress)
		||(true== pM95M01WriteTrx->transactionInQueue)
		||(true== pM95M01ReadTrx->transactionInProgress)
		||(true== pM95M01ReadTrx->transactionInQueue)
	)
	{
		M95M01_Transaction();

		if((true== pM95M01WriteTrx->transactionCompleted)/*&& (NULL!= pM95M01WriteTrx->TransactionCompletedCb)*/)
		{
			//pM95M01WriteTrx->TransactionCompletedCb();
			pM95M01WriteTrx= &eNoTrx;
		}

		if((true== pM95M01ReadTrx->transactionCompleted)/*&& (NULL!= pM95M01ReadTrx->TransactionCompletedCb)*/)
		{
			//pM95M01ReadTrx->TransactionCompletedCb();
			pM95M01ReadTrx= &eNoTrx;
		}
	}
}

uint8_t DEVICELOG_TaskState(void)
{
	if(
		(true== pM95M01WriteTrx->transactionInProgress)
		||(true== pM95M01WriteTrx->transactionInQueue)
		||(true== pM95M01ReadTrx->transactionInProgress)
		||(true== pM95M01ReadTrx->transactionInQueue)
	)
	{
		return M95M01_TransactionState();
	}

	return SLEEP_TaskState;
}

void CUSTLOG_Init(CUSTLOG_Type_t *_instance, uint8_t partition, uint16_t _elementSize, uint16_t _elementMax)
{

}

void CUSTLOG_Push(CUSTLOG_Type_t *_instance, void *_element)
{

}

void* CUSTLOG_Pop(CUSTLOG_Type_t *_instance, uint16_t _index)
{

}
