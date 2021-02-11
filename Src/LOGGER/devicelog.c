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

static void DEVICELOG_Construct(DEVICELOG_Log_t *_log);
static void DEVICELOG_PeriodicLogTask(void);
static void DEVICELOG_TamperLogTask(void);

static __IO uint8_t 			pucEEPROMBuf[DEVICELOG_CFG_MAX_LOGS_IN_RAM_SIZE];/*Logs are stored in RAM for faster access. When overflowed logs are pushed to EEPROM*/
static __IO DEVICELOG_Log_t 	*ulLogsInRAM= (DEVICELOG_Log_t*)pucEEPROMBuf;

static bool bPeriodicLogEnabled= false;
static bool bTamperLogEnabled= false;

static uint8_t ucPrevStatusCode;
static bool bWaitForStartTick= true;

static uint32_t ulNextTick= 1;
static uint32_t ulTickSize= 1;
static RTC_TickType_t eTickType= Hour;
static RTC_AlarmStartMarker_t eStartTime;
static uint32_t ulLogCount= 0;
static uint32_t ulPeriodicLogCount= 0;
static uint32_t ulTamperLogCount= 0;

static uint32_t ulLogsInEEPROMCeilingIndex= 0;
static uint32_t ulLogsInEEPROMFloorIndex= 0;
static uint32_t ulCurrentEEPROMAddress= 0;
static uint32_t ulLogsInRamCount= 0;

DEVICELOG_Log_t	 		eDeviceLog;


static M95M01_Transaction_t		eNoTrx= {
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
/*eM95M01AppTrx is use to perform Periodic and Tamper log transaction(DeviceLog Application)*/
M95M01_Transaction_t 	eM95M01AppTrx= {   		.timeout= DEVICELOG_CFG_EEPROM_TIMEOUT,
												.retryCounter= DEVICELOG_CFG_MAX_RETRY_COUNT,
												.TransactionCompletedCb= DEVICELOG_Write_Callback};
M95M01_Transaction_t 	*pM95M01WriteTrx= &eNoTrx;
M95M01_Transaction_t 	*pM95M01ReadTrx= &eNoTrx;

static void DEVICELOG_Construct(DEVICELOG_Log_t *_log)
{
	RTC_DateTime_GetBCD(
			&(_log->date),/* 5 bit */
			&(_log->month),/* 4 bit */
			&(_log->year),/* 7 bit (0-99years) */
			&(_log->hours),/* 5 bit */
			&(_log->minutes),/* 6 bit */
			&(_log->seconds)/* 6 bit */
			);
	_log->meterReading= PULSECNTR_ValueInLiter();
	_log->backflowReading= PULSECNTR_BackflowValueInLiter();
	_log->tamperCount= (SENSOR_GetValue(TamperCount)> 0xFF? 0xFF: SENSOR_GetValue(TamperCount));
	_log->magnetTamperCount= (SENSOR_GetValue(MagnetTamperCount)> 0xFF? 0xFF: SENSOR_GetValue(MagnetTamperCount));
	_log->IntVoltage= SENSOR_GetValue(IntVoltage);
	_log->IntTemperature= SENSOR_GetValue(IntTemperature);
	_log->cellCapacity= SENSOR_GetValue(CellCapacity);
	_log->aveCurrent= SENSOR_GetValue(AveCurrent);
	_log->positionX= SENSOR_GetValue(PositionX);
	_log->positionY= SENSOR_GetValue(PositionY);
	_log->positionZ= SENSOR_GetValue(PositionZ);
}

void DEVICELOG_Write_Callback(void)
{
    ulLogsInEEPROMCeilingIndex+= DEVICELOG_CFG_MAX_LOGS_IN_RAM;//(EEPROM_PAGE_SIZE/ sizeof(METER_LOG_Log_t));
    ulLogsInEEPROMFloorIndex= ((ulLogsInEEPROMCeilingIndex> DEVICELOG_CFG_MAX_LOGS_IN_EEPROM)? ulLogsInEEPROMCeilingIndex- DEVICELOG_CFG_MAX_LOGS_IN_EEPROM: 0);
    ulCurrentEEPROMAddress= (ulCurrentEEPROMAddress+ DEVICELOG_CFG_MAX_LOGS_IN_RAM_SIZE); /*overflow is automatically rollover in eeprom job*/
}

ErrorStatus DEVICELOG_WriteLog(M95M01_Transaction_t *_trx, DEVICELOG_Log_t _log)
{

	if(
		(true== pM95M01WriteTrx->transactionInProgress)
		||(true== pM95M01WriteTrx->transactionInQueue)
	)
	{
		return ERROR;
	}

	pM95M01WriteTrx= _trx;
	pM95M01WriteTrx->type= M95M01_TYPE_WRITE;
	pM95M01WriteTrx->partition= M95M01_PARTITION_DEVICELOG;

	ulLogsInRAM[ulLogsInRamCount++]= _log;
	if(DEVICELOG_CFG_MAX_LOGS_IN_RAM== ulLogsInRamCount)
	{
		/* flush the logs into eeprom*/
		pM95M01WriteTrx->dataPtr= (uint8_t*)pucEEPROMBuf;
		pM95M01WriteTrx->dataLen= (uint16_t)DEVICELOG_CFG_MAX_LOGS_IN_RAM_SIZE;
		pM95M01WriteTrx->dataAddress= ulCurrentEEPROMAddress;
	    ulLogsInRamCount= 0;/*clear*/

	    return M95M01_Enqueue(pM95M01WriteTrx );
	}
	else
	{
		pM95M01WriteTrx->status= M95M01_STATUS_SUCCESS;
		pM95M01WriteTrx->transactionInProgress= false;
		pM95M01WriteTrx->transactionCompleted= true;

		return SUCCESS;
	}
}

ErrorStatus DEVICELOG_ReadLog(M95M01_Transaction_t *_trx, uint32_t _logIndex, uint32_t _logCount, DEVICELOG_Log_t *_logBuf)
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

	if(_logIndex< ulLogsInEEPROMCeilingIndex) /* some logs already in EEPROM */
	{
		uint32_t _noOfLogsInRAM= 0;
		uint32_t _index= 0;
		if((_logIndex+ _logCount)> ulLogsInEEPROMCeilingIndex)/* this logs portion is still in RAM */
		{
			_noOfLogsInRAM= ((_logIndex+ _logCount)- ulLogsInEEPROMCeilingIndex);
			_index= _logCount- _noOfLogsInRAM;
			for(int i= 0; i< _noOfLogsInRAM; i++)
			{
				_logBuf[i+ _index]= ulLogsInRAM[i];
			}
		}

		/* fetch the logs from eeprom*/
		pM95M01ReadTrx->dataPtr= (uint8_t *) _logBuf;
		pM95M01ReadTrx->dataLen= (uint16_t)(_logCount- _noOfLogsInRAM)* sizeof(DEVICELOG_Log_t);
		pM95M01ReadTrx->dataAddress= (_logIndex* sizeof(DEVICELOG_Log_t));

	    return M95M01_Enqueue(_trx );
	}
	else/* all logs still in RAM */
	{
		for(int i= 0; i< _logCount; i++)
		{
			_logBuf[i]= ulLogsInRAM[(_logIndex- ulLogsInEEPROMCeilingIndex)+ i];
		}

		pM95M01ReadTrx->status= M95M01_STATUS_SUCCESS;
		pM95M01ReadTrx->transactionInProgress= false;
		pM95M01ReadTrx->transactionCompleted= true;

		return SUCCESS;
	}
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
	if(RTCALARM_A_GetTick()>= ulNextTick)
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
	if((false== eM95M01AppTrx.transactionInQueue)&& (false== eM95M01AppTrx.transactionInProgress))
	{
		DEVICELOG_Construct(&eDeviceLog);
		if(SUCCESS== DEVICELOG_WriteLog(&eM95M01AppTrx, eDeviceLog))/*successfully queued*/
		{
			ulLogCount+= 1;
			ulPeriodicLogCount+= 1;

			ulNextTick+= ulTickSize;
		}
	}
}

static void DEVICELOG_TamperLogTask(void)
{
	uint8_t _currStatusCode= SENSORS_GetStatusCode();
	if(_currStatusCode> ucPrevStatusCode)/*only care for new flag set, not cleared*/
	{
		if((false== eM95M01AppTrx.transactionInQueue)&& (false== eM95M01AppTrx.transactionInProgress))
		{
			DEVICELOG_Construct(&eDeviceLog);
			if(SUCCESS== DEVICELOG_WriteLog(&eM95M01AppTrx, eDeviceLog))/*successfully queued*/
			{
				ulLogCount+= 1;
				ulTamperLogCount+= 1;

				ucPrevStatusCode= _currStatusCode;
			}
		}
	}
}

void DEVICELOG_Init(void)
{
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

		if((true== pM95M01WriteTrx->transactionCompleted)&& (NULL!= pM95M01WriteTrx->TransactionCompletedCb))
		{
			pM95M01WriteTrx->TransactionCompletedCb();
			pM95M01WriteTrx= &eNoTrx;
		}

		if((true== pM95M01ReadTrx->transactionCompleted)&& (NULL!= pM95M01ReadTrx->TransactionCompletedCb))
		{
			pM95M01ReadTrx->TransactionCompletedCb();
			pM95M01WriteTrx= &eNoTrx;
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
