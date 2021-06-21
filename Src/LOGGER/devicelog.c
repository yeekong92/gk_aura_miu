/*
 * meterlog.c
 *
 *  Created on: 13 Jan 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#include "common.h"
#include "devicelog.h"
#include "m95m01.h"
#include "sensor.h"
#include "pulsecntr.h"
#include "rtc.h"
#include "rtcalarm.h"
#include <time.h>

static void DEVICELOG_Construct(DEVICELOG_Log_t *_log);
static void DEVICELOG_PeriodicLogTask(void);
static void DEVICELOG_TamperLogTask(void);

__IO static uint8_t pucWriteBuf[DEVICELOG_CFG_WRITE_BUFF_SIZE];/*Logs are stored in RAM for faster access. When overflowed logs are pushed to EEPROM*/

static bool bPeriodicLogEnabled= false;
static bool bTamperLogEnabled= false;

static uint8_t ucPrevStatusCode;
static bool bWaitForStartTick= true;

static RTC_TickType_t eTickType= Hour;
static RTC_AlarmStartMarker_t eStartTime;
static uint32_t ulTickSize= 1;
static uint32_t ulNextTick= 1;
static uint32_t ulLogCount= 0;
static uint32_t ulPeriodicLogCount= 0;
static uint32_t ulTamperLogCount= 0;

static uint32_t ulLogsInEEPROMCeilingIndex= 0;
static uint32_t ulLogsInEEPROMFloorIndex= 0;
static uint32_t ulCurrentEEPROMAddress= 0;

__IO static DEVICELOG_Log_t	eDeviceLog;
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
//M95M01_Transaction_t 	eM95M01AppTrx= {   		.timeout= DEVICELOG_CFG_EEPROM_TIMEOUT,
//												.retryCounter= DEVICELOG_CFG_MAX_RETRY_COUNT,
//												.TransactionCompletedCb= DEVICELOG_AppWrite_Callback};
M95M01_Transaction_t 	*pM95M01WriteTrx= &eNoTrx;
M95M01_Transaction_t 	*pM95M01ReadTrx= &eNoTrx;

static void DEVICELOG_Construct(DEVICELOG_Log_t *_log)
{
	_log->timestamp= time(NULL);
	_log->meterReading= PULSECNTR_ValueInLiter();
	_log->pbmagCount= (SENSOR_GetValue(SENSOR_PBMAGCOUNT)> 0xFF? 0xFF: SENSOR_GetValue(SENSOR_PBMAGCOUNT));
	_log->tamperInCount= (SENSOR_GetValue(SENSOR_TAMPERINCOUNT)> 0xFF? 0xFF: SENSOR_GetValue(SENSOR_TAMPERINCOUNT));
	_log->rsTamperCount= (SENSOR_GetValue(SENSOR_RSTAMPERCOUNT)> 0xFF? 0xFF: SENSOR_GetValue(SENSOR_RSTAMPERCOUNT));
	_log->voltage= SENSOR_GetValue(SENSOR_INTERNAL_VOLTAGE);
	_log->temperature= SENSOR_GetValue(SENSOR_INTERNAL_TEMPERATURE);
	_log->cellCapacity= SENSOR_GetValue(SENSOR_CELLCAPACITY);
	_log->aveCurrent= SENSOR_GetValue(SENSOR_AVECURRENT);
	_log->positionX= SENSOR_GetValue(SENSOR_POSITION_X);
	_log->positionY= SENSOR_GetValue(SENSOR_POSITION_Y);
	_log->positionZ= SENSOR_GetValue(SENSOR_POSITION_Z);
	_log->flowRate= SENSOR_GetValue(SENSOR_PIPE_SLOWFLOWRATE);
	_log->backflowReading= PULSECNTR_BackflowValueInLiter();
}

void DEVICELOG_AppWrite_Callback(void)
{
	if(DeviceLog_TrxType== sTrx.M95M01Trx.type)
	{
		ulLogCount+= 1;
		ulPeriodicLogCount+= 1;
	}
	else if(TamperLog_TrxType== sTrx.M95M01Trx.type)
	{
		ulLogCount+= 1;
		ulTamperLogCount+= 1;
	}

	DBG_Print("DEVICELOG_ulLogCount: %d. PeriodicLog:% d. TamperLog:% d.\r\n", ulLogCount, ulPeriodicLogCount, ulTamperLogCount);

    ulLogsInEEPROMCeilingIndex+= 1;
    ulLogsInEEPROMFloorIndex= ((ulLogsInEEPROMCeilingIndex> DEVICELOG_CFG_MAX_LOGS_IN_EEPROM)? ulLogsInEEPROMCeilingIndex- DEVICELOG_CFG_MAX_LOGS_IN_EEPROM: 0);
    ulCurrentEEPROMAddress= (ulCurrentEEPROMAddress+ sizeof(DEVICELOG_Log_t)); /*overflow is automatically rollover in eeprom job*/
}

ErrorStatus DEVICELOG_WriteLog(M95M01_Transaction_t *_trx, DEVICELOG_Log_t _log)
{
	return DEVICELOG_WriteLogs(_trx, &_log, 1);
}

ErrorStatus DEVICELOG_WriteLogs(M95M01_Transaction_t *_trx, DEVICELOG_Log_t _log[], uint16_t _logCount)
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
	pM95M01WriteTrx->dataAddress= ulCurrentEEPROMAddress;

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

uint32_t DEVICELOG_GetLogCount(void)
{
	return ulLogCount;
}

uint32_t DEVICELOG_GetPeriodicLogCount(void)
{
	return ulPeriodicLogCount;
}

uint32_t DEVICELOG_GetTamperLogCount(void)
{
	return ulTamperLogCount;
}

void DEVICELOG_EnablePeriodicLog(bool _enable)
{
	bPeriodicLogEnabled= _enable;
}

void DEVICELOG_EnableTamperLog(bool _enable)
{
	bTamperLogEnabled= _enable;
	if(true== bTamperLogEnabled)
	{
		ucPrevStatusCode= SENSORS_GetStatusCode();
	}
}

void DEVICELOG_StartLog(RTC_TickType_t _tickType, uint32_t _tickSize, RTC_AlarmStartMarker_t _startTime)
{
	eTickType= _tickType;
	ulTickSize= _tickSize;
	eStartTime= _startTime;

	if((0xFF== eStartTime.second)&& (0xFF== eStartTime.minute)&& (0xFF== eStartTime.hour)&& (0xFF== eStartTime.date))
	{
		/*start now*/
		RTC_DateTime_GetBCD(
				&(eStartTime.date),
				NULL,
				NULL,
				&(eStartTime.hour),
				&(eStartTime.minute),
				&(eStartTime.second)
				);
		RTCALARM_A_Enable(eTickType, eStartTime);

		ulNextTick= RTCALARM_A_GetTick()+ 0x01;
		bWaitForStartTick= false;
	}
	else
	{
		/*start time is defined, strategize Alarm to adhere to the start time.*/
		if((0xFF== eStartTime.minute)&& (0xFF== eStartTime.hour)&& (0xFF== eStartTime.date))
		{
			RTCALARM_A_Enable(Minute, eStartTime);/*use Minute to wait for /ss start datetime.*/
		}
		else if((0xFF== eStartTime.hour)&& (0xFF== eStartTime.date))
		{
			RTCALARM_A_Enable(Hour, eStartTime);/*use Hour to wait for mm/ss start datetime.*/
		}
		else if(0xFF== eStartTime.date)
		{
			RTCALARM_A_Enable(Day, eStartTime);/*use Day to wait for hh/mm/ss start datetime.*/
		}
		else
		{
			RTCALARM_A_Enable(Month, eStartTime);/*use Month to wait for dd hh/mm/ss start datetime.*/
		}

		ulNextTick= RTCALARM_A_GetTick()+ 0x01;
		bWaitForStartTick= true;
	}
}

static void DEVICELOG_PeriodicLogTask(void)
{
	if(RTCALARM_A_GetTick()< ulNextTick)
	{
		return;
	}

	DBG_Print("DEVICELOG_PeriodicLog.\r\n");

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
			sTrx.M95M01Trx.type= DeviceLog_TrxType;
			ulNextTick+= ulTickSize;
		}
	}
}

static void DEVICELOG_TamperLogTask(void)
{
	uint8_t _currStatusCode= SENSORS_GetStatusCode();
	if(_currStatusCode> ucPrevStatusCode)/*only care for new flag set, not cleared*/
	{
		if((false== sTrx.M95M01Trx.transactionInQueue)&& (false== sTrx.M95M01Trx.transactionInProgress))
		{
			DEVICELOG_Construct(&eDeviceLog);
			if(SUCCESS== DEVICELOG_WriteLog(&sTrx.M95M01Trx, eDeviceLog))/*successfully queued*/
			{
				sTrx.M95M01Trx.type= TamperLog_TrxType;
				ucPrevStatusCode= _currStatusCode;
			}
		}
	}
}

void DEVICELOG_Init(void)
{
	pRte= &config.log.device.rte;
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

	return TaskStateSleep;
}
