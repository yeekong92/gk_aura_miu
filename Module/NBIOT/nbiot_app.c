/*
 * nbiot_app.c
 *
 *  Created on: 5 Aug 2018
 *      Author: muhammad.ahmad@georgekent.net
 */
#include "nbiot_app.h"
//#include "crypto.h"
//#include "logger.h"
#include "rtc.h"
//#include "configuration.h"
#include "nbiot.h"
//#include "nbiot_mgt.h"
//#include "nbiot_packet.h"
//#include "nbiot_util.h"
#include "mgt.h"
//#include "msg.h"
//#include "sensors.h"
#include "ioctrl.h"
#include "utili.h"
#include "printf.h"

uint8_t pucNbiotPayloadBuf[NBIOT_APP_PAYLOAD_BUF_SIZE];
uint8_t pucNbiotLogsBuf[NBIOT_APP_LOG_BUF_SIZE];
uint8_t pucNbiotMsgBuf[NBIOT_APP_MSG_BUF_SIZE];

NBIOT_APP_Type_TypeDef 		appType;
NBIOT_APP_States_TypeDef	appState;
uint32_t totalLogs;
uint32_t logsToTransmit;
bool fotaIsOngoing= false;
bool fotaDoRetry= false;
bool fotaGetPacketRetry= false;
NBIOT_APP_States_TypeDef fotaRetryState;
uint32_t fotaRetryMarker;
uint32_t fotaPacketIndex= 0;
bool keyExchangeIsDue= true;/*initially we need to exchange key with server first*/
bool registerIsDue= true;/*initially we do flush all report and to get configuration(time, log&trx ticks, new firmware etc)*/
bool reportingIsDue= false;
bool fotaCheckIsDue= false;
bool forceReport= false;
bool nbiotShutdownIsDue= false;
bool networkScanInProgress= false;
char fotaFwVerString[6]= {0};
uint16_t fotaMsgIteration;
bool fotaMsgIterationHasFailed;
uint16_t fotaTotalPacket;
uint16_t fotaCurrPacket;
uint16_t fotaChecksum;
uint32_t fotaTotalBytes;
bool requestSent= false;
bool deviceIsRegistered= false;
bool keyExchangeDone= false;

NBIOT_TransactionTypeDef eNbiotTrx;
//LOGGER_TransactionTypeDef 	eMeterLogTrx;
uint8_t ucRssi= 99;
NBIOT_TrxNuestatsTypeDef eNeustats;
uint8_t ucRetryGranted= 0;
uint8_t ucEEPROMRetryGranted= 0;
uint8_t ucPreviousStatusCode= 0;

uint8_t *msgReplyPtr= NULL;
uint32_t msgReplyLen= 0;

//static uint32_t uwTimeoutValue= 0;
//
//void NBIOT_APP_SetTimeout(uint16_t _seconds)
//{
//    uwTimeoutValue= RTC_GetSecondsTick()+ _seconds;
//    RTC_RequestSecondsTick(_seconds);
//}
//
//bool NBIOT_APP_IsTimeout(void)
//{
//    if(uwTimeoutValue<= RTC_GetSecondsTick())
//    {
//        return true;
//    }
//
//    return false;
//}


static uint32_t ulTimeoutTimestampA= 0;
static uint32_t ulTimeoutPeriodA= 0;
static uint32_t ulTimeoutTimestampB= 0;
static uint32_t ulTimeoutPeriodB= 0;

void NBIOT_APP_SetTimeout(uint8_t _timeoutIndex, uint32_t _seconds)
{
	if(_timeoutIndex== 0)
	{
		ulTimeoutTimestampA= UTILI_sTimeStamp();
		ulTimeoutPeriodA= _seconds;
		(void)UTILI_sIsTimeout(ulTimeoutTimestampA, ulTimeoutPeriodA);/*dummy call to start the timer if not started*/
	}
	else if(_timeoutIndex== 1)
	{
		ulTimeoutTimestampB= UTILI_sTimeStamp();
		ulTimeoutPeriodB= _seconds;
		(void)UTILI_sIsTimeout(ulTimeoutTimestampB, ulTimeoutPeriodB);/*dummy call to start the timer if not started*/
	}
	return;
}

bool NBIOT_APP_IsTimeout(uint8_t _timeoutIndex)
{
	if(_timeoutIndex== 0)
	{
		return UTILI_sIsTimeout(ulTimeoutTimestampA, ulTimeoutPeriodA);
	}
	else if(_timeoutIndex== 1)
	{
		return UTILI_sIsTimeout(ulTimeoutTimestampB, ulTimeoutPeriodB);
	}
	return true;
}

void NBIOT_APP_Init(void)
{
//	//config.nbiot.nextTransmissionTick= config.nbiot.transmissionTickValue;
//	config.nbiot.nextTransmissionTick= RTC_GetLogTick()+ 0x01;/*start immediately like log*/
//	config.nbiot.transmitIndex= config.nbiot.transmissionTickValue;
//
//	if(false== config.nbiot.contextSaved)
//	{
//		config.nbiot.transmittedLogs= 0;
//		config.nbiot.transmitAttempted= 0;
//		config.nbiot.transmitFailed= 0;
//		config.nbiot.attachCount= 0;
//		config.nbiot.disattachCount= 0;
//	}
//	else
//	{
//		if(config.nbiot.transmittedLogs> METER_LOG_GetCurrentIndex())
//		{
//			config.nbiot.transmittedLogs= METER_LOG_GetCurrentIndex(); /*sync. just in case*/
//		}
//
//		config.nbiot.contextSaved= false;
//	}
}

void NBIOT_APP_SaveContext(void)
{
//	config.nbiot.contextSaved= true;
//	NBIOT_SaveSaraN2Context();
}

ErrorStatus NBIOT_APP_NbiotTrx_Enqueue(NBIOT_TransactionTypeDef *_trx, NBIOT_TrxExchangeType _exchangeType,
		NBIOT_CoapExchangeType _coapExchangeType, char *_coapURI,
		uint8_t *_txBuffer, uint16_t _txLen, uint8_t *_rxBuffer, uint16_t _timeout)
{
#if ENABLE_NBIOT_UPKI == 1
	return NBIOT_MGT_EnqueueTrx(_trx, _exchangeType, _coapExchangeType, _coapURI, _txBuffer, _txLen, _rxBuffer, _timeout);
#endif

	_trx->exchangeType= _exchangeType;
	_trx->coapExchangeType= _coapExchangeType;
	_trx->coapURI= _coapURI;
	_trx->txBuffer= _txBuffer;
	_trx->txLen= _txLen;
	_trx->rxBuffer= _rxBuffer;
	_trx->timeout= _timeout;
	_trx->TransactionCompletedCb= NULL;

	return NBIOT_Enqueue(_trx);
}

//ErrorStatus NBIOT_APP_LoggerTrx_Enqueue(LOGGER_TransactionTypeDef *_trx, LOGGER_LogType _logType,
//		uint8_t *_logBuffer, uint32_t _logIndex, uint32_t _logCount )
//{
//	_trx->logType= _logType;
//	_trx->isWriteTransaction= false;
//	_trx->logBuffer= _logBuffer;
//	_trx->logIndex= _logIndex;
//	_trx->logCount= _logCount;
//	_trx->TransactionCompletedCb= NULL;
//
//	return LOGGER_Enqueue(_trx);
//}

void NBIOT_App_RequestRegister(void)
{
	deviceIsRegistered= false;
	registerIsDue= true;
}

void NBIOT_App_RequestFOTACheck(void)
{
	fotaCheckIsDue= true;
}

uint32_t NBIOT_APP_SecondsUntilStartTime(uint32_t _startTime)
{
	__IO uint32_t _currentTime= LL_RTC_TIME_Get(RTC);
	uint32_t _startTimeAdjusted= _startTime;

	if(_currentTime> _startTime)
	{
		_startTimeAdjusted= UTILI_BCDAddition(_startTime, 0x00240000);
	}

	uint32_t _startTimeAdjustedInSeconds=
			(
			  (UTILI_BCDToBin((uint8_t)(_startTimeAdjusted>> 16))* 3600)
			+ (UTILI_BCDToBin((uint8_t)(_startTimeAdjusted>>  8))* 60)
			+ (UTILI_BCDToBin((uint8_t)(_startTimeAdjusted>>  0))* 1)
			);

	uint32_t _currentTimeInSeconds=
			(
			  (UTILI_BCDToBin((uint8_t)(_currentTime>> 16))* 3600)
			+ (UTILI_BCDToBin((uint8_t)(_currentTime>>  8))* 60)
			+ (UTILI_BCDToBin((uint8_t)(_currentTime>>  0))* 1)
			);

	return _startTimeAdjustedInSeconds- _currentTimeInSeconds;
}

void NBIOT_APP_Task(void)
{
	static uint32_t _statusChangedLogCount= 0;
	//uint32_t _logTick= RTC_GetLogTick();
	static bool _startTimeCountdownIsSet= false;
	static uint32_t _startTime= 0;
	static uint32_t _idlePeriod= 0;

//	if(NBIOT_APP_DEAD== appType)
//	{
//		/*do we allow re-incarnation?*/
//		return;
//	}
//
//	if(false== LOGGER_LogIsConfigured())/*only runs when user has configured log, this to avoid searching network when not necessary*/
//	{
//		return;
//	}
//
//
//	/*this to allow changing on the fly*/
//	 if(_startTime!= config.nbiot.startTime)
//	 {
//		 _startTime= config.nbiot.startTime;
//		 _startTimeCountdownIsSet= false;
//	 }
//	 if(_idlePeriod!= config.nbiot.idlePeriod)
//	 {
//		 _idlePeriod= config.nbiot.idlePeriod;
//		 NBIOT_APP_SetTimeout(0, _idlePeriod* 60);/*change timer on the fly would run the transmit time, fix in the future*/
//	 }
//	/*end*/
//	if(true== config.nbiot.useStartTime)/*use startTime method to schedule reporting*/
//	{
//		if(false== LOGGER_GetWaitForStartTickFlag())
//		{
//
//			if(false== _startTimeCountdownIsSet)
//			{
//				_startTimeCountdownIsSet= true;
//				NBIOT_APP_SetTimeout(0, NBIOT_APP_SecondsUntilStartTime(_startTime));
//			}
//			else if(NBIOT_APP_IsTimeout(0))
//			{
//				/*due diligent to ensure we transmit LATEST logs*/
//				LOGGER_Task();/*need this to get updated log queue*/
//				if((0== LOGGER_QueueDepth())&& (false== LOGGER_IsBusy()))/*LOGGER_IsBusy check cos we don't want to transmit when writing to eeprom*/
//				{
//					NBIOT_APP_SetTimeout(0, _idlePeriod* 60);/*this might run, improve in the future as i don't have time now.*/
//					reportingIsDue= true;
//				}
//			}
//		}
//	}
//	else /*use tick method to schedule reporting*/
//	{
//		if((false== LOGGER_GetWaitForStartTickFlag())&& (_logTick>= config.nbiot.nextTransmissionTick))
//		{
//			/*due diligent to ensure we transmit LATEST logs*/
//			LOGGER_Task();/*need this to get updated log queue*/
//			if((0== LOGGER_QueueDepth())&& (false== LOGGER_IsBusy()))/*LOGGER_IsBusy check cos we don't want to transmit when writing to eeprom*/
//			{
//				/*if no log is being processed we start transmit sequence*/
//				config.nbiot.nextTransmissionTick+= config.nbiot.transmissionTickValue;
//				reportingIsDue= true;
//			}
//		}
//	}
//
//	if(true== config.nbiot.transmitAdHocMeterAlarm)
//	{
//		if(_statusChangedLogCount< LOGGER_GetStatusChangedLogCount())/*statuscode changed, emergency transmission.*/
//		{
//			_statusChangedLogCount= LOGGER_GetStatusChangedLogCount();
//			reportingIsDue= true;
//	#if ENABLE_NBIOT_SHUTDOWN_LOW_BATT == 1
//			if(0!= (0x08& SENSORS_GetStatusCode()))/*check if battery has been flagged low*///if(true== SENSORS_VBattSensor_IsLow())
//			{
//				nbiotShutdownIsDue = true;
//			}
//	#endif
//		}
//	}
//
//	if((0!= MSG_Msg_Depth())&& (Nbiot_MsgReply_SubTaskId== MSG_Msg_TaskId_Peek()))/*FOTA app also use MSG task, but use Nbiot_TaskId instead*/
//	{
//		MSG_TypeDef _nbiotReplyMsg= MSG_Msg_Dequeue();/*consume queue, cos if not will miu wont be a ble to sleep*/
//		msgReplyPtr= _nbiotReplyMsg.buffer;/*this buffer is exclusive to MsgReply */
//		msgReplyLen= _nbiotReplyMsg.bufferLen;
//	}

	switch(appType)
	{
		case NBIOT_APP_IDLE:
			if(false== NBIOT_TransmissionIsReady())/*sara is disabled*/
			{
				if(false== networkScanInProgress)/*by default radio is disable, we have to initiate network scan*/
				{
//					if(true== LOGGER_LogIsConfigured())/*only turn on when user has configured log*/
//					{
//						/*and only when there is transmission need to be done*/
//						if(
//								((Coap== config.nbiot.exchangeType)&&	((true== registerIsDue)/*|| (true== fotaCheckIsDue)*/))/*FOTA check doesn't get to turn on network cos we cannot turn it off if network down*/
//								|| ((true== reportingIsDue)|| (true== forceReport))
//						  )
						{
							NBIOT_Enable(true);
							networkScanInProgress= true;
//						}
					}
				}
				else /*networkScanInProgress in progress*/
				{
					if(false== NBIOT_IsEnable())/*but already failed*/
					{
						networkScanInProgress= false;
						registerIsDue= reportingIsDue= false;/*no problem to set these 2 flags to false since there is a checking*/
						/*fotaCheckIsDue= */forceReport= false;/*these 2s need some revision - fota check is instructed from server, thus cannot simply set to false.*/
					}
				}
				break;
			}

			if(true== networkScanInProgress)
			{
				networkScanInProgress= false;/*at this point sara-n2 already connected to network*/
			}

//#ifdef NBIOT_ENCRYPT
//			if((Coap== config.nbiot.exchangeType)&& (false== keyExchangeDone))
//			{
//				if(true== keyExchangeIsDue)
//				{
//					keyExchangeIsDue= false;
//					appType= NBIOT_APP_KEYEXCHANGE;
//					appState= NBIOT_APP_KEYEXCHANGE_STATE_PREPARING;
//					break;
//				}
//				else if((true== registerIsDue)|| (true== reportingIsDue)|| (true== forceReport)|| (true== fotaCheckIsDue))
//				{
//					registerIsDue= reportingIsDue= forceReport= fotaCheckIsDue= false;
//					appType= NBIOT_APP_KEYEXCHANGE;
//					appState= NBIOT_APP_KEYEXCHANGE_STATE_PREPARING;
//					break;
//				}
//			}
//#endif
//			if((Coap== config.nbiot.exchangeType)&& (false== deviceIsRegistered))
//			{
//				if(true== registerIsDue)
//				{
//					registerIsDue= false;
//					appType= NBIOT_APP_REGISTER;
//					appState= NBIOT_APP_REGISTER_STATE_PREPARING_1;
//					break;
//				}
//				else if((true== reportingIsDue)|| (true== forceReport)|| (true== fotaCheckIsDue))
//				{
//					reportingIsDue= forceReport= fotaCheckIsDue= false;
//					appType= NBIOT_APP_REGISTER;
//					appState= NBIOT_APP_REGISTER_STATE_PREPARING_1;
//					break;
//				}
//			}
//
//			if(true== reportingIsDue)
//			{
//				reportingIsDue= false;
//
//				if(config.nbiot.transmittedLogs< METER_LOG_GetEEPROMLogsFloorIndex())/*adjust to minimum offset(this happen when log in EEPROM hit more than maximum)*/
//				{
//					config.nbiot.transmittedLogs= METER_LOG_GetEEPROMLogsFloorIndex();
//				}
//				if(0< (METER_LOG_GetCurrentIndex()- config.nbiot.transmittedLogs))/*if there are logs to be transmitted*/
//				{
//					totalLogs= METER_LOG_GetCurrentIndex()- config.nbiot.transmittedLogs;
//					appType= NBIOT_APP_REPORTING;
//					appState= NBIOT_APP_REPORTING_STATE_PREPARING_1;
//				}
//			}
//			else if(true== forceReport)
//			{
//				totalLogs= 1;
//				appType= NBIOT_APP_REPORTING;
//				appState= NBIOT_APP_REPORTING_STATE_PREPARING_1;
//			}
//			else if(NULL!= msgReplyPtr)/*got reply that need to be send*/
//			{
//				appType= NBIOT_APP_MSGREPLY;
//				appState= NBIOT_APP_MSGREPLY_STATE_TRANSMIT;
//			}
//			else if((Coap== config.nbiot.exchangeType)&& (true== fotaCheckIsDue))
//			{
//				fotaCheckIsDue= false;
//
//				if(true== fotaDoRetry)
//				{
//					fotaDoRetry= false;
//				}
//
//				if((false== fotaIsOngoing)
//					&&(false== MGT_RebootRequested()))
//				{
//					appType= NBIOT_APP_FOTA;
//					appState= NBIOT_APP_FOTA_STATE_GET_VERSION;
//					requestSent= false;
//				}
//			}
//			else if((Coap== config.nbiot.exchangeType)&& (true== fotaDoRetry))
//			{
//				/*if we are in the middle of fw update but failed halfway, we try to continue*/
//				if(fotaRetryMarker< config.nbiot.transmittedLogs) /*use this to schedule next reply(meaning we retry after any successful transmission*/
//				{
//					fotaDoRetry= false;
//					appType= NBIOT_APP_FOTA;
//					appState= fotaRetryState;
//				}
//			}
			break;
//#ifdef NBIOT_ENCRYPT
//		case NBIOT_APP_KEYEXCHANGE:
//			switch(appState)
//			{
//				case NBIOT_APP_KEYEXCHANGE_STATE_PREPARING:
//				case NBIOT_APP_KEYEXCHANGE_STATE_TRANSMIT:
////					ECCH_Init();
////					int32_t keySize;
////					//uint8_t pubKeyX[32];
////					//uint8_t pubKeyY[32];
////
////					if(SUCCESS== ECCH_GetPublicKey(E_ECC_POINT_COORDINATE_X, pubKeyX,  &keySize))
////					{
////						if(SUCCESS== ECCH_GetPublicKey(E_ECC_POINT_COORDINATE_Y, pubKeyY,  &keySize))
//						{
//							//ECCH_GetPrivateKey(priKey, &keySize);
//
//							uint8_t _publicKey64B[64];
//							if(SUCCESS== SECURE_ELEM_ECDH_GenerateKeyPair(_publicKey64B))
//							{
//								uint32_t _payloadLen= NBIOT_App_BuildKeyExchangePayload(pucNbiotPayloadBuf, _publicKey64B, _publicKey64B+ 32);
//
//								if(SUCCESS== NBIOT_APP_NbiotTrx_Enqueue(&eNbiotTrx, Trx_Coap, Coap_Post, config.info.coapKeyExchangeURI, pucNbiotPayloadBuf, _payloadLen, pucNbiotPayloadBuf, config.nbiot.transmissionTimeout))
//								{
//									appState= NBIOT_APP_KEYEXCHANGE_STATE_VALIDATE;
//									//config.nbiot.transmitAttempted++;
//								}
//							}
//						}
////					}
//					break;
//				case NBIOT_APP_KEYEXCHANGE_STATE_VALIDATE:
//					if(false== eNbiotTrx.transactionCompleted)
//					{
//						break;
//					}
//					if((true== eNbiotTrx.txSent)&& (true== eNbiotTrx.rxReceived))
//					{
//						uint16_t _checksum= 0xFF;
//						uint16_t _len= 0;
//
//						_len= /2;
//
//						if((64<= eNbiotTrx.rxLen)/*pubkeyX, pubkeyY*/)
//						{
////							int32_t serverKeySize= 32;
////							//uint8_t serverPubKeyX[32];
////							//uint8_t serverPubKeyY[32];
////
////							memcpy(serverPubKeyX, &eNbiotTrx.rxBuffer[1], 32);
////							memcpy(serverPubKeyY, &eNbiotTrx.rxBuffer[1+ 32], 32);
////							if(SUCCESS== ECCH_GetSessionKey(serverPubKeyX,  serverKeySize, serverPubKeyY,  serverKeySize, &config.misc.encKey, &config.misc.decKey))
//							uint8_t _serverPublicKey64B[64];
//							memcpy(_serverPublicKey64B, &eNbiotTrx.rxBuffer[1], 64);
//							if(SUCCESS== SECURE_ELEM_ECDH_DeriveAESKey(_serverPublicKey64B,  &config.misc.encKey, &config.misc.decKey))
//							{
//								uint8_t InputMessage[5]= "hello";
//								uint32_t InputMessageLength = 5;
//						        uint8_t *AES_Key= config.misc.encKey;
//						        uint32_t   KeyLength = 16;
//						        uint8_t IV[12] = {0};
//						        uint32_t   IVSize= 12;
//						        uint8_t *Header= config.info.imei;
//						        uint32_t   HeaderSize= 16;
//						        uint8_t   Tag[8];
//						        uint32_t   TagSize= 8;
//						        uint8_t   OutputMessage[16];
//						        uint8_t PlainText[16];
//
//								SECURE_ELEM_AESGCM_Encrypt(
//										InputMessage,
//								        InputMessageLength,
//								        AES_Key,
//								        KeyLength,
//								        IV,
//								        IVSize,
//								        Header,
//								        HeaderSize,
//								        Tag,
//								        TagSize,
//								        OutputMessage);
//
//								SECURE_ELEM_AESGCM_Decrypt(
//										OutputMessage,
//								        InputMessageLength,
//								        AES_Key,
//								        KeyLength,
//								        IV,
//								        IVSize,
//								        Header,
//								        HeaderSize,
//								        Tag,
//								        TagSize,
//										PlainText);
//
//								keyExchangeDone= true;
//								appType= NBIOT_APP_IDLE;
//								ucRetryGranted= NBIOT_MAX_TRX_RETRY;
//							}
//							else
//							{
//								/*errorneous ecc*/
//							}
//						}
//						else
//						{
//							/*errorneous reply*/
//						}
//					}
//					else/*erroneous transmission*/
//					{
//						if(false== NBIOT_NetworkIsRegistered())/*no operation if cereg failed when sara initiate transmit(inidicate network down)*/
//						{
//							appType= NBIOT_APP_IDLE;/*no more retry*/
//						}
//						else if(0== ucRetryGranted)
//						{
//							appType= NBIOT_APP_IDLE;/*no more retry*/
//						}
//						else
//						{
//							ucRetryGranted--;
//							NBIOT_APP_SetTimeout(1, UTILI_GetRandom(NBIOT_MIN_RETRY_DELAY, NBIOT_MAX_RETRY_DELAY));
//							appState= NBIOT_APP_KEYEXCHANGE_STATE_TRANSMIT;/*delay and retransmit again*/
//						}
//						//config.nbiot.transmitFailed++;
//					}
//					break;
//				default:
//					MGT_FailsaveReboot();
//					break;
//			}
//			break;
//#endif
//		case NBIOT_APP_REGISTER:
//			switch(appState)
//			{
//				case NBIOT_APP_REGISTER_STATE_PREPARING_1:
//					if(SUCCESS== NBIOT_APP_NbiotTrx_Enqueue(&eNbiotTrx, Trx_URI, 0, config.info.coapDeviceURI, NULL, 0, NULL, 5))
//					{
//						appState= NBIOT_APP_REGISTER_STATE_TRANSMIT;
//					}
//					break;
//				case NBIOT_APP_REGISTER_STATE_TRANSMIT:
//					if(false== eNbiotTrx.transactionCompleted)
//					{
//						break;
//					}
//					else
//					{
//						uint32_t _payloadLen= NBIOT_PACKET_BuildRegisterPacket(pucNbiotPayloadBuf);
//
//						if(SUCCESS== NBIOT_APP_NbiotTrx_Enqueue(&eNbiotTrx, Trx_Coap, Coap_Post, config.info.coapDeviceURI, pucNbiotPayloadBuf, _payloadLen, pucNbiotPayloadBuf, config.nbiot.transmissionTimeout))
//						{
//							appState= NBIOT_APP_REGISTER_STATE_VALIDATE;
//							//config.nbiot.transmitAttempted++;
//						}
//					}
//					break;
//				case NBIOT_APP_REGISTER_STATE_VALIDATE:
//					if(false== eNbiotTrx.transactionCompleted)
//					{
//						break;
//					}
//					if((true== eNbiotTrx.txSent)&& (true== eNbiotTrx.rxReceived)
//						&& (SUCCESS== NBIOT_PACKET_ProcessDownlinkPacket(eNbiotTrx.rxBuffer, eNbiotTrx.rxLen)))
//					{
//						deviceIsRegistered= true;
//						appType= NBIOT_APP_IDLE;
//						ucRetryGranted= NBIOT_APP_MAX_TRX_RETRY;
//
//						reportingIsDue= true;/*initially we do flush all report and to get configuration(time, log&trx ticks, new firmware etc)*/
//						//fotaCheckIsDue= true;/*initially we do fota check to get latest firmware. update: I CHANGED MY FREAKING MIND*/
//					}
//					else/*erroneous transmission*/
//					{
//						if(false== NBIOT_NetworkIsRegistered())/*no operation if cereg failed when sara initiate transmit(inidicate network down)*/
//						{
//							appType= NBIOT_APP_IDLE;/*no more retry*/
//						}
//						else if(0== ucRetryGranted)
//						{
//							appType= NBIOT_APP_IDLE;/*no more retry*/
//						}
//						else
//						{
//							ucRetryGranted--;
//							NBIOT_APP_SetTimeout(1, UTILI_GetRandom(NBIOT_APP_MIN_RETRY_DELAY, NBIOT_APP_MAX_RETRY_DELAY));
//							appState= NBIOT_APP_REGISTER_STATE_WAIT;/*delay and retransmit again*/
//						}
//						//config.nbiot.transmitFailed++;
//					}
//					break;
//				case NBIOT_APP_REGISTER_STATE_WAIT:
//					if(true== NBIOT_APP_IsTimeout(1))
//					{
//						appState= NBIOT_APP_REGISTER_STATE_TRANSMIT;/*retransmit again*/
//					}
//					break;
//				default:
//					MGT_FailsaveReboot();
//					break;
//			}
//			break;
//
//
//		case NBIOT_APP_REPORTING:
//			switch(appState)
//			{
//				case NBIOT_APP_REPORTING_STATE_PREPARING_1:
//					if(SUCCESS== NBIOT_APP_NbiotTrx_Enqueue(&eNbiotTrx, Trx_Rssi, 0, NULL, NULL, 0, &ucRssi, 5))
//					{
//						logsToTransmit= (NBIOT_APP_MAX_LOGS< totalLogs)? NBIOT_APP_MAX_LOGS: totalLogs;
//						if(SUCCESS== NBIOT_APP_LoggerTrx_Enqueue(&eMeterLogTrx, LOG_TYPE_METER, pucNbiotLogsBuf, config.nbiot.transmittedLogs, logsToTransmit))/*successfully queued*/
//						{
//							appState= NBIOT_APP_REPORTING_STATE_PREPARING_2;
//						}
//					}
//					break;
//				case NBIOT_APP_REPORTING_STATE_PREPARING_2:
//					if(false== eNbiotTrx.transactionCompleted)/*wait for rssi*/
//					{
//						break;
//					}
//
//					if(SUCCESS== NBIOT_APP_NbiotTrx_Enqueue(&eNbiotTrx, Trx_Nuestats, 0, NULL, NULL, 0, (uint8_t *)(&eNeustats), 5))
//					{
//						appState= NBIOT_APP_REPORTING_STATE_PREPARING_3;
//					}
//					break;
//				case NBIOT_APP_REPORTING_STATE_PREPARING_3:
//					if(false== eNbiotTrx.transactionCompleted)/*wait for rssi*/
//					{
//						break;
//					}
//
//					if(SUCCESS== NBIOT_APP_NbiotTrx_Enqueue(&eNbiotTrx, Trx_URI, 0, config.info.coapDeviceURI, NULL, 0, NULL, 5))
//					{
//						appState= NBIOT_APP_REPORTING_STATE_TRANSMIT;
//					}
//					break;
//				case NBIOT_APP_REPORTING_STATE_TRANSMIT:
//					if(false== eNbiotTrx.transactionCompleted)/*wait for nuestats*/
//					{
//						break;
//					}
//
//					if(false== eMeterLogTrx.transactionCompleted)/*wait for log*/
//					{
//						break;
//					}
//
//					if(false== eMeterLogTrx.transactionStatusOK)/*transaction completed but failed*/
//					{
//						if(0== ucEEPROMRetryGranted)
//						{
//							/*commented cos we need persistence send shutdown*/
////							if(true== nbiotShutdownIsDue)
////							{
////								appType= NBIOT_APP_SHUTDOWN;
////							}
////							else
//							{
//								appType= NBIOT_APP_IDLE;/*no more retry*/
//							}
//						}
//						else
//						{
//							ucEEPROMRetryGranted--;
//							appState= NBIOT_APP_REPORTING_STATE_PREPARING_1;/*retry again*/
//						}
//						break;
//					}
//					ucEEPROMRetryGranted= NBIOT_APP_MAX_EEPROM_TRX_RETRY;
//
//					//TODO: EEPROM/METER LOG task received buffer validity
//
//					uint32_t _payloadLen= NBIOT_PACKET_BuildReportingPacket(config.nbiot.exchangeType, ucRssi, &logsToTransmit, pucNbiotLogsBuf, pucNbiotPayloadBuf);
//
//					if(Coap== config.nbiot.exchangeType)
//					{
//						if(SUCCESS== NBIOT_APP_NbiotTrx_Enqueue(&eNbiotTrx, Trx_Coap, Coap_Post, config.info.coapDeviceURI, pucNbiotPayloadBuf, _payloadLen, pucNbiotPayloadBuf, config.nbiot.transmissionTimeout))
//						{
//							appState= NBIOT_APP_REPORTING_STATE_VALIDATE;
//							//config.nbiot.transmitAttempted++;
//						}
//					}
//					else
//					{
//						if(SUCCESS== NBIOT_APP_NbiotTrx_Enqueue(&eNbiotTrx, Trx_Cdp, 0, NULL, pucNbiotPayloadBuf, _payloadLen, pucNbiotPayloadBuf, config.nbiot.transmissionTimeout))
//						{
//							appState= NBIOT_APP_REPORTING_STATE_VALIDATE;
//							//config.nbiot.transmitAttempted++;
//						}
//					}
//					break;
//				case NBIOT_APP_REPORTING_STATE_VALIDATE:
//					if(false== eNbiotTrx.transactionCompleted)
//					{
//						break;
//					}
//					if((true== eNbiotTrx.txSent)&& (true== eNbiotTrx.rxReceived)
//						&&(
//								(
//										(Cdp== config.nbiot.exchangeType)&&(4== eNbiotTrx.rxLen)&&
//										(0xAA== eNbiotTrx.rxBuffer[0])&& (0xAA== eNbiotTrx.rxBuffer[1])&&
//										(0x00== eNbiotTrx.rxBuffer[2])&& (0x00== eNbiotTrx.rxBuffer[3])
//								)||
//								(
//										(Coap== config.nbiot.exchangeType)
//										&&(SUCCESS== NBIOT_PACKET_ProcessDownlinkPacket(eNbiotTrx.rxBuffer, eNbiotTrx.rxLen))
//								)
//						  ))
//					{
//						config.nbiot.transmittedLogs+= logsToTransmit;
//						totalLogs-= logsToTransmit;
//						if(0== totalLogs)
//						{
//							if(true== nbiotShutdownIsDue)
//							{
//								appType= NBIOT_APP_SHUTDOWN;
//							}
//							else
//							{
//								appType= NBIOT_APP_IDLE;/*no more retry*/
//							}
//						}
//						else
//						{
//							if(true== registerIsDue)/*we have to re-register based on the reply packet*/
//							{
//								appType= NBIOT_APP_IDLE;
//							}
//							else
//							{
//								appState= NBIOT_APP_REPORTING_STATE_PREPARING_1;/*otherwise continue sending logs*/
//							}
//						}
//						ucRetryGranted= NBIOT_APP_MAX_TRX_RETRY;
//					}
//					else/*erroneous transmission*/
//					{
//						if(false== NBIOT_NetworkIsRegistered())/*no operation if cereg failed when sara initiate transmit(inidicate network down)*/
//						{
//							appType= NBIOT_APP_IDLE;/*no more retry*/
//						}
//						else if(0== ucRetryGranted)
//						{
//							/*commented cos we need persistence send shutdown*/
////							if(true== nbiotShutdownIsDue)
////							{
////								appType= NBIOT_APP_SHUTDOWN;
////							}
////							else
//							{
//								appType= NBIOT_APP_IDLE;/*no more retry*/
//							}
//						}
//						else
//						{
//							ucRetryGranted--;
//							NBIOT_APP_SetTimeout(1, UTILI_GetRandom(NBIOT_APP_MIN_RETRY_DELAY, NBIOT_APP_MAX_RETRY_DELAY));
//							appState= NBIOT_APP_REPORTING_STATE_WAIT;/*delay and retransmit again*/
//						}
//						//config.nbiot.transmitFailed++;
//					}
//					break;
//				case NBIOT_APP_REPORTING_STATE_WAIT:
//					if(true== NBIOT_APP_IsTimeout(1))
//					{
//						appState= NBIOT_APP_REPORTING_STATE_PREPARING_1;/*retransmit again*/
//					}
//					break;
//				default:
//					MGT_FailsaveReboot();
//					break;
//			}
//			break;
//
//
//			case NBIOT_APP_MSGREPLY:
//				switch(appState)
//				{
//					case NBIOT_APP_MSGREPLY_STATE_TRANSMIT:
//						{
//							uint32_t _payloadLen= NBIOT_PACKET_BuildMsgReplyPacket(msgReplyPtr,  msgReplyLen, pucNbiotPayloadBuf);
//
//							if(SUCCESS== NBIOT_APP_NbiotTrx_Enqueue(&eNbiotTrx, Trx_Coap, Coap_Post, config.info.coapDeviceURI, pucNbiotPayloadBuf, _payloadLen, pucNbiotPayloadBuf, config.nbiot.transmissionTimeout))
//							{
//								appState= NBIOT_APP_MSGREPLY_STATE_VALIDATE;
//								//config.nbiot.transmitAttempted++;
//							}
//						}
//						break;
//					case NBIOT_APP_MSGREPLY_STATE_VALIDATE:
//						if(false== eNbiotTrx.transactionCompleted)
//						{
//							break;
//						}
//						if((true== eNbiotTrx.txSent)&& (true== eNbiotTrx.rxReceived)
//							&& (SUCCESS== NBIOT_PACKET_ProcessDownlinkPacket(eNbiotTrx.rxBuffer, eNbiotTrx.rxLen)))
//						{
//							msgReplyPtr= NULL;/*completed*/
//							msgReplyLen= 0;
//							appType= NBIOT_APP_IDLE;
//							ucRetryGranted= NBIOT_APP_MAX_TRX_RETRY;
//						}
//						else/*erroneous transmission*/
//						{
//							if(false== NBIOT_NetworkIsRegistered())/*no operation if cereg failed when sara initiate transmit(inidicate network down)*/
//							{
//								appType= NBIOT_APP_IDLE;/*no more retry*/
//							}
//							else if(0== ucRetryGranted)
//							{
//								appType= NBIOT_APP_IDLE;/*no more retry*/
//							}
//							else
//							{
//								ucRetryGranted--;
//								NBIOT_APP_SetTimeout(1, UTILI_GetRandom(NBIOT_APP_MIN_RETRY_DELAY, NBIOT_APP_MAX_RETRY_DELAY));
//								appState= NBIOT_APP_MSGREPLY_STATE_WAIT;/*delay and retransmit again*/
//							}
//							//config.nbiot.transmitFailed++;
//						}
//						break;
//					case NBIOT_APP_MSGREPLY_STATE_WAIT:
//						if(true== NBIOT_APP_IsTimeout(1))
//						{
//							appState= NBIOT_APP_MSGREPLY_STATE_TRANSMIT;/*retransmit again*/
//						}
//						break;
//					default:
//						MGT_FailsaveReboot();
//						break;
//				}
//				break;
//
//
//		case NBIOT_APP_FOTA:
//			switch(appState)
//			{
//				case NBIOT_APP_FOTA_STATE_GET_VERSION:
//					if(false== requestSent)
//					{
//						//requestSent= (SUCCESS== NBIOT_APP_NbiotTrx_EnqueueCoap(&eNbiotTrx, Coap_Get, "/FOTA?Version", NULL, 0, pucNbiotPayloadBuf, config.nbiot.transmissionTimeout));
//#if ENABLE_NBIOT_UPKI == 1
//						tfp_sprintf((char *)pucNbiotPayloadBuf, "%s?Get=Version", config.info.coapFOTAURI);/*use as txbuf uri buffer string*/
//#else
//						tfp_sprintf((char *)pucNbiotPayloadBuf, "Get=Version");
//						uint32_t _payloadLen= NBIOT_PACKET_BuildFOTAPacket(pucNbiotPayloadBuf);
//#endif
//
//						if(SUCCESS== NBIOT_APP_NbiotTrx_Enqueue(&eNbiotTrx, Trx_Coap, Coap_Post, config.info.coapDeviceURI, pucNbiotPayloadBuf, _payloadLen, pucNbiotPayloadBuf, config.nbiot.transmissionTimeout))
//						{
//							requestSent= true;
//							//config.nbiot.transmitAttempted++;
//						}
//					}
//					else if(true== eNbiotTrx.transactionCompleted)
//					{
//						requestSent= false;
//						if((true== eNbiotTrx.txSent)&& (true== eNbiotTrx.rxReceived)&& (0!= eNbiotTrx.rxLen))
//						{
//							/*consume meaningless first byte data*/
////							eNbiotTrx.rxBuffer+= 1;(removed, taken care by low level)
////							eNbiotTrx.rxLen-= 1;
//							/*end consumation*/
//							char _fwVersion_A[6];
//							memcpy(_fwVersion_A, (char *)&(config.info.fwVersion[1]), 5); /*format 2.9.3*/
//							_fwVersion_A[5] = '\0';
//
//							//char _fwVersion_B[6]={'0', config.info.fwVersion[1], '.', config.info.fwVersion[3], config.info.fwVersion[5], '\0'};/*format 02.93 */
//
//							memcpy(fotaFwVerString, eNbiotTrx.rxBuffer, 5);
//							fotaFwVerString[5] = '\0';
//							if((0!= strcmp(fotaFwVerString, _fwVersion_A))/*&& (0!= strcmp(fotaFwVerString, _fwVersion_B))*/)
//							{
//								fotaIsOngoing= true;
//								appState= NBIOT_APP_FOTA_STATE_GET_TOTAL;
//							}
//							else
//							{
//								appType= NBIOT_APP_IDLE;/*no update required*/
//							}
//
//							ucRetryGranted= NBIOT_APP_MAX_TRX_RETRY;
//						}
//						else/*timeout or erroneous transmission*/
//						{
//							if((false== NBIOT_NetworkIsRegistered())|| (0== ucRetryGranted))/*no operation if cereg failed when sara initiate transmit(inidicate network down)*/
//							{
//								/*if network error we should allow retransmission later*/
//								fotaDoRetry= true;
//								fotaRetryState= NBIOT_APP_FOTA_STATE_GET_VERSION;
//								fotaRetryMarker= config.nbiot.transmittedLogs; /*use this to shcedule next reply*/
//								appType= NBIOT_APP_IDLE;/*retry later*/
//							}
//							else
//							{
//								/*response packet not received from server*/
//								/*we do immediate reply(after backoff), if permitted*/
//								ucRetryGranted--;
//								NBIOT_APP_SetTimeout(1, UTILI_GetRandom(NBIOT_APP_MIN_RETRY_DELAY, NBIOT_APP_MAX_RETRY_DELAY));
//
//								fotaRetryState= NBIOT_APP_FOTA_STATE_GET_VERSION;
//								appState= NBIOT_APP_FOTA_STATE_WAIT;/*delay and retransmit again*/
//							}
//							//config.nbiot.transmitFailed++;
//						}
//					}
//					break;
//				case NBIOT_APP_FOTA_STATE_GET_TOTAL:
//					if(false== requestSent)
//					{
//#if ENABLE_NBIOT_UPKI == 1
//						tfp_sprintf((char *)pucNbiotPayloadBuf, "%s?Get=Total", config.info.coapFOTAURI);/*use as txbuf uri buffer string*/
//#else
//						tfp_sprintf((char *)pucNbiotPayloadBuf, "Get=Total");
//						uint32_t _payloadLen= NBIOT_PACKET_BuildFOTAPacket(pucNbiotPayloadBuf);
//#endif
//
//						if(SUCCESS== NBIOT_APP_NbiotTrx_Enqueue(&eNbiotTrx, Trx_Coap, Coap_Post, config.info.coapDeviceURI, pucNbiotPayloadBuf, _payloadLen, pucNbiotPayloadBuf, config.nbiot.transmissionTimeout))
//						{
//							requestSent= true;
//							//config.nbiot.transmitAttempted++;
//						}
//					}
//					else if(true== eNbiotTrx.transactionCompleted)
//					{
//						requestSent= false;
//						if((true== eNbiotTrx.txSent)&& (true== eNbiotTrx.rxReceived)&& (0!= eNbiotTrx.rxLen))
//						{
//							/*consume meaningless first byte data*/
////							eNbiotTrx.rxBuffer+= 1;(removed, taken care by low level)
////							eNbiotTrx.rxLen-= 1;
//							/*end consumation*/
//
//							fotaTotalPacket=  strtol((char *)eNbiotTrx.rxBuffer, NULL, 10);
//							if((0>= fotaTotalPacket)/*|| (512< fotaTotalPacket)*/)/*error size<not valid anymore cos we increase flash size>*/
//							{
//								fotaIsOngoing= false;
//								appType= NBIOT_APP_IDLE;/*no retry?*/
//							}
//							else
//							{
//								fotaCurrPacket= 0;
//
//								fotaMsgIteration= 1;
//								fotaMsgIterationHasFailed= false;
//								MSG_TypeDef eNbiotAppMsg;
//								pucNbiotMsgBuf[0]= FLASH_TAG;
//								pucNbiotMsgBuf[1]= 2+ 0;
//								pucNbiotMsgBuf[2]= FLASH_INIT_TAG;/*tag*/
//								pucNbiotMsgBuf[3]= 0;/*len*/;
//								eNbiotAppMsg.taskId= Msg_TaskId;
//								eNbiotAppMsg.buffer= (uint8_t *)pucNbiotMsgBuf;
//								eNbiotAppMsg.bufferLen=  1+ 1+ eNbiotAppMsg.buffer[1];
//								eNbiotAppMsg.sendResponse= true;
//								eNbiotAppMsg.responseTaskId= Nbiot_TaskId;
//								MSG_Msg_Enqueue(eNbiotAppMsg);
//
//								fotaChecksum= 0;
//								fotaTotalBytes= 0;
//								appState= NBIOT_APP_FOTA_STATE_GET_PACKET;
//							}
//
//							ucRetryGranted= NBIOT_APP_MAX_TRX_RETRY;
//						}
//						else/*timeout or erroneous transmission*/
//						{
//							if((false== NBIOT_NetworkIsRegistered())|| (0== ucRetryGranted))/*no operation if cereg failed when sara initiate transmit(inidicate network down)*/
//							{
//								/*if network error we should allow retransmission later*/
//								fotaIsOngoing= false;
//								fotaDoRetry= true;
//								fotaRetryState= NBIOT_APP_FOTA_STATE_GET_TOTAL;
//								fotaRetryMarker= config.nbiot.transmittedLogs; /*use this to shcedule next reply*/
//								appType= NBIOT_APP_IDLE;/*retry later*/
//							}
//							else
//							{
//								/*response packet not received from server*/
//								/*we do immediate reply(after backoff), if permitted*/
//								ucRetryGranted--;
//								NBIOT_APP_SetTimeout(1, UTILI_GetRandom(NBIOT_APP_MIN_RETRY_DELAY, NBIOT_APP_MAX_RETRY_DELAY));
//
//								fotaRetryState= NBIOT_APP_FOTA_STATE_GET_TOTAL;
//								appState= NBIOT_APP_FOTA_STATE_WAIT;/*delay and retransmit again*/
//							}
//							//config.nbiot.transmitFailed++;
//						}
//					}
//					break;
//				case NBIOT_APP_FOTA_STATE_GET_PACKET:
//					if(false== requestSent)
//					{
//						if(true== fotaGetPacketRetry)
//						{
//							fotaGetPacketRetry= false;
//#if ENABLE_NBIOT_UPKI == 1
//							tfp_sprintf((char *)pucNbiotPayloadBuf, "%s?Packet=%d&Version=%s", config.info.coapFOTAURI, fotaCurrPacket, fotaFwVerString);/*use as txbuf uri buffer string*/
//#else
//							tfp_sprintf((char *)pucNbiotPayloadBuf, "Packet=%d&Version=%s", fotaCurrPacket, fotaFwVerString);
//							uint32_t _payloadLen= NBIOT_PACKET_BuildFOTAPacket(pucNbiotPayloadBuf);
//#endif
//							if(SUCCESS== NBIOT_APP_NbiotTrx_Enqueue(&eNbiotTrx, Trx_Coap, Coap_Post, config.info.coapDeviceURI, pucNbiotPayloadBuf, _payloadLen, pucNbiotPayloadBuf, config.nbiot.transmissionTimeout))
//							{
//								requestSent= true;
//								//config.nbiot.transmitAttempted++;
//							}
//						}
//						else if((0!= MSG_Msg_Depth())&& (Nbiot_TaskId== MSG_Msg_TaskId_Peek()))/*check previous response*/
//						{
//							MSG_TypeDef eNbiotAppMsg= MSG_Msg_Dequeue();
//
//							if(MSG_NO_ERROR!= eNbiotAppMsg.buffer[MSG_VALUE])
//							{
//								fotaMsgIterationHasFailed= true;
//							}
//
//							fotaMsgIteration--;
//							if(0!= fotaMsgIteration)/*wait for next msg*/
//							{
//								break;
//							}
//
//							if(true== fotaMsgIterationHasFailed)
//							{
//								fotaIsOngoing= false;
//								appType= NBIOT_APP_IDLE;/*no retry?*/
//							}
//							else if(fotaTotalPacket> fotaCurrPacket)
//							{
//#if ENABLE_NBIOT_UPKI == 1
//								tfp_sprintf((char *)pucNbiotPayloadBuf, "%s?Packet=%d&Version=%s", config.info.coapFOTAURI, fotaCurrPacket, fotaFwVerString);/*use as txbuf uri buffer string*/
//#else
//								tfp_sprintf((char *)pucNbiotPayloadBuf, "Packet=%d&Version=%s", fotaCurrPacket, fotaFwVerString);
//								uint32_t _payloadLen= NBIOT_PACKET_BuildFOTAPacket(pucNbiotPayloadBuf);
//#endif
//								if(SUCCESS== NBIOT_APP_NbiotTrx_Enqueue(&eNbiotTrx, Trx_Coap, Coap_Post, config.info.coapDeviceURI, pucNbiotPayloadBuf, _payloadLen, pucNbiotPayloadBuf, config.nbiot.transmissionTimeout))
//								{
//									requestSent= true;
//									//config.nbiot.transmitAttempted++;
//								}
//							}
//							else if(fotaTotalPacket== fotaCurrPacket)
//							{
//								fotaMsgIteration= 1;
//								fotaMsgIterationHasFailed= false;
//								pucNbiotMsgBuf[0]= FLASH_TAG;
//								pucNbiotMsgBuf[1]= 2+ 4+ 2;
//								pucNbiotMsgBuf[2]= FLASH_SWITCH_TAG;/*tag*/
//								pucNbiotMsgBuf[3]= 4+ 2;/*len*/;
//								memcpy(pucNbiotMsgBuf+ 4, &fotaTotalBytes, 4);
//								memcpy(pucNbiotMsgBuf+ 8, &fotaChecksum, 2);
//								eNbiotAppMsg.taskId= Msg_TaskId;
//								eNbiotAppMsg.buffer= (uint8_t *)pucNbiotMsgBuf;
//								eNbiotAppMsg.bufferLen=  1+ 1+ eNbiotAppMsg.buffer[1];
//								eNbiotAppMsg.sendResponse= true;
//								eNbiotAppMsg.responseTaskId= Nbiot_TaskId;
//								MSG_Msg_Enqueue(eNbiotAppMsg);
//
//								appState= NBIOT_APP_FOTA_STATE_SOFT_RESET;
//							}
//						}
//					}
//					else if(true== eNbiotTrx.transactionCompleted)
//					{
//						requestSent= false;
//
//						if((true== eNbiotTrx.txSent)&& (true== eNbiotTrx.rxReceived)
//								&& (0!= eNbiotTrx.rxLen)
//								&& (0== ((eNbiotTrx.rxLen)% 128))/*need multiplication of 128*/
//								&& (NBIOT_APP_FOTA_PACKET_COUNT>= ((eNbiotTrx.rxLen)/ 128))/*dont exceed maximum*/
//						)
//						{
//							/*consume meaningless first byte data*/
////							eNbiotTrx.rxBuffer+= 1;(removed, taken care by low level)
////							eNbiotTrx.rxLen-= 1;
//							/*end consumation*/
//
//							fotaCurrPacket++;
//
//							fotaMsgIteration= eNbiotTrx.rxLen/ 128;//(cos we can only process 256 bytes total msg len at a time)
//							fotaMsgIterationHasFailed= false;
//							for(int i= 0; i< fotaMsgIteration; i++)
//							{
//								uint32_t _address= ((fotaCurrPacket- 1)* eNbiotTrx.rxLen)+ (i* 128);
//								MSG_TypeDef eNbiotAppMsg;
//								(pucNbiotMsgBuf+ (i* (8+ 128)))[0]= FLASH_TAG;
//								(pucNbiotMsgBuf+ (i* (8+ 128)))[1]= 2+ 4+ 128+ 2;/*len*/
//								(pucNbiotMsgBuf+ (i* (8+ 128)))[2]= FLASH_WRITE_TAG;/*tag*/
//								(pucNbiotMsgBuf+ (i* (8+ 128)))[3]= 4+ 128+ 2;/*len*/;
//								(pucNbiotMsgBuf+ (i* (8+ 128)))[4]= _address;
//								(pucNbiotMsgBuf+ (i* (8+ 128)))[5]= _address>> 8;
//								(pucNbiotMsgBuf+ (i* (8+ 128)))[6]= _address>> 16;
//								(pucNbiotMsgBuf+ (i* (8+ 128)))[7]= _address>> 24;
//								memcpy((uint8_t *)((pucNbiotMsgBuf+ (i* (8+ 128)))+ 8), eNbiotTrx.rxBuffer+ (i* 128), 128);
//								eNbiotAppMsg.taskId= Msg_TaskId;
//								eNbiotAppMsg.buffer= (uint8_t *)(pucNbiotMsgBuf+ (i* (8+ 128)));
//								eNbiotAppMsg.bufferLen=  1+ 1+ eNbiotAppMsg.buffer[1];
//								eNbiotAppMsg.sendResponse= true;
//								eNbiotAppMsg.responseTaskId= Nbiot_TaskId;
//								MSG_Msg_Enqueue(eNbiotAppMsg);
//							}
//
//							fotaTotalBytes+= eNbiotTrx.rxLen;
//							fotaChecksum= UTILI_GetChecksum(fotaChecksum, eNbiotTrx.rxBuffer, eNbiotTrx.rxLen);
//
//							ucRetryGranted= NBIOT_APP_MAX_TRX_RETRY;
//						}
//						else/*timeout or erroneous transmission*/
//						{
//							if((false== NBIOT_NetworkIsRegistered())|| (0== ucRetryGranted))/*no operation if cereg failed when sara initiate transmit(inidicate network down)*/
//							{
//								/*if network error we should allow retransmission later*/
//								fotaIsOngoing= false;
//								fotaDoRetry= true;
//								fotaGetPacketRetry= true;
//								fotaRetryState= NBIOT_APP_FOTA_STATE_GET_PACKET;
//								fotaRetryMarker= config.nbiot.transmittedLogs; /*use this to schedule next reply*/
//								appType= NBIOT_APP_IDLE;/*retry later*/
//							}
//							else
//							{
//								/*response packet not received from server*/
//								/*we do immediate reply(after backoff), if permitted*/
//								ucRetryGranted--;
//								NBIOT_APP_SetTimeout(1, UTILI_GetRandom(NBIOT_APP_MIN_RETRY_DELAY, NBIOT_APP_MAX_RETRY_DELAY));
//
//								fotaGetPacketRetry= true;
//								fotaRetryState= NBIOT_APP_FOTA_STATE_GET_PACKET;
//								appState= NBIOT_APP_FOTA_STATE_WAIT;/*delay and retransmit again*/
//							}
//							//config.nbiot.transmitFailed++;
//						}
//					}
//					break;
//				case NBIOT_APP_FOTA_STATE_WAIT:
//					if(true== NBIOT_APP_IsTimeout(1))
//					{
//						appState= fotaRetryState;/*retry again*/
//					}
//					break;
//				case NBIOT_APP_FOTA_STATE_SOFT_RESET:
//					if((0!= MSG_Msg_Depth())&& (Nbiot_TaskId== MSG_Msg_TaskId_Peek()))/*check previous response*/
//					{
//						MSG_TypeDef eNbiotAppMsg= MSG_Msg_Dequeue();
//						if(MSG_NO_ERROR== eNbiotAppMsg.buffer[MSG_VALUE])
//						{
//							fotaIsOngoing= false;
//							appType= NBIOT_APP_IDLE;/*DONE !*/
//						}
//					}
//					break;
//				default:
//					MGT_FailsaveReboot();
//					break;
//			}
//			break;

			case NBIOT_APP_SHUTDOWN:
				if(SUCCESS== NBIOT_APP_NbiotTrx_Enqueue(&eNbiotTrx, _Trx_Shutdown, 0, NULL, NULL, 0, NULL, 5))
				{
					appType= NBIOT_APP_DEAD;
				}
				//NBIOT_TurnOff();
				break;

			case NBIOT_APP_DEAD:
				/*do nothing*/
				break;

		default:
			//MGT_FailsaveReboot();
			break;
	}
}

uint8_t NBIOT_APP_GetTaskState(void)
{
//	if(
//		  ((NBIOT_APP_REGISTER== appType)&& (NBIOT_APP_REGISTER_STATE_PREPARING_1== appState))
//		||((NBIOT_APP_REGISTER== appType)&& (NBIOT_APP_REGISTER_STATE_TRANSMIT== appState))
//		||((NBIOT_APP_REPORTING== appType)&& (NBIOT_APP_REPORTING_STATE_PREPARING_1== appState))
//		||((NBIOT_APP_REPORTING== appType)&& (NBIOT_APP_REPORTING_STATE_PREPARING_2== appState))
//		||((NBIOT_APP_REPORTING== appType)&& (NBIOT_APP_REPORTING_STATE_PREPARING_3== appState))
//		||((NBIOT_APP_MSGREPLY== appType)&& (NBIOT_APP_MSGREPLY_STATE_TRANSMIT== appState))
//		||((NBIOT_APP_FOTA== appType)&& (NBIOT_APP_FOTA_STATE_GET_PACKET== appState)&& (false== requestSent))
//		||((NBIOT_APP_SHUTDOWN== appType))
//		)
//	{
//		return 1;
//	}

	return 0;
}

void NBIOT_APP_ForceSend(bool _set)
{
	reportingIsDue= true;
}

bool NBIOT_APP_InWaitState(void)
{
	return (
			((NBIOT_APP_REPORTING== appType)&& (NBIOT_APP_REPORTING_STATE_WAIT== appState))
			||((NBIOT_APP_MSGREPLY== appType)&& (NBIOT_APP_MSGREPLY_STATE_WAIT== appState))
			||((NBIOT_APP_FOTA== appType)&& (NBIOT_APP_FOTA_STATE_WAIT== appState))
			)? true: false;
}

bool NBIOT_APP_IsDead(void)
{
	return (NBIOT_APP_DEAD== appType)? true: false;
}
