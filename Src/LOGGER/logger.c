///*
// * logger.c
// *
// *  Created on: 13 Jan 2021
// *      Author: muhammad.ahmad@georgekent.net
// */
//
//#include "logger.h"
//#include "m95m01.h"
//
//LOGGER_TransactionTypeDef		eNoTrx= {
//												.transactionType= TRANSACTION_TYPE_READ,
//												.logBuffer= NULL,
//												.logIndex= 0,
//												.logCount= 0,
//												.transactionInProgress= false,
//												.transactionStatusOK= false,
//												.TransactionCompletedCb= NULL,
//											};
//LOGGER_TransactionTypeDef 		*eLoggerTrxQueue[CFG_LOGGER_MAX_TRX_QUEUE];
//LOGGER_TransactionTypeDef 		*eCurrentLoggerTrx= &eNoTrx;
//LOGGER_TransactionTypeDef	 	eWriteLogTrx= {
//														.transactionType= TRANSACTION_TYPE_WRITE,
//														.TransactionCompletedCb= NULL,
//												  };
//uint8_t 						ucLoggerTrxQueueDepth= 0;
//uint8_t 						ucLoggerTrxDequeueIndex= 0;
//
//uint8_t LOGGER_QueueDepth(void)
//{
//	return ucLoggerTrxQueueDepth;
//}
//
//ErrorStatus LOGGER_Enqueue(LOGGER_TransactionTypeDef *_trx)
//{
//	/*TODO: boundary check for logs - so far logs task has no error checking :(*/
//	if(CFG_LOGGER_MAX_TRX_QUEUE!= ucLoggerTrxQueueDepth)
//	{
//		_trx->transactionInQueue= true;
//		_trx->transactionInProgress= false;
//		_trx->transactionStatusOK= false;
//		_trx->transactionCompleted= false;
//		eLoggerTrxQueue[(ucLoggerTrxDequeueIndex+ ucLoggerTrxQueueDepth)% CFG_LOGGER_MAX_TRX_QUEUE]= _trx;
//		ucLoggerTrxQueueDepth++;
//		return SUCCESS;
//	}
//
//	return ERROR;
//}
//
//LOGGER_TransactionTypeDef *LOGGER_Dequeue(void)
//{
//	LOGGER_TransactionTypeDef *_trx= NULL;
//	if(0!= ucLoggerTrxQueueDepth)
//	{
//		_trx= eLoggerTrxQueue[ucLoggerTrxDequeueIndex];
//		_trx->transactionInQueue= false;
//		ucLoggerTrxQueueDepth--;
//		ucLoggerTrxDequeueIndex= (ucLoggerTrxDequeueIndex+ 1)% CFG_LOGGER_MAX_TRX_QUEUE;
//	}
//	return _trx;
//}
//
//void LOGGER_Init(void)
//{
//	M95M01_Init();
//
//	if(true== config.log.contextSaved)
//	{	/*miu was just bank switched(fw update)/rebooted*/
//
//#if ENABLE_WRITING_LOG_TO_RAM == 0
//
//		//config.log.meter.logsInRamCount= 0;/*bugfix buffer overflow when before firmware update didnt support writing to RAM*/
//		//config.log.radio.logsInRamCount= 0;
//
//		/*bugfix rubbish log when before firmware update didnt support writing to RAM*/
//		/*bugfix buffer overflow when before firmware update didnt support writing to RAM*/
//		if(0!= config.log.meter.logsInRamCount)
//		{
//			config.log.meter.logsInEEPROMCeilingIndex+= config.log.meter.logsInRamCount;//(EEPROM_PAGE_SIZE/ sizeof(METER_LOG_LogTypeDef));
//			config.log.meter.logsInEEPROMFloorIndex= ((config.log.meter.logsInEEPROMCeilingIndex> METER_LOG_MAX_LOGS_IN_EEPROM)? config.log.meter.logsInEEPROMCeilingIndex- METER_LOG_MAX_LOGS_IN_EEPROM: 0);
//			config.log.meter.currentEEPROMAddress= (config.log.meter.currentEEPROMAddress+ (config.log.meter.logsInRamCount* sizeof(METER_LOG_LogTypeDef))); /*overflow is automatically rollover in eeprom job*/
//			config.log.meter.logsInRamCount= 0;
//		}
//
//		/*bugfix rubbish log when before firmware update didnt support writing to RAM*/
//		/*bugfix buffer overflow when before firmware update didnt support writing to RAM*/
//		if(0!= config.log.radio.logsInRamCount)
//		{
//			config.log.radio.logsInEEPROMCeilingIndex+= config.log.radio.logsInRamCount;//(EEPROM_PAGE_SIZE/ sizeof(RADIO_LOG_LogTypeDef));
//			config.log.radio.logsInEEPROMFloorIndex= ((config.log.radio.logsInEEPROMCeilingIndex> RADIO_LOG_MAX_LOGS_IN_EEPROM)? config.log.radio.logsInEEPROMCeilingIndex- RADIO_LOG_MAX_LOGS_IN_EEPROM: 0);
//			config.log.radio.currentEEPROMAddress= (config.log.radio.currentEEPROMAddress+ 	(config.log.radio.logsInRamCount* sizeof(RADIO_LOG_LogTypeDef))); /*overflow is automatically rollover in eeprom job*/
//			config.log.radio.logsInRamCount= 0;
//		}
//#endif
//		LOGGER_RestoreContext();
//
//		config.log.contextSaved= false;
//		if(true== config.log.logIsConfigured)
//		{
//			LOGGER_ConfigureLogTickStart(true, true);
//		}
//	}
//	else
//	{	/*miu was just reset*/
//
//		/*check if eeprom is ok*/
//		/*this check is particularly for production test. Only check once when turned on.*/
//		bLoggerIsFunctional= (SUCCESS== LOGGER_Test())? true: false;
//
//		config.log.meter.currIndex= 0;
//		config.log.meter.currentEEPROMAddress= 0;
//		config.log.meter.logsInRamCount= 0;
//		config.log.meter.logsInEEPROMFloorIndex= 0;
//		config.log.meter.logsInEEPROMCeilingIndex= 0;
//
//		config.log.radio.currIndex= 0;
//		config.log.radio.currentEEPROMAddress= 0;
//		config.log.radio.logsInRamCount= 0;
//		config.log.radio.logsInEEPROMFloorIndex= 0;
//		config.log.radio.logsInEEPROMCeilingIndex= 0;
//
//		config.log.logIsConfigured= false;
//	}
//}
//
//void LOGGER_ConfigureLogTickStart(bool _startNow, bool _contextSaved)
//{
//	if(true== _contextSaved)
//	{
//		/*typically case after reboot/bank switched(context is saved*/
//		RTC_EnableLogTick(config.log.tickType, config.log.tickMarker);
//		config.log.nextLogTick= RTC_GetLogTick()+ 0x01;/*start immediately*/
//		bWaitForStartTick= false;
//	}
//	else
//	{
//		if(
//			(true== _startNow)
//			||(
//				(0xFF== config.log.tickMarker.date)&& (0xFF== config.log.tickMarker.hour)
//				&&(0xFF== config.log.tickMarker.minute)&& (0xFF== config.log.tickMarker.second)
//			  )
//		  )
//		{
//			UTILI_WaitRTCSync();/*wait for sync*/
//			config.log.tickMarker.date= LL_RTC_DATE_GetDay(RTC);
//			config.log.tickMarker.hour= LL_RTC_TIME_GetHour(RTC);
//			config.log.tickMarker.minute= LL_RTC_TIME_GetMinute(RTC);
//			config.log.tickMarker.second= LL_RTC_TIME_GetSecond(RTC);
//
//			RTC_EnableLogTick(config.log.tickType, config.log.tickMarker);
//			config.log.nextLogTick= RTC_GetLogTick()+ 0x01;/*start immediately*/
//			bWaitForStartTick= false;
//		}
//		else
//		{
//			if((0xFF== config.log.tickMarker.minute)&& (0xFF== config.log.tickMarker.hour)&& (0xFF== config.log.tickMarker.date))
//			{
//				RTC_EnableLogTick(Minute, config.log.tickMarker);/*use Minute to wait for /ss start datetime.*/
//			}
//			else if((0xFF== config.log.tickMarker.hour)&& (0xFF== config.log.tickMarker.date))
//			{
//				RTC_EnableLogTick(Hour, config.log.tickMarker);/*use Hour to wait for mm/ss start datetime.*/
//			}
//			else if(0xFF== config.log.tickMarker.date)
//			{
//				RTC_EnableLogTick(Day, config.log.tickMarker);/*use Day to wait for hh/mm/ss start datetime.*/
//			}
//			else
//			{
//				RTC_EnableLogTick(Month, config.log.tickMarker);/*use Month to wait for dd hh/mm/ss start datetime.*/
//			}
//			config.log.nextLogTick= RTC_GetLogTick()+ 0x01;
//			bWaitForStartTick= true;
//		}
//	}
//
//	config.log.logIsConfigured= true;
//}
//
//bool LOGGER_LogIsConfigured(void)
//{
//	return config.log.logIsConfigured;
//}
//
//void LOGGER_RefactorSecondsTick(uint32_t _secondsTick)
//{
//	//TODO: month is not constant, how to support month?
//	if(0== (_secondsTick% (60* 60* 24)))/*day*/
//	{
//		config.log.tickType= Day;
//		config.log.logTickValue= (_secondsTick/ (60* 60* 24));
//	}
//	else if(0== (_secondsTick% (60* 60)))/*hour*/
//	{
//		config.log.tickType= Hour;
//		config.log.logTickValue= (_secondsTick/ (60* 60));
//	}
//	else if(0== (_secondsTick% (60)))/*minute*/
//	{
//		config.log.tickType= Minute;
//		config.log.logTickValue= (_secondsTick/ 60);
//	}
//	else
//	{
//		config.log.tickType= Second;
//		config.log.logTickValue= _secondsTick;/*not quantifiable but other units, use seconds*/
//	}
//}
//
//uint32_t LOGGER_TickInSeconds(RTC_TickTypeTypeDef _tickType, uint32_t _tickValue)
//{
//	switch(_tickType)
//	{
//		case Second:
//			return _tickValue;
//		case Minute:
//			return 60* _tickValue;
//		case Hour:
//			return 60* 60* _tickValue;
//		case Day:
//			return 60* 60* 24* _tickValue;
//		case Month:
//			return 60* 60* 24* 30* _tickValue;
//	}
//
//	return 0;
//}
//
//RTC_TickTypeTypeDef LOGGER_GetLogTickType(void)
//{
//	return config.log.tickType;
//}
//
//uint32_t LOGGER_GetLogTickValue(void)
//{
//	return config.log.logTickValue;
//}
//
//bool LOGGER_GetWaitForStartTickFlag(void)
//{
//	return bWaitForStartTick;
//}
//
//void LOGGER_SetWaitForStartTickFlag(bool _wait)
//{
//	bWaitForStartTick= true;
//}
//
//uint32_t LOGGER_GetStatusChangedLogCount(void)
//{
//	return ulStatusChangedLogCount;
//}
//
//void LOGGER_DoRadio(void)
//{
//	bDoRadioLog= true;
//}
//
//void LOGGER_App_Meter_PeriodicLog(void)
//{
//	/*APP 1.a: SCHEDULED LOG*/
//	if(RTC_GetLogTick()>= config.log.nextLogTick)
//	{
//		if(true== bWaitForStartTick)/*at this point start tick has already arrived*/
//		{
//			RTC_EnableLogTick(config.log.tickType, config.log.tickMarker);
//			bWaitForStartTick= false;
//		}
//
//		if((false== eWriteLogTrx.transactionInQueue) && (false== eWriteLogTrx.transactionInProgress))
//		{
//			METER_LOG_Construct(&eMeterLog);
//			eWriteLogTrx.logType= LOG_TYPE_METER;
//			eWriteLogTrx.logBuffer= (uint8_t *)&eMeterLog;
//			if(SUCCESS== LOGGER_Enqueue(&eWriteLogTrx))/*successfully queued*/
//			{
//				config.log.meter.currIndex++;
//				config.log.nextLogTick+= config.log.logTickValue;
//#if ENABLE_ACCELERATED_TEST == 1
//				/*every log is an hour*/
//				RTC_UpdateTime(
//						LL_RTC_DATE_GetDay(RTC),
//						LL_RTC_DATE_GetMonth(RTC),
//						LL_RTC_DATE_GetYear(RTC),
//						LL_RTC_TIME_GetHour(RTC),
//						UTILI_BinToBCD(59),
//						UTILI_BinToBCD(59));
//#endif
//			}
//		}
//	}
//}
//
//void LOGGER_App_Meter_TamperedLog(void)
//{
//	/*APP 1.b: TAMPERED CAUSED LOG*/
//	uint8_t _currStatusCode= SENSORS_GetStatusCode();
//	if((false== bWaitForStartTick)&& (_currStatusCode!= ucPrevStatusCode))/*in case of tampering*/
//	{
//		if((false== eWriteLogTrx.transactionInQueue) && (false== eWriteLogTrx.transactionInProgress))
//		{
//			if(_currStatusCode> ucPrevStatusCode)/*only care for new flag set, not cleared*/
//			{
//				METER_LOG_Construct(&eMeterLog);
//				eWriteLogTrx.logType= LOG_TYPE_METER;
//				eWriteLogTrx.logBuffer= (uint8_t *)&eMeterLog;
//				if(SUCCESS== LOGGER_Enqueue(&eWriteLogTrx))/*successfully queued*/
//				{
//					bIsTamperLog= true;
//					ucPrevStatusCode= _currStatusCode;
//					config.log.meter.currIndex++;
//					ulStatusChangedLogCount++;
//				}
//			}
//			else
//			{
//				ucPrevStatusCode= _currStatusCode;
//			}
//		}
//	}
//}
//
//void LOGGER_App_Radio(void)
//{
//#ifdef NBIOT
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
//#endif
//}
//
//ErrorStatus LOGGER_Test(void)
//{
//	/*call this only once before program start to check eeprom*/
//	LOGGER_TransactionTypeDef _trx;
//	uint8_t _logBufferDefault[16];
//	uint8_t _logBufferWrite[16];
//	uint8_t _logBufferRead[16];
//
//
//	/*1. read default data*/
//	_trx.logIndex= 0;
//	_trx.logCount= 1;
//	_trx.logType= LOG_TYPE_METER;
//	_trx.isWriteTransaction= 	false;
//	_trx.logBuffer= 			_logBufferDefault;
//	_trx.TransactionCompletedCb= NULL;
//	LOGGER_Enqueue(&_trx);
//	while(false== _trx.transactionCompleted)
//	{
//		LOGGER_Task();/*sue me for doing this here :p*/
//	}
//
//	/*2. set and write sample data*/
//	memset(_logBufferWrite, 0xBB, 16);/*sample data*/
//	_trx.isWriteTransaction= 	true;
//	_trx.logBuffer= 			_logBufferWrite;
//	LOGGER_Enqueue(&_trx);
//	while(false== _trx.transactionCompleted)
//	{
//		LOGGER_Task();/*sue me for doing this here :p*/
//	}
//
//	/*3. read back and compare*/
//	_trx.isWriteTransaction= 	false;
//	_trx.logBuffer= 			_logBufferRead;
//	LOGGER_Enqueue(&_trx);
//	while(false== _trx.transactionCompleted)
//	{
//		LOGGER_Task();/*sue me for doing this here :p*/
//	}
//	for(int i= 0; i<16; i++)
//	{
//		if(_logBufferRead[i]!= _logBufferWrite[i])
//		{
//			return ERROR;
//		}
//	}
//
//	/*4. write back default data*/
//	_trx.isWriteTransaction= 	true;
//	_trx.logBuffer= 			_logBufferDefault;
//	LOGGER_Enqueue(&_trx);
//	while(false== _trx.transactionCompleted)
//	{
//		LOGGER_Task();/*sue me for doing this here :p*/
//	}
//
//	return SUCCESS;
//}
//
//void LOGGER_SaveContext(void)
//{
//	METER_LOG_SaveContext();
//#ifdef NBIOT
//	RADIO_LOG_SaveContext();
//#endif
//}
//
//void LOGGER_RestoreContext(void)
//{
//	METER_LOG_RestoreContext();
//#ifdef NBIOT
//	RADIO_LOG_RestoreContext();
//#endif
//}
//
//uint8_t LOGGER_Status(void)
//{
//	return (true== bLoggerIsFunctional)? 1: 0;
//}
//
//void LOGGER_Task(void)
//{
//	/*THIS PART IS THE TASK IT SELF*/
//	//METER_LOG_Test();
//	EEPROM_Job();
//	EEPROM_Job_Status _EEPROMJobStatus= EEPROM_GetJobStatus();
//    if(EEPROM_STATUS_BUSY== _EEPROMJobStatus)
//    {
//        return;
//    }
//    else
//    {
//		if(true== eCurrentLoggerTrx->transactionInProgress)
//		{
//			eCurrentLoggerTrx->transactionInProgress= false;
//			eCurrentLoggerTrx->transactionStatusOK= (EEPROM_STATUS_SUCCESS== _EEPROMJobStatus)? true: false;
//			eCurrentLoggerTrx->transactionCompleted= true;
//			if(NULL!= eCurrentLoggerTrx->TransactionCompletedCb)
//			{
//				eCurrentLoggerTrx->TransactionCompletedCb();
//			}
//			eCurrentLoggerTrx= &eNoTrx;
//		}
//    }
//
//    if(true== config.log.logIsConfigured)
//    {
//    	LOGGER_App_Meter_PeriodicLog();
//    	if(true== config.log.enableAdHocMeterAlarm)
//    	{
//        	LOGGER_App_Meter_TamperedLog();
//    	}
//    	LOGGER_App_Radio();
//    }
//
//	/*READ/WRITE REQUEST FROM APP/OTHER TASK*/
//    if((0!= LOGGER_QueueDepth())
//    	&& (false== eCurrentLoggerTrx->transactionInProgress))
//    {
//    	eCurrentLoggerTrx= LOGGER_Dequeue();
//    	switch(eCurrentLoggerTrx->logType)
//    	{
//    		case LOG_TYPE_METER:
//    	    	if(true== eCurrentLoggerTrx->isWriteTransaction)
//    	    	{
//    	    		METER_LOG_Write(*((METER_LOG_LogTypeDef *)(eCurrentLoggerTrx->logBuffer)));
//    	    	}
//    	    	else
//    	    	{
//    	    		METER_LOG_ReadLog(eCurrentLoggerTrx->logIndex , eCurrentLoggerTrx->logCount, (METER_LOG_LogTypeDef *)(eCurrentLoggerTrx->logBuffer));
//    	    	}
//    			break;
//
//#ifdef NBIOT
//    		case LOG_TYPE_RADIO:
//    	    	if(true== eCurrentLoggerTrx->isWriteTransaction)
//    	    	{
//    	    		RADIO_LOG_Write((*(RADIO_LOG_LogTypeDef *)(eCurrentLoggerTrx->logBuffer)));
//    	    	}
//    	    	else
//    	    	{
//    	    		RADIO_LOG_ReadLog(eCurrentLoggerTrx->logIndex , eCurrentLoggerTrx->logCount, (RADIO_LOG_LogTypeDef *)(eCurrentLoggerTrx->logBuffer));
//    	    	}
//    			break;
//#endif
//
//    		default:
//    			MGT_FailsaveReboot();
//    			break;
//    	}
//    	eCurrentLoggerTrx->transactionInProgress= true;
//    }
//}
//
//TaskState_TypeDef LOGGER_TaskState(void)
//{
//	return EEPROM_GetJobState();
//}
