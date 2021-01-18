///*
// * nbiot.c
// *
// *  Created on: 14 May 2018
// *      Author: muhammad.ahmad@georgekent.net
// */
//
//#include <string.h>
//#include <stdlib.h>
//
//#include "rtc.h"
//#include "bc66_phy.h"
//#include "nbiot.h"
////#include "nbiot_mgt.h"
//#include "nbiot_app.h"
//#include "nbiot_util.h"
////#include "msg.h"
////#include "configuration.h"
////#include "utili.h"
////#include "secure_element.h"
////#include "mgt.h"
//#include "dbg.h"
//
//static uint32_t uwTimeoutValue= 0;
//
//NBIOT_TransactionTypeDef	eNoNbiotTrx= {
//											.txBuffer= NULL,
//											.rxBuffer= NULL,
//											.transactionInProgress= false,
//											.transactionCompleted= false,
//											.TransactionCompletedCb= NULL,
//										};
//NBIOT_TransactionTypeDef	*eNbiotTrxQueue[NBIOT_MAX_TRX_QUEUE];
//NBIOT_TransactionTypeDef 	*eCurrentNbiotTrx= &eNoNbiotTrx;
//uint8_t 					ucNbiotTrxQueueDepth= 0;
//uint8_t 					ucNbiotTrxDequeueIndex= 0;
//
//__IO char pucNbiotBuffer[NBIOT_BUF_SIZE];
//NBIOT_TypeDef nbiot={
//						.enable= false/*by default radio is not on unless there is a transaction from other task/app.*/
//					};
//
//static bool bDoBackoff= false;
//static uint32_t ulNbiotBackOffTimestamp_s= 0;
//
//static bool bIsWaitingForRegister= false;
//
//static bool bUTestEnter= false;
//static bool bUTestSent= false;
//static uint8_t ucUTestMode;
//static uint32_t ulUTestPar1;
//static uint32_t ulUTestPar2;
//static uint32_t ulUTestPar3;
//
//static uint8_t ucPacketCounter= 0;
//static uint32_t encIVCounter= 0;
//static uint8_t ucIV[16];
//
//static bool bNbiotResetIsIntended= false;
//
//void NBIOT_SetTimeout(uint16_t _seconds)
//{
//    uwTimeoutValue= RTC_GetSecondsTick()+ _seconds;
//    RTC_RequestSecondsTick(_seconds);
//}
//
//bool NBIOT_IsTimeout(void)
//{
//    if(uwTimeoutValue<= RTC_GetSecondsTick())
//    {
//        return true;
//    }
//
//    return false;
//}
//
//uint8_t NBIOT_QueueDepth(void)
//{
//	return ucNbiotTrxQueueDepth;
//}
//
//ErrorStatus NBIOT_Enqueue(NBIOT_TransactionTypeDef *_trx)
//{
//	if(NBIOT_MAX_TRX_QUEUE!= ucNbiotTrxQueueDepth)
//	{
//		_trx->transactionInProgress= false;
//		_trx->transactionCompleted= false;
//		_trx->txSent= false;
//		_trx->rxReceived= false;
//		eNbiotTrxQueue[(ucNbiotTrxDequeueIndex+ ucNbiotTrxQueueDepth)% NBIOT_MAX_TRX_QUEUE]= _trx;
//		ucNbiotTrxQueueDepth++;
//		return SUCCESS;
//	}
//
//	return ERROR;
//}
//
//NBIOT_TransactionTypeDef *NBIOT_Dequeue(void)
//{
//	NBIOT_TransactionTypeDef *_trx= NULL;
//	if(0!= ucNbiotTrxQueueDepth)
//	{
//		_trx= eNbiotTrxQueue[ucNbiotTrxDequeueIndex];
//		ucNbiotTrxQueueDepth--;
//		ucNbiotTrxDequeueIndex= (ucNbiotTrxDequeueIndex+ 1)% NBIOT_MAX_TRX_QUEUE;
//	}
//	return _trx;
//}
//
//void NBIOT_StatusInit(void)
//{
//	/*enable is init one time only when declared.*///nbiot.enable= false;
//	nbiot.state= RESET_STATE;
//	nbiot.status.ufotas01Received= false;
//	nbiot.status.isWaitingForUfotas01= false;
//	nbiot.status.cgpaddrCnt= 0;
//	nbiot.status.cgpaddrRetried= 0;
//	nbiot.status.cmeErrorReceived= false;
//	nbiot.status.cmeErrorType= 0;
//	nbiot.status.inPowerSavingMode= false;
//	nbiot.status.cpsmsIsEnabled= false;
//	nbiot.status.cpsmsTauValue= 0;
//	nbiot.status.cpsmsActiveTimeValue= 0;
//	nbiot.status.rssi= 99;
//	nbiot.status.rssiQueryReceived= false;
//	nbiot.status.csqAttemptCount= 0;
//	nbiot.status.ceregAttemptCount= 0;
//	nbiot.status.isAttached= false;
//
//	nbiot.status.eDrx.actType= 0;
//	nbiot.status.eDrx.requested= 0;
//	nbiot.status.eDrx.provided= 0;
//	nbiot.status.eDrx.pagingTime= 0;
//
//	nbiot.status.cereg.regStatus= Network_Not_Registered;
//	nbiot.status.cereg.trackingAreaCode= 0;
//	nbiot.status.cereg.cellId= 0;
//	nbiot.status.cereg.accessTechnology= 0;
//	nbiot.status.cereg.rejectType= 0;
//	nbiot.status.cereg.rejectCause= 0;
//	nbiot.status.cereg.activeTime= 0;
//	nbiot.status.cereg.periodicTau= 0;
//
//	nbiot.data.isSent= false;
//	nbiot.data.isReceived= false;
//
//	if(1== config.nbiot.activeIPPortSet)
//	{
//		nbiot.coapIP= config.info.coapIP;
//		nbiot.coapPort= config.info.coapPort;
//	}
//	else
//	{
//		nbiot.coapIP= config.info.coapIP2;
//		nbiot.coapPort= config.info.coapPort2;
//	}
////
////	nbiot.status.radio.txTime= config.nbiot.radioTxTimeOffset;
////	nbiot.status.radio.rxTime= config.nbiot.radioRxTimeOffset;
////	nbiot.status.bler.totalTxBytes= config.nbiot.blerTotalTxBytesOffset;
////	nbiot.status.bler.totalRxBytes= config.nbiot.blerTotalRxBytesOffset;
////	nbiot.status.bler.totalTxBlocks= config.nbiot.blerTotalTxBlocksOffset;
////	nbiot.status.bler.totalRxBlocks= config.nbiot.blerTotalRxBlocksOffset;
////	nbiot.status.bler.totalRtxBlocks= config.nbiot.blerTotalRtxBlocksOffset;
////	nbiot.status.bler.totalAckNackRx= config.nbiot.blerTotalAckNackRxOffset;
//
//	if(true==	eCurrentNbiotTrx->transactionInProgress)/*sometime sara reset while transaction is still happening*/
//	{
//		eCurrentNbiotTrx->transactionInProgress= false;
//		eCurrentNbiotTrx->transactionCompleted= true;
//	}
//
////	config.info.imsi[0]= '\0';/*this will serve as indicator wheter simcard is still intact or not. value will only populated when theres simcard.*/
//}
//
//void NBIOT_Init(void)
//{
//	NBIOT_StatusInit();
//	BC66_PHY_Init();
//	BC66_PHY_PowerPin(0);
//	BC66_PHY_PowerSignalPin(0);
//	BC66_PHY_ResetPin(0);
//#if ENABLE_NBIOT_UPKI == 1
//	NBIOT_MGT_Init();
//#endif
//	NBIOT_APP_Init();
//}
//
//void NBIOT_Enable(bool _enable)
//{
//	nbiot.enable= _enable;
//}
//
//bool NBIOT_IsEnable(void)
//{
//	return nbiot.enable;
//}
//
//bool NBIOT_NetworkIsAvailable(void)
//{
//	return (99!= nbiot.status.rssi)? true: false;
//}
//
//bool NBIOT_NetworkIsRegistered(void)
//{
//	return (((Network_Registered_Home== nbiot.status.cereg.regStatus)|| (Network_Registered_Roaming==nbiot.status.cereg.regStatus))
//			&&(99!= nbiot.status.rssi))? true: false;
//}
//
//bool NBIOT_TransmissionIsReady(void)
//{
//	return ((WAIT_FOR_REQUEST_STATE== nbiot.state)
//			&&((Network_Registered_Home== nbiot.status.cereg.regStatus)|| (Network_Registered_Roaming==nbiot.status.cereg.regStatus))
//			)? true: false;
//}
//
//bool NBIOT_IsInBackOff(void)
//{
//	return ((WAIT_FOR_ENABLE_STATE== nbiot.state)
//			&&(true== bDoBackoff)
//			//&&((config.nbiot.attachBackoffPeriod* 60)> UTILI_sTimDiffFromNow(ulNbiotBackOffTimestamp_s))
//			)? true: false;
//}
//
//void NBIOT_SaveSaraN2Context(void)
//{
//	/*copy previous value, each time sara is reset these parameters reset*/
////	config.nbiot.radioTxTimeOffset= nbiot.status.radio.txTime;
////	config.nbiot.radioRxTimeOffset= nbiot.status.radio.rxTime;
////	config.nbiot.blerTotalTxBytesOffset= nbiot.status.bler.totalTxBytes;
////	config.nbiot.blerTotalRxBytesOffset= nbiot.status.bler.totalRxBytes;
////	config.nbiot.blerTotalTxBlocksOffset= nbiot.status.bler.totalTxBlocks;
////	config.nbiot.blerTotalRxBlocksOffset= nbiot.status.bler.totalRxBlocks;
////	config.nbiot.blerTotalRtxBlocksOffset= nbiot.status.bler.totalRtxBlocks;
////	config.nbiot.blerTotalAckNackRxOffset= nbiot.status.bler.totalAckNackRx;
//}
//
//void NBIOT_ResetHandler(void)
//{
//	if((true== nbiot.status.ufotas01Received)&& (false== nbiot.status.isWaitingForUfotas01))/*uninteded sara-n2 reset*/
//	{
//		if(true== bNbiotResetIsIntended)
//		{
//			bNbiotResetIsIntended= false;
//		}
//		else
//		{
//			//config.diagnostic.nbiotSelfResetCount++;
//		}
//
////		if((0!= MSG_Msg_Depth())&& (Nbiot_TaskId== MSG_Msg_TaskId_Peek()))
////		{
////			(void)MSG_Msg_Dequeue();/*consume message; but no process to indicate failure*/
////		}
//		while(true== BC66_PHY_IsTxInProgress())
//		{
//
//		}
//		NBIOT_SaveSaraN2Context();/*save previous tx/rx time*/
//		nbiot.state= RESET_STATE;
//		BC66_PHY_ResetJob();
//	}
//}
//
//void NBIOT_URCHandler(void)
//{
//	if(0!= BC66_PHY_URCMsg_Depth())
//	{
//		uint8_t _depth= BC66_PHY_URCMsg_Depth();
//		char* _URCMsg= NULL;
//
//		while(_depth)
//		{
//			_depth--;
//
//			_URCMsg= BC66_PHY_URCMsg_Peek();
//			if(NULL!= strstr(_URCMsg, "+CGSN:"))
//			{
////#ifndef SOFTRADIO
////				char *_token= _URCMsg+ strlen("+CGSN:");
////				uint8_t _len= strlen(_token   );
////				memcpy(config.info.imei, _token, (_len> CONFIG_NBIOT_IMEI_LEN)? CONFIG_NBIOT_IMEI_LEN: _len);
////				//memcpy(config.info.imei, "358878080000131", 15);
////				//memcpy(config.info.imei, "358878080290059", 15);
////				//memcpy(config.info.imei, "358878080099999", 15);
////				//memcpy(config.info.imei, "358878080174532", 15);
////				//memcpy(config.info.imei, "358878080183491", 15);
////				//memcpy(config.info.imei, "358878080000131", 15);
////#else
////				memcpy(config.info.imei, "123456789012347", CONFIG_NBIOT_IMEI_LEN);/*or if pe's pc "358878080044313" or "123456789012347" if use laptop*/
////#endif
////				//CFG_Store(&config);//TODO: check this why it cause unresponsive ness for a few secods
//			}
//			else if(NULL!= strstr(_URCMsg, "+QCCID:"))
//			{
////				char *_token= _URCMsg+ strlen("+QCCID:");
////				uint8_t _len= strlen(_token   );
////
////				memcpy(config.info.iccid, _token, (_len> CONFIG_NBIOT_ICCID_LEN)? CONFIG_NBIOT_ICCID_LEN: _len);
//			}
//			else if(NULL!= strstr(_URCMsg, "+CGPADDR:"))//else if(NULL!= strstr(_URCMsg, "+CGPADDR: "))
//			{
////				(void)strtok(_URCMsg+ strlen("+CGPADDR:"), ",");/*cid, not used*/
////				char *_token= strtok(NULL, ",");
////				if(NULL!= _token)
////				{
////					uint8_t _len= strlen(_token   );
////					memcpy(config.info.pdpAddress, _token, (_len> CONFIG_NBIOT_PDP_ADDR_LEN)? CONFIG_NBIOT_PDP_ADDR_LEN: _len);
////				}
//			}
//			else if(NULL!= strstr(_URCMsg, "+CGATT:"))
//			{
//				if(0== strcmp(_URCMsg+ strlen("+CGATT:"), "0"))
//				{
//					nbiot.status.isAttached= false;
//				}
//				else if(0== strcmp(_URCMsg+ strlen("+CGATT:"), "1"))
//				{
//					nbiot.status.isAttached= true;
//				}
//				else
//				{
//					nbiot.status.isAttached= false;
//				}
//			}
//			else if(NULL!= strstr(_URCMsg, "+CPSMS:"))
//			{
//				char *_token= strtok(_URCMsg+ strlen("+CPSMS:"), ",");
//				if(1!= atoi(_token))
//				{
//					nbiot.status.cpsmsIsEnabled= false;
//				}
//				else
//				{
//					atoi(strtok(NULL, ","));/*RAU value, not used*/
//					atoi(strtok(NULL, ","));/*GPRS ready timer value, not used*/
//					nbiot.status.cpsmsTauValue= atoi(strtok(NULL, ","));/*TAU*/
//					nbiot.status.cpsmsActiveTimeValue= atoi(strtok(NULL, ","));/*Active Time*/
//
//					nbiot.status.cpsmsIsEnabled= true;
//				}
//			}
//			else if(NULL!= strstr(_URCMsg, "+CEDRXRDP:"))
//			{
////				char* _paramString = _URCMsg+ strlen("+CEDRXRDP:");
////				char* _marker;
////				nbiot.status.eDrx.actType = strtol(_paramString, &_marker, 10);
////				if(5== nbiot.status.eDrx.actType )
////				{
////					nbiot.status.eDrx.requested= NBIOT_UTIL_EDrxToMiliseconds(strtol(_marker+ 1, &_marker, 2));
////					nbiot.status.eDrx.provided= NBIOT_UTIL_EDrxToMiliseconds(strtol(_marker+ 1, &_marker, 2));
////					nbiot.status.eDrx.pagingTime= NBIOT_UTIL_PagingTimeToMiliseconds(strtol(_marker+ 2, &_marker, 2));/*in miliseconds*/
////				}
//			}
//			else if(NULL!= strstr(_URCMsg, "+CEREG:"))
//			{
//				char* _paramString = _URCMsg+ strlen("+CEREG:");
//				char* _marker;
//				nbiot.status.cereg.regStatus= (NBIOT_NetworkRegType)strtol(_paramString, &_marker, 10);
//				nbiot.status.cereg.trackingAreaCode= strtol(_marker+ 1, &_marker, 16);
//				nbiot.status.cereg.cellId= strtol(_marker+ 1, &_marker, 16);
//				nbiot.status.cereg.accessTechnology= strtol(_marker+ 1, &_marker, 10);
//				nbiot.status.cereg.rejectType= strtol(_marker+ 1, &_marker, 10);
//				nbiot.status.cereg.rejectCause= strtol(_marker+ 1, &_marker, 10);
//				nbiot.status.cereg.activeTime_raw= strtol(_marker+ 1, &_marker, 2);
//				nbiot.status.cereg.periodicTau_raw= strtol(_marker+ 1, &_marker, 2);
//				nbiot.status.cereg.activeTime= NBIOT_UTIL_GPRSTimer2ToSeconds(nbiot.status.cereg.activeTime_raw);
//				nbiot.status.cereg.periodicTau= NBIOT_UTIL_GPRSTimer3ToSeconds(nbiot.status.cereg.periodicTau_raw);
//			}
//			else if(NULL!= strstr(_URCMsg, "+CSQ:"))//+CSQ: 28,99
//			{
//				char *_token= strtok(_URCMsg+ strlen("+CSQ:"), ",");
//				nbiot.status.rssi = atoi(_token);
//				if((true== eCurrentNbiotTrx->transactionInProgress)
//						&&(Trx_Rssi== eCurrentNbiotTrx->exchangeType))
//				{
//					eCurrentNbiotTrx->rxLen= 1;
//					(eCurrentNbiotTrx->rxBuffer)[0]= nbiot.status.rssi;
//					nbiot.data.isSent= true;
//					nbiot.data.isReceived= true;
//					eCurrentNbiotTrx->txSent= true;
//					eCurrentNbiotTrx->rxReceived= true;
//					eCurrentNbiotTrx->transactionInProgress= false;
//					eCurrentNbiotTrx->transactionCompleted= true;
//				}
//			}
//			else if(NULL!= strstr(_URCMsg, "+NSMI:SENT"))
//			{
//				if((true== eCurrentNbiotTrx->transactionInProgress)
//						&&(Trx_Cdp== eCurrentNbiotTrx->exchangeType))
//				{
//					eCurrentNbiotTrx->txSent= true;
//					if(NULL== eCurrentNbiotTrx->rxBuffer)/*requester not expecting any reply*/
//					{
//						eCurrentNbiotTrx->transactionInProgress= false;
//						eCurrentNbiotTrx->transactionCompleted= true;
//					}
//				}
//			}
//			else if(NULL!= strstr(_URCMsg, "+NNMI:"))
//			{
//				if((true== eCurrentNbiotTrx->transactionInProgress)
//						&&(Trx_Cdp== eCurrentNbiotTrx->exchangeType))
//				{
//					char *_token= strtok(_URCMsg+ strlen("+NNMI:"), ",");
//					eCurrentNbiotTrx->rxLen= atoi(_token);
//					if(0!= eCurrentNbiotTrx->rxLen)
//					{
//						UTILI_HexStringToBytes(eCurrentNbiotTrx->rxBuffer, strtok(NULL, ","), eCurrentNbiotTrx->rxLen);
//					}
//					eCurrentNbiotTrx->rxReceived= true;
//					eCurrentNbiotTrx->transactionInProgress= false;
//					eCurrentNbiotTrx->transactionCompleted= true;
//				}
//			}
//			else if(NULL!= strstr(_URCMsg, "+UCOAPCD:"))
//			{
////				if((true== eCurrentNbiotTrx->transactionInProgress)&& (Trx_Coap== eCurrentNbiotTrx->exchangeType))
////				{
////					bool _payloadExists= (NULL== strstr(_URCMsg, "+UCOAPCD:2,,0"))? true: false;/*had to be done before strtok*/
////					uint8_t _responseCode= atoi(strtok(_URCMsg+ strlen("+UCOAPCD:"), ","));/*responseCode,data,moreBlock(unused)*/
////					if((true== _payloadExists)&& (2== _responseCode))
////					{
////						char *_token= strtok(NULL, ",");
////						uint8_t *_tempBuf= (uint8_t *)_token;
////						uint16_t _tempBufLen= strlen(_token);
////						uint16_t _checksum;
////						uint8_t _packetCounter;
////
////						_tempBufLen/= 2;
////						if(0!= _tempBufLen)
////						{
////							UTILI_HexStringToBytes(_tempBuf, _token, _tempBufLen);/*useback token buf, cos we share eCurrentNbiotTrx's tx and rx buffer. don't want to change buffer if no valid rx received*/
////
////							_checksum= MAKEWORD(_tempBuf[_tempBufLen- 2], _tempBuf[_tempBufLen- 1])
////									^ UTILI_GetChecksum(0x0000, _tempBuf, _tempBufLen- 2);
////
////							_packetCounter= _tempBuf[_tempBufLen- 3];
////							if((0x00== _tempBuf[0])&& (0x00== _checksum)&& (_packetCounter== ucPacketCounter))
////							{
////								_tempBuf+= 1;/*offset status*/
////								_tempBufLen-= 4;/*remove status byte, 2Bcrc and packet counter*/
////
////								uint8_t _packetEncType= (0x0F& config.nbiot.packetType);
////								switch(_packetEncType)
////								{
////									case 0x00:/*plain*/
////									case 0x01:/*upki, which will be decrypted afterwards*/
////									default:
////										eCurrentNbiotTrx->rxLen= _tempBufLen;
////										memcpy(eCurrentNbiotTrx->rxBuffer, _tempBuf, eCurrentNbiotTrx->rxLen);
////										nbiot.data.isSent= true;
////										nbiot.data.isReceived= true;
////										eCurrentNbiotTrx->txSent= true;
////										eCurrentNbiotTrx->rxReceived= true;/*bugfix*/
////										eCurrentNbiotTrx->transactionInProgress= false;
////										eCurrentNbiotTrx->transactionCompleted= true;
////										break;
////									case 0x02:/*simple ctr encryption*/
////										{
////											SECURE_ELEM_CTR_Transcrypt(3, ucIV, _tempBuf, _tempBufLen);/*decrypt*/
////											uint16_t _encCRC= MAKEWORD(_tempBuf[_tempBufLen- 2], _tempBuf[_tempBufLen- 1])
////																	^ UTILI_GetChecksum(0x00, _tempBuf, _tempBufLen- 2);
////											if(0x00== _encCRC)
////											{
////												_tempBufLen-= 2;/*remove _encCRC*/
////												eCurrentNbiotTrx->rxLen= _tempBufLen;
////												memcpy(eCurrentNbiotTrx->rxBuffer, _tempBuf, eCurrentNbiotTrx->rxLen);
////												nbiot.data.isSent= true;
////												nbiot.data.isReceived= true;
////												eCurrentNbiotTrx->txSent= true;
////												eCurrentNbiotTrx->rxReceived= true;/*bugfix*/
////												eCurrentNbiotTrx->transactionInProgress= false;
////												eCurrentNbiotTrx->transactionCompleted= true;
////											}
////											else
////											{
////												/*if enc checksum is wrong, no handling just let it wait until timeout, TODO: handling*/
////											}
////										}
////									break;
////								}
////							}
////							else
////							{
////								/*if packet counter is wrong, we might gotten previous packet, thus we ignore and wait for latest packet if any.
////								 * If other packet didn't arrive we escape by timeout*/
////
////								/*if status or checksum is wrong, no handling just let it wait until timeout, TODO: handling*/
////							}
////						}
//////						eCurrentNbiotTrx->rxLen= strlen(_token);
//////						if(0!= eCurrentNbiotTrx->rxLen)
//////						{
//////							uint16_t _checksum;
//////
//////							eCurrentNbiotTrx->rxLen/= 2;
//////							UTILI_HexStringToBytes(eCurrentNbiotTrx->rxBuffer, _token, eCurrentNbiotTrx->rxLen);
//////
//////							_checksum= MAKEWORD(eCurrentNbiotTrx->rxBuffer[eCurrentNbiotTrx->rxLen- 2], eCurrentNbiotTrx->rxBuffer[eCurrentNbiotTrx->rxLen- 1])
//////									^ UTILI_GetChecksum(0x0000, eCurrentNbiotTrx->rxBuffer, eCurrentNbiotTrx->rxLen- 2);
//////
//////							uint8_t _packetCounter= eCurrentNbiotTrx->rxBuffer[eCurrentNbiotTrx->rxLen- 3];
//////							eCurrentNbiotTrx->rxLen-= 3;/*remove checksum and packet counter*/
//////							if((0x00== eCurrentNbiotTrx->rxBuffer[0])&& (0x00== _checksum)&& (_packetCounter== ucPacketCounter))
//////							{
//////								memmove(eCurrentNbiotTrx->rxBuffer, eCurrentNbiotTrx->rxBuffer+ 1, eCurrentNbiotTrx->rxLen- 1);/*remove status in-front*/
//////								eCurrentNbiotTrx->rxLen-= 1;
//////
//////								nbiot.data.isSent= true;
//////								nbiot.data.isReceived= true;
//////								eCurrentNbiotTrx->txSent= true;
//////								eCurrentNbiotTrx->rxReceived= true;/*bugfix*/
//////								eCurrentNbiotTrx->transactionInProgress= false;
//////								eCurrentNbiotTrx->transactionCompleted= true;
//////							}
//////							else
//////							{
//////								/*if packet counter is wrong, we might gotten previous packet, thus we ignore and wait for latest packet if any.
//////								 * If other packet didn't arrive we escape by timeout*/
//////
//////								/*if status or checksum is wrong, no handling just let it wait until timeout, TODO: handling*/
//////							}
//////						}
////						else/*received with no rx bytes*/
////						{
////							nbiot.data.isSent= true;
////							nbiot.data.isReceived= true;
////							eCurrentNbiotTrx->txSent= true;
////							eCurrentNbiotTrx->rxReceived= false;/*bugfix*/
////							eCurrentNbiotTrx->transactionInProgress= false;
////							eCurrentNbiotTrx->transactionCompleted= true;
////							config.nbiot.transmitFailed++;
////						}
////					}
////					else/*non 2 respond code*/
////					{
////						nbiot.data.isSent= true;
////						nbiot.data.isReceived= true;
////						eCurrentNbiotTrx->txSent= true;
////						eCurrentNbiotTrx->rxReceived= false;/*bugfix*/
////						eCurrentNbiotTrx->transactionInProgress= false;
////						eCurrentNbiotTrx->transactionCompleted= true;
////						config.nbiot.transmitFailed++;
////					}
////				}
//			}
//			else if(NULL!= strstr(_URCMsg, "+UFOTAS:"))
//			{
//				if(0== strcmp(_URCMsg+ strlen("+UFOTAS:"), "0,1"))
//				{
//					nbiot.status.ufotas01Received= true;/*indicate sara-n2 reset*/
//				}
//			}
//			else if(NULL!= strstr(_URCMsg, "+NPSMR:"))
//			{
//				if(0== strcmp(_URCMsg+ strlen("+NPSMR:"), "0"))
//				{
//					nbiot.status.inPowerSavingMode= false;
//				}
//				else if(0== strcmp(_URCMsg+ strlen("+NPSMR:"), "1"))
//				{
//					nbiot.status.inPowerSavingMode= true;
//				}
//			}
//			else if(NULL!= strstr(_URCMsg, "NUESTATS:"))/*special handling for non urc message*//*p/s: " and spaced remove*/
//			{
////				char *_token= strtok(_URCMsg+ strlen("NUESTATS:"), ",");
////				if(0== strcmp(_token, "RADIO"))
////				{
////					_token= strtok(NULL, ",");
////					if(0== strcmp(_token, "Signalpower"))		{ nbiot.status.radio.signalPower= atoi(strtok(NULL, ",")); }
////					else if(0== strcmp(_token, "Totalpower"))	{ nbiot.status.radio.totalPower= atoi(strtok(NULL, ",")); }
////					else if(0== strcmp(_token, "TXpower"))		{ nbiot.status.radio.txPower= atoi(strtok(NULL, ",")); }
////					else if(0== strcmp(_token, "TXtime"))		{ nbiot.status.radio.txTime= config.nbiot.radioTxTimeOffset+ (atol(strtok(NULL, ","))); }
////					else if(0== strcmp(_token, "RXtime"))		{ nbiot.status.radio.rxTime= config.nbiot.radioRxTimeOffset+ (atol(strtok(NULL, ","))); }
////					else if(0== strcmp(_token, "CellID"))		{ nbiot.status.radio.cellID= atol(strtok(NULL, ",")); }
////					else if(0== strcmp(_token, "ECL"))			{ nbiot.status.radio.ecl= (uint8_t)atoi(strtok(NULL, ",")); }
////					else if(0== strcmp(_token, "SNR"))			{ nbiot.status.radio.snr= atoi(strtok(NULL, ",")); }
////					else if(0== strcmp(_token, "EARFCN"))		{ nbiot.status.radio.earfcn= atoi(strtok(NULL, ",")); }
////					else if(0== strcmp(_token, "PCI"))			{ nbiot.status.radio.pci= atoi(strtok(NULL, ",")); }
////					else if(0== strcmp(_token, "RSRQ"))			{ nbiot.status.radio.rsrq= atoi(strtok(NULL, ",")); }
////				}
////				else if(0== strcmp(_token, "BLER"))
////				{
////					_token= strtok(NULL, ",");
////					if(0== strcmp(_token, "RLCULBLER"))				{ nbiot.status.bler.rlcUlBler= (uint16_t)atoi(strtok(NULL, ",")); }
////					else if(0== strcmp(_token, "RLCDLBLER"))		{ nbiot.status.bler.rlcDlBler= (uint16_t)atoi(strtok(NULL, ",")); }
////					else if(0== strcmp(_token, "MACULBLER"))		{ nbiot.status.bler.macUlBler= (uint16_t)atoi(strtok(NULL, ",")); }
////					else if(0== strcmp(_token, "MACDLBLER"))		{ nbiot.status.bler.macDlBler= (uint16_t)atoi(strtok(NULL, ",")); }
////					else if(0== strcmp(_token, "TotalTXbytes"))		{ nbiot.status.bler.totalTxBytes= config.nbiot.blerTotalTxBytesOffset+ atol(strtok(NULL, ",")); }
////					else if(0== strcmp(_token, "TotalRXbytes"))		{ nbiot.status.bler.totalRxBytes= config.nbiot.blerTotalRxBytesOffset+ atol(strtok(NULL, ",")); }
////					else if(0== strcmp(_token, "TotalTXblocks"))	{ nbiot.status.bler.totalTxBlocks= config.nbiot.blerTotalTxBlocksOffset+ atol(strtok(NULL, ",")); }
////					else if(0== strcmp(_token, "TotalRXblocks"))	{ nbiot.status.bler.totalRxBlocks= config.nbiot.blerTotalRxBlocksOffset+ atol(strtok(NULL, ",")); }
////					else if(0== strcmp(_token, "TotalRTXblocks"))	{ nbiot.status.bler.totalRtxBlocks= config.nbiot.blerTotalRtxBlocksOffset+ atol(strtok(NULL, ",")); }
////					else if(0== strcmp(_token, "TotalACK/NACKRX"))	{ nbiot.status.bler.totalAckNackRx= config.nbiot.blerTotalAckNackRxOffset+ atol(strtok(NULL, ",")); }
////				}
////				else if(0== strcmp(_token, "THP"))
////				{
////					_token= strtok(NULL, ",");
////					if(0== strcmp(_token, "RLCUL"))				{ nbiot.status.thp.rlcUl= (uint16_t)atoi(strtok(NULL, ",")); }
////					else if(0== strcmp(_token, "RLCDL"))		{ nbiot.status.thp.rlcDl= (uint16_t)atoi(strtok(NULL, ",")); }
////					else if(0== strcmp(_token, "MACUL"))		{ nbiot.status.thp.macUl= (uint16_t)atoi(strtok(NULL, ",")); }
////					else if(0== strcmp(_token, "MACDL"))		{ nbiot.status.thp.macDl= (uint16_t)atoi(strtok(NULL, ",")); }
////				}
////				else if(0== strcmp(_token, "APPSMEM"))
////				{
////					_token= strtok(NULL, ",");
////					if(NULL!= strstr(_token, "NumFrees"))
////					{
////						/*use NNUESTATS: "APPSMEM", Num Frees only to mark the end of Nuestats URC that comes one by one*/
////						if((true== eCurrentNbiotTrx->transactionInProgress)
////								&&(Trx_Nuestats== eCurrentNbiotTrx->exchangeType))
////						{
////							NBIOT_TrxNuestatsTypeDef *_nuestats;
////							_nuestats= (NBIOT_TrxNuestatsTypeDef *)eCurrentNbiotTrx->rxBuffer;
////							eCurrentNbiotTrx->rxLen= sizeof(NBIOT_TrxNuestatsTypeDef);
////							_nuestats->signalPower= nbiot.status.radio.signalPower;
////							_nuestats->totalPower= nbiot.status.radio.totalPower;
////							_nuestats->txPower= nbiot.status.radio.txPower;
////							_nuestats->cellID= nbiot.status.radio.cellID;
////							_nuestats->ecl= nbiot.status.radio.ecl;
////							_nuestats->snr= nbiot.status.radio.snr;
////							_nuestats->earfcn= nbiot.status.radio.earfcn;
////							_nuestats->pci= nbiot.status.radio.pci;
////							_nuestats->rsrq= nbiot.status.radio.rsrq;
////							_nuestats->rejectType= nbiot.status.cereg.rejectType;
////							_nuestats->rejectCause= nbiot.status.cereg.rejectCause;
////							nbiot.data.isSent= true;
////							nbiot.data.isReceived= true;
////							eCurrentNbiotTrx->txSent= true;
////							eCurrentNbiotTrx->rxReceived= true;
////							eCurrentNbiotTrx->transactionInProgress= false;
////							eCurrentNbiotTrx->transactionCompleted= true;
////						}
////					}
////				}
////				else if(0== strcmp(_token, "CELL"))
////				{
////					/*this should mark the end of neustats query but sometimes we don't get this. so we use appsmem instead*/
////				}
//
//			}
//			else if(NULL!= strstr(_URCMsg, "+NCONFIG:"))
//			{
//				char *_token= strtok(_URCMsg+ strlen("+NCONFIG:"), ",");
//				if(0== strcmp(_token, "AUTOCONNECT"))						{ nbiot.status.nconfig.autoconnect= (0== strcmp(strtok(NULL, ","), "TRUE"))? 1: 0; }
//				else if(0== strcmp(_token, "CR_0354_0338_SCRAMBLING"))		{ nbiot.status.nconfig.cr03540338Scrambling= (0== strcmp(strtok(NULL, ","), "TRUE"))? 1: 0; }
//				else if(0== strcmp(_token, "CR_0859_SI_AVOID"))				{ nbiot.status.nconfig.cr0859CiAvoid= (0== strcmp(strtok(NULL, ","), "TRUE"))? 1: 0; }
//				else if(0== strcmp(_token, "COMBINE_ATTACH"))				{ nbiot.status.nconfig.combineAttach= (0== strcmp(strtok(NULL, ","), "TRUE"))? 1: 0; }
//				else if(0== strcmp(_token, "CELL_RESELECTION"))				{ nbiot.status.nconfig.cellReselection= (0== strcmp(strtok(NULL, ","), "TRUE"))? 1: 0; }
//				else if(0== strcmp(_token, "ENABLE_BIP"))					{ nbiot.status.nconfig.enableBip= (0== strcmp(strtok(NULL, ","), "TRUE"))? 1: 0; }
//				else if(0== strcmp(_token, "NAS_SIM_POWER_SAVING_ENABLE"))	{ nbiot.status.nconfig.NASSimPowerSavingEnable= (0== strcmp(strtok(NULL, ","), "TRUE"))? 1: 0; }
//				else if(0== strcmp(_token, "RLF_UPDATE"))					{ nbiot.status.nconfig.rlfUpdate= (0== strcmp(strtok(NULL, ","), "TRUE"))? 1: 0; }
//			}
//			else if(NULL!= strstr(_URCMsg, "+UTEST:"))
//			{
//				char *_token= strtok(_URCMsg+ strlen("+UTEST:"), ",");
//				nbiot.status.utest.par1= atoi(_token);
//				nbiot.status.utest.par2= atoi(strtok(NULL, ","));
//				if(2== ucUTestMode)
//				{
//					nbiot.status.utest.min= (float)atoi(strtok(NULL, ","));
//					nbiot.status.utest.avg= (float)atoi(strtok(NULL, ","));
//					nbiot.status.utest.max= (float)atoi(strtok(NULL, ","));
//				}
//				else if(3== ucUTestMode)
//				{
//					nbiot.status.utest.par3= atoi(strtok(NULL, ","));
//				}
//			}
//			else if(NULL!= strstr(_URCMsg, "+CMEERROR"))
//			{
//				nbiot.status.cmeErrorReceived= true;/*513 module not registered*/
//				nbiot.status.cmeErrorType= atoi(_URCMsg+ strlen("+CMEERROR:"));
//			}
//
//			BC66_PHY_URCMsg_Dequeue();
//		}
//	}
//}
//
//const char *rx_reset[]= 		{"RbbRDY"};
//const char *rx_resetFull[]= 	{NULL, "F1:", "V0:", "00:", "01:", "U0:", "T0:", "Leaving the BROM" "OK"};
//const char *rx_reboot_part0[]= 	{"REBOOTING"};
//const char *rx_reboot_part1[]= 	{"OK", "OK", "REBOOTING"};
//const char *rx_reboot_part2[]= 	{NULL, "REBOOT_CAUSE_APPLICATION_AT", "u-blox ", "OK"};
//const char *rx_EchoATE0[]=		{"ATE0","OK"};
//const char *rx_ATI[]=			{"Quectel_Ltd","Quectel_BC66", NULL, "OK"};
//const char *rx_EchoOK[]=		{"ATOK"};/*echo like "AT+IPR=115200"+"OK" will get reduced to "ATOK" cos "+IPR=115200" is treated as URCMsg*/
//const char *rx_OK[]= 			{"OK", "OK", "OK", "OK", "OK", "OK"};
//const char *socket_OK[]= 		{"0", "OK"};
//const char *socketRx_OK[]= 		{"0,0", "OK"};
////const char *rx_NUESTATS[]= 		{"NUESTATS: \"CELL\"", "OK"};
//const char *rx_CIMI[]= 			{NULL, "OK"};
//const char *rx_CGMR[]= 			{NULL, "OK"};
//
//void NBIOT_LowLevelTask(void)
//{
//	static uint32_t _baudrateToSet= CFG_NBIOT_DFT_BAUDRATE;
//	static bool cgattSetFlag= false;
//	//NBIOT_URCHandler();
//	BC66_PHY_Job();
//	NBIOT_URCHandler();//or put b4 and after to increase redundancy
//	NBIOT_ResetHandler();
//
//	if(BC66_PHY_STATUS_BUSY== BC66_PHY_GetJobStatus())
//	{
//		return;
//	}
//
//	switch(nbiot.state)
//	{
//		case RESET_STATE:
//			NBIOT_StatusInit();
//			BC66_PHY_PrepareRx();//receive interrupt
//			BC66_PHY_PowerUp();
//			BC66_PHY_Reset();
//			LL_mDelay(500);/*ignore startup message cos it might be in different baudrate*/
//			//BC66_PHY_TxRxJob(NULL, 0, NULL, 0, 0);/*to prevent task from sleep when we are moving to next case.*/
//			nbiot.state= 0;
//			break;
//
//		case 0:
//			BC66_PHY_Job();/*just place this here to empty queue from POR rubbish*/
//			DBG_Print("LPUART1 Baudrate: %d .\r\n", LPUART1_GetBaudrate());
//			if(9600== _baudrateToSet)
//			{
//				BC66_PHY_TxRxJob("AT+IPR=9600\r\n", 1, rx_EchoOK, 2, 1);
//			}
//			else if(115200== _baudrateToSet)
//			{
//				BC66_PHY_TxRxJob("AT+IPR=115200\r\n", 1, rx_EchoOK, 2, 1);
//			}
//			nbiot.state= 1;
//			break;
//
//		case 1:
//			if(BC66_PHY_STATUS_SUCCESS!= BC66_PHY_GetJobStatus())
//			{
//				if(9600== LPUART1_GetBaudrate())
//				{
//					BC66_PHY_InitBaudrate(115200);
//				}
//				else if(115200== LPUART1_GetBaudrate())
//				{
//					BC66_PHY_InitBaudrate(9600);
//				}
//				nbiot.state= RESET_STATE;
//			}
//			else
//			{
//				if(_baudrateToSet!= LPUART1_GetBaudrate())
//				{
//					BC66_PHY_InitBaudrate(_baudrateToSet);
//				}
//				LL_mDelay(300);/*need some delay for baud change i guess*/
//				BC66_PHY_TxRxJob("ATE0\r\n", 2, rx_EchoATE0, 5, 2);/*disable echo*/
//				nbiot.state= 2;
//			}
//			break;
//
//		case 2:
//			DBG_Print("LPUART1 Baudrate: %d .\r\n", LPUART1_GetBaudrate());
//			BC66_PHY_TxRxJob2("ATI\r\n", 4, rx_ATI, 5, 2, (char *)nbiot.BC66Info);
//			nbiot.state= 3;
//			break;
//
//		case 3:
//			BC66_PHY_TxRxJob("AT+CGSN=1\r\n", 1, rx_OK, 5, 2);/*get product serial number*/
//			nbiot.state= 4;
//			break;
//
//		case 4:
//			tfp_sprintf((char *)pucNbiotBuffer, "AT+QCGDEFCONT=\"IP\",\"%s\"\r\n", config.info.apn);/*set APN*/
//			BC66_PHY_TxRxJob(pucNbiotBuffer, 1, rx_OK, 5, 2);
//			nbiot.state= 5;
//			break;
//
//		case 5:
//			BC66_PHY_TxRxJob("AT+CFUN=0,1\r\n", 1, rx_OK, 5, 2);/*set minimum functionality after subsequent reset*/
//			nbiot.state= 6;
//			break;
//
//		case 6:
//			BC66_PHY_TxRxJob("AT+QRST=1\r\n", 1, rx_reset, 5, 2);/*reset*/
//			nbiot.state= 7;
//			break;
//
//		case 7:
//			BC66_PHY_TxRxJob(NULL, 5, rx_OK, 3, 0);/*emulate delay after reset*/
//			nbiot.state= 8;
//			break;
//
//		case 8:
//			BC66_PHY_Job();/*just place this here to empty queue from POR rubbish*/
//			BC66_PHY_TxRxJob("ATE0\r\n", 2, rx_EchoOK, 5, 2);/*disable echo*/
//			nbiot.state= 10;
//			break;
//
//		case 10:
//			BC66_PHY_TxRxJob("AT+CMEE=1\r\n", 1, rx_OK, 5, 2);/*enable +CMEE URC and use numeric values*/
//			nbiot.state= 11;
//			break;
//
//		case 11:
//			BC66_PHY_TxRxJob("AT+CGPADDR=1\r\n", 1, rx_OK, 5, 2);/*show pdp address*/
//			nbiot.state= 12;
//			break;
//
//		case 12:
//			BC66_PHY_TxRxJob("AT+CEREG=5\r\n", 1, rx_OK, 5, 2);/*enable cereg urc*/
//			nbiot.state= 13;
//			break;
//
//		case 13:
//			BC66_PHY_TxRxJob("AT+CSCON=1\r\n", 1, rx_OK, 5, 2);/*enable cereg urc*/
//			nbiot.state= 14;
//			break;
//
//		case 14:
//			if(0== config.nbiot.periodicTau)
//			{
//				/*invalid value, skip*/
//				BC66_PHY_TxRxJob(NULL, 0, NULL, 0, 0);/*to prevent task from sleep when we are moving to next case.*/
//			}
//			else
//			{
//				tfp_sprintf((char *)pucNbiotBuffer, "AT+CPSMS=1,,,\""BYTE_TO_BINARY_PATTERN"\",\""BYTE_TO_BINARY_PATTERN"\"\r\n",
//						BYTE_TO_BINARY(NBIOT_UTIL_SecondsToGPRSTimer3(config.nbiot.periodicTau)),
//						BYTE_TO_BINARY(NBIOT_UTIL_SecondsToGPRSTimer2(config.nbiot.activeTime)));
//
//				BC66_PHY_TxRxJob(pucNbiotBuffer, 1, rx_OK, 5, 2);
//			}
//			nbiot.state= 15;
//			break;
//
//		case 15:
//			if((0== config.nbiot.pagingTime)|| (0== config.nbiot.edrx))
//			{
//				/*invalid value, skip*/
//				BC66_PHY_TxRxJob(NULL, 0, NULL, 0, 0);/*to prevent task from sleep when we are moving to next case.*/
//			}
//			else
//			{
//				tfp_sprintf((char *)pucNbiotBuffer, "AT+CEDRXS=1,5,\""NIBBLE_TO_BINARY_PATTERN"\",\""NIBBLE_TO_BINARY_PATTERN"\"\r\n",
//						NIBBLE_TO_BINARY(NBIOT_UTIL_MilisecondsToPagingTime(config.nbiot.pagingTime)),
//						NIBBLE_TO_BINARY(NBIOT_UTIL_MilisecondsToEDrx(config.nbiot.edrx)));
//
//				BC66_PHY_TxRxJob(pucNbiotBuffer, 1, rx_OK, 5, 2);
//			}
//			nbiot.state= 16;
//			break;
//
//		case 16:
//			BC66_PHY_TxRxJob("AT+CFUN=1\r\n", 1, rx_OK, 5, 2);
//			nbiot.state= 17;
//			break;
//
//		case 17:
//			if((true== nbiot.status.cmeErrorReceived)&& (4== nbiot.status.cmeErrorType))/*cfun=1 cannot execute could be cos of sim card not available*/
//			{
//				/*disable nbiot*/
//				BC66_PHY_TxRxJob(NULL, 0, NULL, 0, 0);/*to prevent task from sleep when we are moving to next case.*/
//				nbiot.state= DISABLE_NBIOT;
//			}
//			else
//			{
//				BC66_PHY_TxRxJob(NULL, 5, rx_OK, 3, 0);/*emulate delay*///for CFUN to power up
//				nbiot.state= 18;
//			}
//			break;
//
//		case 18:
//			BC66_PHY_TxRxJob("AT+QCCID\r\n", 1, rx_OK, 10, 2);
//			nbiot.state= 19;
//			break;
//
//		case 19:
//			BC66_PHY_TxRxJob2("AT+CIMI\r\n", 2, rx_CIMI, 5, 2, config.info.imsi);
//			nbiot.state= 20;
//			nbiot.enable= true;/*TODO: remove this*/
//			break;
//
//		case 20:/*here we check whether we need to enable radio or not. Previously we just need to populate until CCID.*/
////			if(true== nbiot.enable)
////			{
////				bDoBackoff= true;/*for every failed network attachement, we implement back-off before restarting Sara*/
////				nbiot.state= 21;
////				BC66_PHY_TxRxJob(NULL, 0, NULL, 0, 0);/*to prevent task from sleep when we are moving to next case.*/
////			}
////			else
////			{
////				/*disable nbiot*/
////				bDoBackoff= false;/*no need to back off, cos we turn off not because of failed network search.*/
////				BC66_PHY_TxRxJob(NULL, 0, NULL, 0, 0);/*to prevent task from sleep when we are moving to next case.*/
////				nbiot.state= DISABLE_NBIOT;
////			}
////			break;
//
//		case 21:/*wait for automatic network registration*/
//			BC66_PHY_TxRxJob(NULL, 5, rx_OK, config.nbiot.delayBetweenCSQ, 0);/*emulate delay*///TODO: determine delay
//			nbiot.state= 22;
//			break;
//
//		case 22:/*check signal strength*/
//			nbiot.status.rssi = 99;
//			BC66_PHY_TxRxJob("AT+CSQ\r\n", 1, rx_OK, 5, 2);
//			nbiot.status.csqAttemptCount++;
//			nbiot.state= 23;
//			break;
//
//		case 23:/*delibrate if we're connected or not*/
//			if(false== NBIOT_NetworkIsRegistered())
//			{
//				if((0!= config.nbiot.maximumCSQRetry)/*if 0, we never turn off sara module*/
//					&&(
//							(config.nbiot.maximumCSQRetry< nbiot.status.csqAttemptCount)/*we going to stop trying*/
//							||(Network_Registration_Unknown== nbiot.status.cereg.regStatus)/*sara it self has stopped trying (it will auto retry later though)*/
//						)
//					)
//				{
//					/*disable nbiot*/
//					nbiot.state= DISABLE_NBIOT;
//				}
//				else/*wait and check signal/network*/
//				{
//					nbiot.state= 21;
//				}
//			}
//			else/*successfully registered*/
//			{
//				if(0!= nbiot.status.csqAttemptCount)
//				{
//					nbiot.status.csqAttemptCount= 0;
//				}
//				nbiot.state= 30;
//			}
//			BC66_PHY_TxRxJob(NULL, 0, NULL, 0, 0);/*to prevent task from sleep when we are moving to next case.*/
//			break;
//
//		case 30:/*config LwM2M*/
//			tfp_sprintf((char *)pucNbiotBuffer, "AT"
//					"+QLWCONFIG=0,\"%s\",\"%s\""/*server ip:port*/
//					",\"GKM_TEST_urn:imei:867997030045487\",900,3"
//					//",\"urn:imei:867997030045487\",\"30313233343536373839\" "
//					"\r\n", nbiot.coapIP, nbiot.coapPort);
//			BC66_PHY_TxRxJob(pucNbiotBuffer, 1, rx_OK, 5, 2);
////			BC66_PHY_TxRxJob("AT+QLWCONFIG=0"
////					",\"223.25.247.73\""
////					",5603"
////					",\"GKM_TEST_urn:imei:867997030045487\",900,3"
////					//",\"urn:imei:867997030045487\",\"30313233343536373839\" "
////					"\r\n", 1, rx_OK, 5, 2);
////			BC66_PHY_TxRxJob("AT+QLWCONFIG=0"
////					",\"leshan.eclipseprojects.io\""
////					",5684"
////					",\"GKM_TEST_urn:imei:867997030045487\",900,0"
////					",\"GKM_TEST_urn:imei:867997030045487\",\"30313233343536373839\" "
////					"\r\n", 1, rx_OK, 5, 2);
//			nbiot.state= 31;
//			break;
//
//		case 31:/*Execute register*/
//			BC66_PHY_TxRxJob("AT+QLWREG\r\n", 1, rx_OK, 5, 2);
//			nbiot.state= 32;
//			break;
////
////		case 32:
////			break;
////
////		case 50:
////			BC66_PHY_TxRxJob("AT+CEER\r\n", 1, rx_OK, 5, 2);/*this will give us extended error report*/
////			nbiot.state= 51;
////			break;
////
////		case 51:
////			break;
////
//////		case 11:
//////#ifndef SOFTRADIO
//////			tfp_sprintf((char *)pucNbiotBuffer, "AT+NCDP=\"%s\"\r\n", config.info.cdpIP);
//////#else
//////			tfp_sprintf((char *)pucNbiotBuffer, "AT+NCDP=%s\r\n", config.info.cdpIP);
//////#endif
//////			BC66_PHY_TxRxJob(pucNbiotBuffer, 1, rx_OK, 10, 2);/*cfun must be 0 before issuing NCDP, and only effective after reboot*/
//////			nbiot.state= 12;
//////			break;
//////
//////		case 12:
//////#ifndef SOFTRADIO
//////			BC66_PHY_TxRxJob("AT+NCONFIG=\"AUTOCONNECT\",\"FALSE\"\r\n", 1, rx_OK, 10, 2);//TODO: check diff in performance/power consumption
//////			nbiot.state= 13;
//////			break;
//////
//////		case 13:
//////			BC66_PHY_TxRxJob("AT+NCONFIG=\"NAS_SIM_POWER_SAVING_ENABLE\",\"TRUE\"\r\n", 1, rx_OK, 10, 2);//TODO: check diff in performance/power consumption
//////			nbiot.state= 14;
//////			break;
//////
//////		case 14:
//////			BC66_PHY_TxRxJob("AT+NCONFIG=\"CR_0354_0338_SCRAMBLING\",\"TRUE\"\r\n", 1, rx_OK, 10, 2);//TODO: check diff in performance/power consumption
//////			nbiot.state= 15;
//////			break;
//////#endif
//////
//////		case 15:
//////			BC66_PHY_TxRxJob("AT+NRB\r\n", 1, rx_reboot_part0, 10, 2);
//////			nbiot.status.ufotas01Received= false;
//////			nbiot.status.isWaitingForUfotas01= true;
//////			nbiot.state= 16;
//////			break;
//////
//////		case 16:
//////#ifndef SOFTRADIO
//////#ifndef SOFTESTRADIO
//////			BC66_PHY_TxRxJob(NULL, 4, rx_reboot_part2, 10, 2);
//////			nbiot.state= 20;
//////			break;
//////
//////		case 20:
//////			if(false== nbiot.status.ufotas01Received)
//////			{
//////				/*wait for ufotas 0,1*/
//////				BC66_PHY_TxRxJob(NULL, 0, NULL, 0, 0);/*to prevent task from sleep when we are moving to next case.*/
//////			}
//////			else
//////			{
//////				nbiot.status.ufotas01Received= false;
//////				nbiot.status.isWaitingForUfotas01= false;
//////				BC66_PHY_TxRxJob(NULL, 5, rx_OK, 2, 0);/*emulate delay(needed?)*/
//////				nbiot.state= 30;
//////			}
//////			break;
//////#endif
//////#endif
//////
//////		case 30:
//////#ifndef SOFTESTRADIO
//////			BC66_PHY_Job();/*just place this here to empty queue from sara POR rubbish*/
//////			BC66_PHY_TxRxJob("AT+CFUN=0\r\n", 1, rx_OK, (3* 60), 2);/*keep minimum functionality during setting up, to save power. Can take up to 3 minutes.*/
//////#else
//////			BC66_PHY_TxRxJob("AT+CFUN=0\r\n", 1, rx_OK, 3, 2);/*keep minimum functionality during setting up, to save power. Can take up to 3 minutes.*/
//////#endif
//////			nbiot.state= 31;
//////			break;
//////
//////		case 31:
//////			BC66_PHY_TxRxJob("AT+CMEE=1;+NCONFIG?\r\n", 1, rx_OK, 10, 2);
//////			nbiot.state= 32;
//////			break;
//////
//////		case 32:
//////			tfp_sprintf((char *)pucNbiotBuffer, "AT+CGDCONT=1,\"IP\",\"%s\"\r\n", config.info.apn);
//////			BC66_PHY_TxRxJob(pucNbiotBuffer, 1, rx_OK, 10, 2);
//////			nbiot.state= 33;
//////			break;
//////
//////		case 33:
//////			BC66_PHY_TxRxJob("AT+CGPADDR=1\r\n", 1, rx_OK, 10, 2);
//////			nbiot.state= 40;
//////			break;
//////
//////		case 40:
//////			BC66_PHY_TxRxJob("AT+NSMI=1\r\n", 1, rx_OK, 10, 2);
//////			nbiot.state= 41;
//////			break;
//////
//////		case 41:
//////			BC66_PHY_TxRxJob("AT+NNMI=1\r\n", 1, rx_OK, 10, 2);
//////			nbiot.state= 42;
//////			break;
//////
//////		case 42:
//////#ifndef SOFTRADIO
//////			BC66_PHY_TxRxJob("AT+NPSMR=1\r\n", 1, rx_OK, 10, 2);
//////			nbiot.state= 51;
//////			break;
//////#endif
//////
//////		case 51:
//////			BC66_PHY_TxRxJob("AT+CGSN=1\r\n", 1, rx_OK, 10, 2);
//////			nbiot.state= 52;
//////			break;
//////
//////		case 52:
//////#ifndef SOFTRADIO
//////			BC66_PHY_TxRxJob("AT+CEREG=5\r\n", 1, rx_OK, 10, 2);/*enable cereg urc*/
//////#else
//////			BC66_PHY_TxRxJob("AT+CEREG=1\r\n", 1, rx_OK, 10, 2);/*enable cereg urc*/
//////#endif
//////			nbiot.state= 53;
//////			break;
////
////		case 53:
////#ifndef SOFTRADIO
////			//BC66_PHY_TxRxJob(NBIOT_UTIL_EncodeCPSMS(METER_LOG_GetLogTickType(), config.nbiot.transmissionTickValue, 120), 1, rx_OK, 10, 2);/*cpsms*/
////			//gune ni- > BC66_PHY_TxRxJob(NBIOT_UTIL_EncodeCPSMS(Hour, 1, 120), 1, rx_OK, 10, 2);/*cpsms*/
////			//BC66_PHY_TxRxJob(pucNbiotBuffer, 1, rx_OK, 10, 2);
////
////			if(0== config.nbiot.periodicTau)
////			{
////				/*invalid value, skip*/
////				BC66_PHY_TxRxJob(NULL, 0, NULL, 0, 0);/*to prevent task from sleep when we are moving to next case.*/
////			}
////			else
////			{
////				tfp_sprintf((char *)pucNbiotBuffer, "AT+CPSMS=1,,,\""BYTE_TO_BINARY_PATTERN"\",\""BYTE_TO_BINARY_PATTERN"\"\r\n",
////						BYTE_TO_BINARY(NBIOT_UTIL_SecondsToGPRSTimer3(config.nbiot.periodicTau)),
////						BYTE_TO_BINARY(NBIOT_UTIL_SecondsToGPRSTimer2(config.nbiot.activeTime)));
////
////				BC66_PHY_TxRxJob(pucNbiotBuffer, 1, rx_OK, 10, 2);
////			}
////			nbiot.state= 54;
////			break;
////
////		case 54:
////			//BC66_PHY_TxRxJob("AT+NPTWEDRXS=1,5,\"0111\",\"0101\"\r\n", 1, rx_OK, 10, 2);
////			//BC66_PHY_TxRxJob(pucNbiotBuffer, 1, rx_OK, 10, 2);
////
////			if((0== config.nbiot.pagingTime)|| (0== config.nbiot.edrx))
////			{
////				/*invalid value, skip*/
////				BC66_PHY_TxRxJob(NULL, 0, NULL, 0, 0);/*to prevent task from sleep when we are moving to next case.*/
////			}
////			else
////			{
////				tfp_sprintf((char *)pucNbiotBuffer, "AT+NPTWEDRXS=1,5,\""NIBBLE_TO_BINARY_PATTERN"\",\""NIBBLE_TO_BINARY_PATTERN"\"\r\n",
////						NIBBLE_TO_BINARY(NBIOT_UTIL_MilisecondsToPagingTime(config.nbiot.pagingTime)),
////						NIBBLE_TO_BINARY(NBIOT_UTIL_MilisecondsToEDrx(config.nbiot.edrx)));
////
////				BC66_PHY_TxRxJob(pucNbiotBuffer, 1, rx_OK, 10, 2);
////			}
////			nbiot.state= 55;
////			break;
////#endif
////
////		case 55:
////#ifndef SOFTESTRADIO
////			BC66_PHY_TxRxJob("AT+CFUN=1\r\n", 1, rx_OK, (3* 60), 2);/*we are ready to go full functionality, CFUN can take up to 3 minutes.*/
////#else
////			BC66_PHY_TxRxJob("AT+CFUN=1\r\n", 1, rx_OK, 3, 2);/*we are ready to go full functionality, CFUN can take up to 3 minutes.*/
////#endif
////			nbiot.status.cmeErrorReceived= false;/*check for cmeError received*/
////			nbiot.state= 56;
////			break;
////
////		case 56:
////			if((true== nbiot.status.cmeErrorReceived)&& (4== nbiot.status.cmeErrorType))/*cfun=1 cannot execute could be cos of sim card not available*/
////			{
////				/*disable nbiot*/
////				BC66_PHY_TxRxJob(NULL, 0, NULL, 0, 0);/*to prevent task from sleep when we are moving to next case.*/
////				nbiot.state= DISABLE_NBIOT;
////			}
////			else
////			{
////				BC66_PHY_TxRxJob(NULL, 0, NULL, 0, 0);/*to prevent task from sleep when we are moving to next case.*/
////				nbiot.state= 57;
////			}
////			break;
////
////		case 57:
////#ifndef SOFTRADIO
////			BC66_PHY_TxRxJob("AT+CCID\r\n", 1, rx_OK, 10, 2);/*get simcard ccid*/
////			nbiot.state= 58;
////			break;
////#endif
////
////		case 58:
////#ifndef SOFTRADIO
////			BC66_PHY_TxRxJob2("AT+CIMI\r\n", 2, rx_CIMI, 10, 2, config.info.imsi);
////			nbiot.state= 59;
////			break;
////
////		case 59:/*here we check whether we need to enable radio or not. Previously we just need to populate until CCID.*/
////			if(true== nbiot.enable)
////			{
////				bDoBackoff= true;/*for every failed network attachement, we implement back-off before restarting Sara*/
////				nbiot.state= 60;
////				BC66_PHY_TxRxJob(NULL, 0, NULL, 0, 0);/*to prevent task from sleep when we are moving to next case.*/
////			}
////			else
////			{
////				/*disable nbiot*/
////				bDoBackoff= false;/*no need to back off, cos we turn off not because of failed network search.*/
////				BC66_PHY_TxRxJob(NULL, 0, NULL, 0, 0);/*to prevent task from sleep when we are moving to next case.*/
////				nbiot.state= DISABLE_NBIOT;
////			}
////			break;
////#endif
////
////		case 60:
////			nbiot.status.cgpaddrCnt= 0;
////			nbiot.status.csqAttemptCount= 0;
////
////			BC66_PHY_TxRxJob("AT+CGATT=1\r\n", 1, rx_OK, 10, 2);
////			cgattSetFlag= true;
////			config.nbiot.attachCount++;
////			nbiot.state= 61;
////			break;
////
////		case 61:/*wait for automatic network registration*/
////#ifndef SOFTESTRADIO
////			BC66_PHY_TxRxJob(NULL, 5, rx_OK, config.nbiot.delayBetweenCSQ, 0);/*emulate delay*///TODO: determine delay
////#endif
////			nbiot.state= 62;
////#ifndef SOFTESTRADIO
////			break;
////#endif
////
////		case 62:
////			if(false== NBIOT_NetworkIsRegistered())
////			{
////				if((0!= config.nbiot.maximumCSQRetry)/*if 0, we never turn off sara module*/
////					&&(
////							(config.nbiot.maximumCSQRetry< nbiot.status.csqAttemptCount)/*we going to stop trying*/
////							||(Network_Registration_Unknown== nbiot.status.cereg.regStatus)/*sara it self has stopped trying (it will auto retry later though)*/
////						)
////					)
////				{
////					/*disable nbiot*/
////					BC66_PHY_TxRxJob(NULL, 0, NULL, 0, 0);/*to prevent task from sleep when we are moving to next case.*/
////					nbiot.state= DISABLE_NBIOT;
////				}
////				else/*check network*/
////				{
////					nbiot.status.rssi = 99;
////					//BC66_PHY_TxRxJob("AT+CSQ;+CPSMS=1,,,\"00000110\",\"00100010\";+NPTWEDRXS=1,5,\"0000\",\"0101\";+NCONFIG=\"NAS_SIM_POWER_SAVING_ENABLE\",\"TRUE\";+NCONFIG=\"AUTOCONNECT\",\"FALSE\";+NCONFIG=\"NAS_SIM_POWER_SAVING_ENABLE\",\"TRUE\"\r\n", 6, rx_OK, 10, 2);
////					BC66_PHY_TxRxJob("AT+CSQ\r\n", 1, rx_OK, 10, 2);
////					nbiot.status.csqAttemptCount++;
////					nbiot.state= 61;
////				}
////			}
////			else/*successfully registered*/
////			{
////				if(0!= nbiot.status.csqAttemptCount)
////				{
////					nbiot.status.csqAttemptCount= 0;
////				}
////				BC66_PHY_TxRxJob(NULL, 0, NULL, 0, 0);/*to prevent task from sleep when we are moving to next case.*/
////#ifndef SOFTRADIO
////				nbiot.state= NETWORK_SERVICE_CONFIG_STATE;
////#else
////				nbiot.state= WAIT_FOR_REQUEST_STATE;
////#endif
////			}
////			break;
////
////		case NETWORK_SERVICE_CONFIG_STATE:
////			if(NBIOT_NetworkIsRegistered())
////			{
////				BC66_PHY_TxRxJob("AT+CEDRXRDP\r\n", 1, socket_OK, 10, 0);
////				if(Coap== config.nbiot.exchangeType)
////				{
////					nbiot.state= 70;
////				}
////				else
////				{
////					nbiot.state= WAIT_FOR_REQUEST_STATE;
////				}
////			}
////			break;
////
////		case 70:
////			BC66_PHY_TxRxJob("AT+NUESTATS=\"ALL\"\r\n", 1, rx_OK, 10, 1);/*since the reply is big, it is treated as URC(special)*/
////			nbiot.state= 71;
////			break;
////
////		case 71:
////			/*create socket to try to drop rrc using socket transmission(drop not supported by coap)*/
////			BC66_PHY_TxRxJob("AT+NSOCR=\"DGRAM\",17,42000,1\r\n", 1, rx_OK, 10, 1);/*42000 is listening port, cannot be 5683*/
////			nbiot.state= 72;
//////			BC66_PHY_TxRxJob("AT+NPING=\"223.25.247.73\"\r\n", 1, rx_OK, 10, 0);
//////			nbiot.state= 72;
//////			//retturn= +NPING: "223.25.247.73",112,7201
//////			break;
////			break;
////
////		case 72:
////			tfp_sprintf((char *)pucNbiotBuffer, "AT"
////					"+UCOAP=0,\"%s\",\"%s\";"/*server ip:port*/
////					"+UCOAP=3,\"0\";"/*current profile number*/
////					"+UCOAP=4,\"1\""/*current profile valid flag*/
////					"\r\n", nbiot.coapIP, nbiot.coapPort);
////			BC66_PHY_TxRxJob(pucNbiotBuffer, 3, rx_OK, 10, 0);
////			nbiot.state= 73;
////			break;
////
////		case 73:
////			BC66_PHY_TxRxJob("AT"
////					"+UCOAP=2,\"0\",\"0\";"/*option mask*/
////					"+UCOAP=2,\"1\",\"0\";"/*option mask*/
////					"+UCOAP=2,\"2\",\"1\";"/*option mask*/
////					"+UCOAP=2,\"3\",\"1\";"/*option mask*/
////					"+UCOAP=2,\"4\",\"1\""/*option mask*/
////					"\r\n", 5, rx_OK, 10, 0);
////			//nbiot.state= 74;WAIT_FOR_REQUEST_STATE
////			nbiot.state= WAIT_FOR_REQUEST_STATE;
////			break;
////
////		case 74:
////			BC66_PHY_TxRxJob("AT"
////					//"+UCOAP=6,\"0\";"/*store profile*/
////					//"+UCOAP=5,\"0\";"/*restore profile*/
//////					"+UCOAP?"/*read current coap*//*+UCOAP? is dangerous, please handle the replies or use delay to receive all the replies BEFORE put the state to "WAIT_FOR_REQUEST_STATE"*/
//////					"+USELCP=1"/*select coap-at*/
////					"\r\n", 1, rx_OK, 10, 0);
//////			nbiot.state= 75;
//////			break;
//////
//////		case 75:
//////			BC66_PHY_TxRxJob("AT"
//////					"+UCOAP=1,\"/hello\";"/*uri*/
//////					"+UCOAPC=1"/*coap GET*/
//////					"\r\n", 2, rx_OK, 10, 0);
////			nbiot.state= WAIT_FOR_REQUEST_STATE;
////			break;
////
////		case 80:/*rrc drop experiment*/
////			tfp_sprintf((char *)pucNbiotBuffer, "AT+NSOSTF=0,\"%s\",%s,0x200,0,\"\"\r\n", nbiot.coapIP, nbiot.coapPort);
////			BC66_PHY_TxRxJob(pucNbiotBuffer, 2, socketRx_OK, 10, 0);
////#ifndef SOFTESTRADIO
////			nbiot.state= 81;
////			break;
////		case 81:/*based on observation, we kinda need a bit delay after rrc dropped*/	/*delay between consecutive transmission*/
////			BC66_PHY_TxRxJob(NULL, 5, rx_OK, config.nbiot.rrcDroppedDelay, 0);/*emulate delay*///TODO: determine delay
////#endif
////			if((0!= config.nbiot.lateReplyTimeout)&& ((&eNoNbiotTrx)!= eCurrentNbiotTrx))
////			{
////				/*need to catch reply after rrc dropped(because network is bad)*/
////				NBIOT_SetTimeout(config.nbiot.lateReplyTimeout);
////				nbiot.state= 82;
////			}
////			else
////			{
////				nbiot.state= WAIT_FOR_REQUEST_STATE;
////				break;
////			}
////			/*continue cos we don't want to miss any cycle checking for reply*/
////		case 82:
////			if((&eNoNbiotTrx)!= eCurrentNbiotTrx)
////			{
////				if(true==eCurrentNbiotTrx->transactionInProgress)/*transaction timeout*/
////				{
////					if(true== NBIOT_IsTimeout())
////					{
////						eCurrentNbiotTrx->transactionInProgress= false;
////						eCurrentNbiotTrx->transactionCompleted= true;
////						config.nbiot.transmitFailed++;
////					}
////				}
////
////			    if(true== eCurrentNbiotTrx->transactionCompleted)/*transaction completed*/
////				{
////					if(NULL!= eCurrentNbiotTrx->TransactionCompletedCb)
////					{
////						eCurrentNbiotTrx->TransactionCompletedCb();
////					}
////					eCurrentNbiotTrx= &eNoNbiotTrx;
////					nbiot.state= WAIT_FOR_REQUEST_STATE;
////				}
////			    else if((false== eCurrentNbiotTrx->transactionCompleted)&& (false==eCurrentNbiotTrx->transactionInProgress))/*just in case we fall into this, highly unlikely*/
////			    {
////					eCurrentNbiotTrx= &eNoNbiotTrx;
////					nbiot.state= WAIT_FOR_REQUEST_STATE;
////			    }
////			}
////			break;
////
////		case DISABLE_NBIOT:
////			while(1);
////			BC66_PHY_TxRxJob("AT+CGATT=0;\r\n", 1, rx_OK, 10, 2);
////			if(true== cgattSetFlag)
////			{
////				cgattSetFlag= false;
////				config.nbiot.disattachCount++;
////			}
////			nbiot.state= 83;
////			break;
////		case 83:
////			//BC66_PHY_SetRxTxPinOD(true);/*sara rx suck mcu tx current, but in new board, setting to OD would actually intermittently suck current*/
////			BC66_PHY_TxRxJob("AT+CFUN=0\r\n", 1, rx_OK, 10, 2);
////
////			ulNbiotBackOffTimestamp_s= UTILI_sTimeStamp();
////			nbiot.enable= false;
////			NBIOT_SaveSaraN2Context();/*save previous tx/rx time*/
////			nbiot.state= WAIT_FOR_ENABLE_STATE;
////			break;
////
////		case WAIT_FOR_ENABLE_STATE:
////			/*first we remove whatever transaction in queue/ in process*/
////		    if((0!= NBIOT_QueueDepth())&& (false== eCurrentNbiotTrx->transactionInProgress))
////		    {
////		    	eCurrentNbiotTrx= NBIOT_Dequeue();
////				eCurrentNbiotTrx->transactionInProgress= false;
////				eCurrentNbiotTrx->transactionCompleted= true;
////		    }
////		    else if((true==	eCurrentNbiotTrx->transactionInProgress))
////		    {
////				eCurrentNbiotTrx->transactionInProgress= false;
////				eCurrentNbiotTrx->transactionCompleted= true;
////		    }
////		    if(true== eCurrentNbiotTrx->transactionCompleted)/*transaction completed*/
////			{
////				if(NULL!= eCurrentNbiotTrx->TransactionCompletedCb)
////				{
////					eCurrentNbiotTrx->TransactionCompletedCb();
////				}
////				eCurrentNbiotTrx= &eNoNbiotTrx;
////			}
////
////		    /*then we check if enable requested*/
////			if(true== nbiot.enable)
////			{
////				/*only enable back when waiting time elapsed, to safe current from searching for network too frequently(especially) when network down.*/
////				if(
////				   (true== bDoBackoff)
////				   && ((config.nbiot.attachBackoffPeriod* 60)> UTILI_sTimDiffFromNow(ulNbiotBackOffTimestamp_s))
////				   )
////				{
////					nbiot.enable= false;
////				}
////				else
////				{
////					BC66_PHY_TxRxJob(NULL, 0, NULL, 0, 0);/*to prevent task from sleep when we are moving to next case.*/
////					nbiot.state= RESET_STATE;
////					//nbiot.state= 55;/*instead of sara hard reboot we try to start from cfun=1*/
////					if(false== bDoBackoff)
////					{
////						bDoBackoff= true;/*by default we do backoff unless requested not to.*/
////					}
////				}
////			}
////			break;
////
////		case WAIT_FOR_REQUEST_STATE:
////			/*we check network*/
////			switch(nbiot.status.cereg.regStatus)
////			{
////				case Network_Registered_Home:
////				case Network_Registered_Roaming:
////					/*network is still ok, no need to do anything, just wait for request*/
////				    if(0!= NBIOT_QueueDepth())/*transaction queued by other task*/
////				    {
////						BC66_PHY_TxRxJob(NULL, 0, NULL, 0, 0);/*to prevent task from sleep when we are moving to next case.*/
////						nbiot.state= PROCESS_REQUEST_STATE;
////				    }
////					break;
////				case Network_Trying_To_Register:/*network searching for network*/
////				case Network_Registration_Unknown:/*when out of coverage, this will happen*/
////				case Network_Not_Registered:/*when sim card is lifted after connect, this will happen*/
////				case Network_Registration_Denied:/*not sure what will cause this*/
////				default:
////					/*when network remove our profile this case could happen, so we simply reset sara*/
////					BC66_PHY_TxRxJob(NULL, 0, NULL, 0, 0);/*to prevent task from sleep when we are moving to next case.*/
////					nbiot.state= DISABLE_NBIOT;
////					bDoBackoff= false;/*but dont back off, restart immediately*/
////					break;
////			}
////			break;
////
////		case PROCESS_REQUEST_STATE:
////		    if((0!= NBIOT_QueueDepth())&& (false== eCurrentNbiotTrx->transactionInProgress))
////		    {
////		    	eCurrentNbiotTrx= NBIOT_Dequeue();
////		    	switch(eCurrentNbiotTrx->exchangeType)
////		    	{
////					case Trx_Rssi:
////						BC66_PHY_TxRxJob("AT+CSQ\r\n", 1, rx_OK, eCurrentNbiotTrx->timeout, 0);
////						break;
////					case Trx_Nuestats:
////						BC66_PHY_TxRxJob("AT+NUESTATS=\"ALL\"\r\n", 1, rx_OK, eCurrentNbiotTrx->timeout, 1);/*since the reply is big, it is treated as URC(special)*/
////						break;
////					case Trx_Shutdown:
////						/*disable nbiot*/
////						BC66_PHY_TxRxJob("AT+CGATT=0;+CFUN=0\r\n", 2, rx_OK, 10, 2);
////						if(true== cgattSetFlag)
////						{
////							cgattSetFlag= false;
////							config.nbiot.disattachCount++;
////						}
////						/*since no URC to indicate completeness :P*/
////						eCurrentNbiotTrx->transactionInProgress= false;
////						eCurrentNbiotTrx->transactionCompleted= true;
////						break;
////		    		case Trx_Coap:
////		    			if(Coap_Post== eCurrentNbiotTrx->coapExchangeType)
////		    			{
////			    			tfp_sprintf((char *)pucNbiotBuffer, "AT+USELCP=1;+UCOAP=1,\"%s\";+UCOAPC=4,\"\0", eCurrentNbiotTrx->coapURI);
////		            		uint16_t _strLen= strlen((char *)pucNbiotBuffer);
////		            		int j = _strLen;
////							for(int i= 0; i< 15; i++, j+=2)/*place imei*/
////							{
////								tfp_sprintf((char *)(pucNbiotBuffer+ j), "%02X", config.info.imei[i]);
////							}
////							_strLen+= 30;
////							tfp_sprintf((char *)(pucNbiotBuffer+ j), "%02X", config.nbiot.packetType);
////							j+=2;
////							_strLen+= 2;
////
////							uint16_t _checksum= UTILI_GetChecksum(0x00, (uint8_t *)config.info.imei, 15);/*imei checksum*/
////							_checksum= UTILI_GetChecksum(_checksum, &config.nbiot.packetType, 1);/*messageCode cheksum*/
////
////							uint8_t _packetEncType= (0x0F& config.nbiot.packetType);
////							switch(_packetEncType)
////							{
////								case 0x00:/*plain*/
////								case 0x01:/*upki, which has been encrypted before reaching here*/
////								default:
////									{
////										_checksum= UTILI_GetChecksum(_checksum, eCurrentNbiotTrx->txBuffer, eCurrentNbiotTrx->txLen);/*packet checksum*/
////										for(int i= 0; i< eCurrentNbiotTrx->txLen; i++, j+=2)
////										{
////											tfp_sprintf((char *)(pucNbiotBuffer+ j), "%02X", eCurrentNbiotTrx->txBuffer[i]);
////										}
////										_strLen+= (eCurrentNbiotTrx->txLen* 2);
////
////										/*append packet counter*/
////										ucPacketCounter++;
////										_checksum= UTILI_GetChecksum(_checksum, &ucPacketCounter, 1);
////										tfp_sprintf((char *)(pucNbiotBuffer+ j), "%02X", ucPacketCounter);j+= 2;
////										_strLen+= 2;
////										/*end append packet counter*/
////
////										/*append checksum*/
////										tfp_sprintf((char *)(pucNbiotBuffer+ j), "%02X", (uint8_t)(_checksum>> 8));j+= 2;
////										_strLen+= 2;
////										tfp_sprintf((char *)(pucNbiotBuffer+ j), "%02X", (uint8_t)(_checksum));j+= 2;
////										_strLen+= 2;
////										/*end append checksum*/
////									}
////									break;
////								case 0x02:/*simple ctr encryption*/
////									{
////										encIVCounter++;
////										memcpy(ucIV, config.info.imei+ 2, 12);memcpy(ucIV+ 12, &encIVCounter, 4);/*update IV*/
////
////										_checksum= UTILI_GetChecksum(_checksum, (uint8_t*)(&encIVCounter), 4);
////										for(int i= 0; i< 4; i++, j+=2)
////										{
////											tfp_sprintf((char *)(pucNbiotBuffer+ j), "%02X", ((uint8_t*)(&encIVCounter))[i]);
////										}
////										_strLen+= (4* 2);
////
////										uint8_t *_tempEncBuf= (uint8_t *)(pucNbiotBuffer+ j+ 2/*encCrc size*/+ eCurrentNbiotTrx->txLen);/*temporary using last half of nb buffer(will be overwritten shortly with hex string)*/
////										memcpy(_tempEncBuf, eCurrentNbiotTrx->txBuffer, eCurrentNbiotTrx->txLen);
////										uint16_t _encCRC= UTILI_GetChecksum(0x00, eCurrentNbiotTrx->txBuffer, eCurrentNbiotTrx->txLen);/*append crc before encrypt to check after decrypt*/
////										_tempEncBuf[eCurrentNbiotTrx->txLen]	= (uint8_t)(_encCRC>> 8);
////										_tempEncBuf[eCurrentNbiotTrx->txLen+ 1]	= (uint8_t)(_encCRC);
////
////										SECURE_ELEM_CTR_Transcrypt(2, ucIV, _tempEncBuf, eCurrentNbiotTrx->txLen+ 2);
////										_checksum= UTILI_GetChecksum(_checksum, _tempEncBuf, eCurrentNbiotTrx->txLen+ 2);/*packet checksum*/
////										for(int i= 0; i< eCurrentNbiotTrx->txLen+ 2; i++, j+=2)
////										{
////											tfp_sprintf((char *)(pucNbiotBuffer+ j), "%02X", _tempEncBuf[i]);
////										}
////										_strLen+= ((eCurrentNbiotTrx->txLen+ 2)* 2);
////
////										/*append packet counter*/
////										ucPacketCounter++;
////										_checksum= UTILI_GetChecksum(_checksum, &ucPacketCounter, 1);
////										tfp_sprintf((char *)(pucNbiotBuffer+ j), "%02X", ucPacketCounter);j+= 2;
////										_strLen+= 2;
////										/*end append packet counter*/
////
////										/*append checksum*/
////										tfp_sprintf((char *)(pucNbiotBuffer+ j), "%02X", (uint8_t)(_checksum>> 8));j+= 2;
////										_strLen+= 2;
////										tfp_sprintf((char *)(pucNbiotBuffer+ j), "%02X", (uint8_t)(_checksum));j+= 2;
////										_strLen+= 2;
////										/*end append checksum*/
////									}
////									break;
////							}
////
////							tfp_sprintf((char *)(pucNbiotBuffer+ _strLen), "\",0\r\n\0");
////							BC66_PHY_TxRxJob(pucNbiotBuffer, 3, rx_OK, eCurrentNbiotTrx->timeout, 0);
////							config.nbiot.transmitAttempted++;
////		    			}
////		    			else if(Coap_Get==  eCurrentNbiotTrx->coapExchangeType)
////		    			{
////							/*append packet counter(include in URI)*/
////							ucPacketCounter++;
////
////							uint8_t _packetEncType= (0x0F& config.nbiot.packetType);
////							switch(_packetEncType)
////							{
////								case 0x00:/*plain*/
////								case 0x01:/*upki, which has been encrypted before reaching here*/
////								default:
////									{
////					    				tfp_sprintf((char *)pucNbiotBuffer, "AT+USELCP=1;+UCOAP=1,\"%s&IMEI=%s&PT=%d&PC=%d\";+UCOAPC=1\r\n\0", eCurrentNbiotTrx->coapURI, config.info.imei, config.nbiot.packetType, ucPacketCounter);
////									}
////									break;
////								case 0x02:/*simple ctr encryption*/
////									{
////										encIVCounter++;
////										memcpy(ucIV, config.info.imei+ 2, 12);memcpy(ucIV+ 12, &encIVCounter, 4);/*update IV*/
////
////					    				tfp_sprintf((char *)pucNbiotBuffer, "AT+USELCP=1;+UCOAP=1,\"%s&IMEI=%s&PT=%d&CTR=%d&PC=%d\";+UCOAPC=1\r\n\0", eCurrentNbiotTrx->coapURI, config.info.imei, config.nbiot.packetType, encIVCounter, ucPacketCounter);
////									}
////									break;
////							}
////		    				BC66_PHY_TxRxJob(pucNbiotBuffer, 3, rx_OK, eCurrentNbiotTrx->timeout, 0);
////		    			}
////		    			break;
////		    		case Trx_Cdp:
////#ifndef SOFTRADIO
////		    			tfp_sprintf((char *)pucNbiotBuffer, "AT+NMGS=%d,\"\0", eCurrentNbiotTrx->txLen);
////		    			//tfp_sprintf((char *)pucNbiotBuffer, "AT+USELCP=0;+NMGS=%d,\"\0", eCurrentNbiotTrx->txLen);
////	            		uint16_t _strLen= strlen((char *)pucNbiotBuffer);
////						for(int i= 0, j= _strLen; i< eCurrentNbiotTrx->txLen; i++, j+=2)
////						{
////							tfp_sprintf((char *)((char *)pucNbiotBuffer+ j), "%02X", eCurrentNbiotTrx->txBuffer[i]);
////						}
////						_strLen+= (eCurrentNbiotTrx->txLen* 2);
////						tfp_sprintf((char *)(pucNbiotBuffer+ _strLen), "\"\r\n\0");
////						BC66_PHY_TxRxJob(pucNbiotBuffer, 1, rx_OK, eCurrentNbiotTrx->timeout, 0);//TODO:tally with above no of command
////						config.nbiot.transmitAttempted++;
////						break;
////#else
////		    			tfp_sprintf((char *)pucNbiotBuffer, "AT+NMGS=%d,\0", eCurrentNbiotTrx->txLen);
////	            		uint16_t _strLen= strlen((char *)pucNbiotBuffer);
////						for(int i= 0, j= _strLen; i< eCurrentNbiotTrx->txLen; i++, j+=2)
////						{
////							tfp_sprintf((char *)((char *)pucNbiotBuffer+ j), "%02X", eCurrentNbiotTrx->txBuffer[i]);
////						}
////						_strLen+= (eCurrentNbiotTrx->txLen* 2);
////						tfp_sprintf((char *)(pucNbiotBuffer+ _strLen), "\r\n\0");
////						BC66_PHY_TxRxJob(pucNbiotBuffer, 1, rx_OK, eCurrentNbiotTrx->timeout, 0);//TODO:tally with above no of command
////						config.nbiot.transmitAttempted++;
////		    			break;
////#endif
////		    	}
////		    	bIsWaitingForRegister= false;
////				NBIOT_SetTimeout(eCurrentNbiotTrx->timeout);
////				eCurrentNbiotTrx->transactionInProgress= true;
////
////				nbiot.data.isSent= nbiot.data.isReceived= false;
////		    }
////		    else if(true==	eCurrentNbiotTrx->transactionInProgress)/*check/adjust timeout*/
////		    {
////		    	/*give extra timeout for miu to reregister after detached*/
////		    	if((false== bIsWaitingForRegister)
////		    		&&(	  ((true== config.nbiot.waitCereg2)&& (Network_Trying_To_Register== nbiot.status.cereg.regStatus))
////		    			||((true== config.nbiot.waitCereg4)&& (Network_Registration_Unknown== nbiot.status.cereg.regStatus))
////					)
////				)
////		    	{
////					NBIOT_SetTimeout(config.nbiot.delayBetweenCSQ* config.nbiot.maximumCSQRetry);/*adjust timeout to wait for sara reconnection*/
////					bIsWaitingForRegister= true;
////		    	}
////
////		    	if(true== NBIOT_IsTimeout())/*transaction timeout*/
////		    	{
////			    	if((0!= config.nbiot.lateReplyTimeout)&& (Trx_Coap== eCurrentNbiotTrx->exchangeType))/*send rrc drop packet when timed out as well*/
////					{
////						nbiot.state= 80;/*rrc drop experiment*//*do rrc drop, packet might come after rrc dropped*/
////					}
////			    	else
////			    	{
////						eCurrentNbiotTrx->transactionInProgress= false;
////						eCurrentNbiotTrx->transactionCompleted= true;
////						config.nbiot.transmitFailed++;
////			    	}
////		    	}
////		    }
////
////		    if(true== eCurrentNbiotTrx->transactionCompleted)/*transaction completed*/
////			{
////				if((Trx_Coap== eCurrentNbiotTrx->exchangeType)/*&& (false== NBIOT_IsTimeout())*/)/*send when timed out as well*/
////				{
////					nbiot.state= 80;/*rrc drop experiment*/
////				}
////				else if(Trx_Shutdown== eCurrentNbiotTrx->exchangeType)
////				{
////					nbiot.state= DISABLE_NBIOT;
////				}
////				else
////				{
////					nbiot.state= WAIT_FOR_REQUEST_STATE;
////				}
////				if(NULL!= eCurrentNbiotTrx->TransactionCompletedCb)
////				{
////					eCurrentNbiotTrx->TransactionCompletedCb();
////				}
////				eCurrentNbiotTrx= &eNoNbiotTrx;
////			}
////		    break;
////		case UTEST_STATE:
////			if(false== bUTestSent)
////			{
////				bUTestSent= true;
////				nbiot.status.utest.par1= 0;
////				nbiot.status.utest.par2= 0;
////				nbiot.status.utest.par3= 0;
////				nbiot.status.utest.min= 0;
////				nbiot.status.utest.avg= 0;
////				nbiot.status.utest.max= 0;
////				if(2== ucUTestMode)
////				{
////					tfp_sprintf((char *)pucNbiotBuffer, "AT+UTEST=%d,%d,%d\r\n", ucUTestMode, ulUTestPar1, ulUTestPar2);
////					BC66_PHY_TxRxJob(pucNbiotBuffer, 1, rx_OK, 10, 2);
////				}
////				else if(3== ucUTestMode)
////				{
////					tfp_sprintf((char *)pucNbiotBuffer, "AT+UTEST=%d,%d,%d,%d\r\n", ucUTestMode, ulUTestPar1, ulUTestPar2, ulUTestPar3);
////					BC66_PHY_TxRxJob(pucNbiotBuffer, 1, rx_OK, 10, 2);
////				}
////			}
////			break;
////		case NBIOT_MAJOR_STATE_MAX:
////			break;
//		default:
//			//TODO: MGT_FailsaveReboot();
//			break;
//	}
//}
//
//void NBIOT_Task(void)
//{
//	NBIOT_LowLevelTask();
//#if ENABLE_NBIOT_UPKI == 1
//	NBIOT_MGT_Task();
//#endif
//	NBIOT_APP_Task();
//}
//
//uint8_t NBIOT_SyncRssi(void)
//{
//	if(WAIT_FOR_REQUEST_STATE==	nbiot.state)
//	{
//		nbiot.status.rssiQueryReceived= true;
//		nbiot.status.rssi= 99;
//		if(true== BC66_PHY_IsIdle())
//		{
//			BC66_PHY_TxRxJob(NULL, 0, NULL, 0, 0);/*to prevent task from sleep.*/
//		}
//		return 0;
//	}
//	return 1;
//}
//
//uint8_t NBIOT_GetRssi(void)
//{
//	return nbiot.status.rssi;
//}
//
//void NBIOT_TurnOff(void)
//{
//	BC66_PHY_PowerPin(0);
//	BC66_PHY_PowerSignalPin(0);
//	BC66_PHY_ResetPin(0);
//}
//
//void NBIOT_TurnOn(void)
//{
//	BC66_PHY_PowerPin(1);
//	BC66_PHY_PowerSignalPin(1);
//	BC66_PHY_ResetPin(1);
//}
//
//void NBIOT_HardReset(void)
//{
//	NBIOT_TurnOff();
//	LL_mDelay(1000);
//	NBIOT_TurnOn();
//	bNbiotResetIsIntended= true;
//}
//
//void NBIOT_NonSignallingMode(bool _enter, uint8_t _mode, uint32_t _par1, uint32_t _par2, uint32_t _par3)
//{
//	bUTestEnter= _enter;
//	ucUTestMode= _mode;
//	ulUTestPar1= _par1;
//	ulUTestPar2= _par2;
//	ulUTestPar3= _par3;
//
//	if(true== bUTestEnter)
//	{
//		if((2== _mode)|| (3== _mode))
//		{
//			if(UTEST_STATE== nbiot.state)/*already at utest state, no need reset*/
//			{
//				bUTestSent= false;
//				return;
//			}
//		}
//		else
//		{
//			bUTestEnter= false;
//		}
//	}
//
//	bUTestSent= false;
//	nbiot.state= RESET_STATE;
//	return;
//}
//
//bool NBIOT_KeepAwake(void)
//{
//	if(
//		(true== BC66_PHY_KeepAwake())
//		//|| (0!= NBIOT_APP_GetTaskState())
//	  )
//	{
//		return true;
//	}
//
//	return false;
//}
//
////TaskState_TypeDef NBIOT_GetTaskState(void)
////{
////	if(
////		(true== BC66_PHY_IsTxInProgress())
////		|| (0!= BC66_PHY_GetJobState())
////		|| (0!= BC66_PHY_ReplyMsg_Depth())
////		|| (0!= BC66_PHY_URCMsg_Depth())
////#if ENABLE_NBIOT_UPKI == 1
////		|| (0!= NBIOT_MGT_GetTaskState())
////#endif
////		|| (0!= NBIOT_APP_GetTaskState())
////	  )
////	{
////		return KeepRunning;
////	}
////	return StopAble;
////}
