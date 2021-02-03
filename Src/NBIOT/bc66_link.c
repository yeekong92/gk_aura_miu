/*
 * bc66_link.c
 *
 *  Created on: 5 Jan 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#include "common.h"
#include "bc66_link.h"
#include "bc66_phy.h"
#include "batterysensor.h"

static void BC66_LINK_SetTimeout(uint16_t _seconds);
static bool BC66_LINK_IsTimeout(void);

static BC66_LINK_TransactionTypeDef	eNoTrx= {
											.txBuffer= NULL,
											.rxBuffer= NULL,
											.transactionInProgress= false,
											.transactionCompleted= false,
											.TransactionCompletedCb= NULL,
										};
static BC66_LINK_TransactionTypeDef	*eTrxQueue[CFG_BC66_LINK_MAX_TRX_QUEUE];
static BC66_LINK_TransactionTypeDef *eCurrentTrx= &eNoTrx;
static uint8_t 						ucTrxQueueDepth= 0;
static uint8_t 						ucTrxDequeueIndex= 0;
__IO char pucBuffer[CFG_BC66_LINK_BUF_SIZE];
BC66_LINK_TypeDef sBC66Link={
							.enable= true,
						};

static void BC66_LINK_SetTimeout(uint16_t _seconds)
{
	if(0!= _seconds)
	{
		MGT_Sleep(BC66_Link_TaskId, _seconds* 1000);
	}
}

static bool BC66_LINK_IsTimeout(void)
{
	return (true== MGT_IsAwake(BC66_Link_TaskId));
}

uint8_t BC66_LINK_QueueDepth(void)
{
	return ucTrxQueueDepth;
}

ErrorStatus BC66_LINK_Enqueue(BC66_LINK_TransactionTypeDef *_trx)
{
	if(CFG_BC66_LINK_MAX_TRX_QUEUE!= ucTrxQueueDepth)
	{
		_trx->transactionInProgress= false;
		_trx->transactionCompleted= false;
		_trx->txSent= false;
		_trx->rxReceived= false;
		eTrxQueue[(ucTrxDequeueIndex+ ucTrxQueueDepth)% CFG_BC66_LINK_MAX_TRX_QUEUE]= _trx;
		ucTrxQueueDepth++;
		return SUCCESS;
	}

	return ERROR;
}

BC66_LINK_TransactionTypeDef *BC66_LINK_Dequeue(void)
{
	BC66_LINK_TransactionTypeDef *_trx= NULL;
	if(0!= ucTrxQueueDepth)
	{
		_trx= eTrxQueue[ucTrxDequeueIndex];
		ucTrxQueueDepth--;
		ucTrxDequeueIndex= (ucTrxDequeueIndex+ 1)% CFG_BC66_LINK_MAX_TRX_QUEUE;
	}
	return _trx;
}

void BC66_LINK_StatusInit(void)
{
	/*enable is init one time only when declared.*///sBC66Link.enable= false;
	sBC66Link.state= RESET_STATE;
	sBC66Link.status.ufotas01Received= false;
	sBC66Link.status.isWaitingForUfotas01= false;
	sBC66Link.status.cgpaddrCnt= 0;
	sBC66Link.status.cgpaddrRetried= 0;
	sBC66Link.status.cmeErrorReceived= false;
	sBC66Link.status.cmeErrorType= 0;
	sBC66Link.status.inPowerSavingMode= false;
	sBC66Link.status.cpsmsIsEnabled= false;
	sBC66Link.status.cpsmsTauValue= 0;
	sBC66Link.status.cpsmsActiveTimeValue= 0;
	sBC66Link.status.rssi= 99;
	sBC66Link.status.rssiQueryReceived= false;
	sBC66Link.status.csqAttemptCount= 0;
	sBC66Link.status.ceregAttemptCount= 0;
	sBC66Link.status.isAttached= false;

	sBC66Link.status.eDrx.actType= 0;
	sBC66Link.status.eDrx.requested= 0;
	sBC66Link.status.eDrx.provided= 0;
	sBC66Link.status.eDrx.pagingTime= 0;

	sBC66Link.status.cereg.regStatus= Network_Not_Registered;
	sBC66Link.status.cereg.trackingAreaCode= 0;
	sBC66Link.status.cereg.cellId= 0;
	sBC66Link.status.cereg.accessTechnology= 0;
	sBC66Link.status.cereg.rejectType= 0;
	sBC66Link.status.cereg.rejectCause= 0;
	sBC66Link.status.cereg.activeTime= 0;
	sBC66Link.status.cereg.periodicTau= 0;

	sBC66Link.data.isSent= false;
	sBC66Link.data.isReceived= false;

	if(1== config.nbiot.activeIPPortSet)
	{
		sBC66Link.coapIP= config.info.coapIP;
		sBC66Link.coapPort= config.info.coapPort;
	}
	else
	{
		sBC66Link.coapIP= config.info.coapIP2;
		sBC66Link.coapPort= config.info.coapPort2;
	}

	if(true== eCurrentTrx->transactionInProgress)/*sometime sara reset while transaction is still happening*/
	{
		eCurrentTrx->transactionInProgress= false;
		eCurrentTrx->transactionCompleted= true;
	}
}

void BC66_LINK_Init(void)
{
	BC66_PHY_Init();
	BC66_PHY_SetRxTxPinOD(true, true);
	BC66_PHY_PowerState(BC66_PHY_POWER_DISABLED);
	BC66_PHY_PowerSignalPin(0);
	BC66_PHY_ResetPin(0);

	BC66_LINK_StatusInit();
}

void BC66_LINK_Enable(bool _enable)
{
	sBC66Link.enable= _enable;
}

bool BC66_LINK_IsEnable(void)
{
	return sBC66Link.enable;
}

bool BC66_LINK_NetworkIsAvailable(void)
{
	return (99!= sBC66Link.status.rssi)? true: false;
}

bool BC66_LINK_NetworkIsRegistered(void)
{
	return (
			(
				(Network_Registered_Home== sBC66Link.status.cereg.regStatus)
				|| (Network_Registered_Roaming== sBC66Link.status.cereg.regStatus)
			)
			&&(true== BC66_LINK_NetworkIsAvailable())
			)? true: false;
}

bool BC66_LINK_TransmissionIsReady(void)
{
	return (
			(WAIT_FOR_REQUEST_STATE== sBC66Link.state)
			&&(true== BC66_LINK_NetworkIsRegistered())
			)? true: false;
}

bool BC66_LINK_IsInBackOff(void)
{
	return false;
}

void BC66_LINK_SaveContext(void)
{

}

void BC66_LINK_ResetHandler(void)
{
	if((true== sBC66Link.status.ufotas01Received)&& (false== sBC66Link.status.isWaitingForUfotas01))/*uninteded sara-n2 reset*/
	{
		if(true== sBC66Link.status.resetPending)
		{
			sBC66Link.status.resetPending= false;
		}
		else
		{
			//config.diagnostic.nbiotSelfResetCount++;
		}

//		if((0!= MSG_Msg_Depth())&& (Nbiot_TaskId== MSG_Msg_TaskId_Peek()))
//		{
//			(void)MSG_Msg_Dequeue();/*consume message; but no process to indicate failure*/
//		}
		while(true== BC66_PHY_IsTxInProgress())
		{

		}
		BC66_LINK_SaveContext();/*save previous tx/rx time*/
		sBC66Link.state= RESET_STATE;
		BC66_PHY_ResetJob();
	}
}

void BC66_LINK_URCHandler(void)
{
	if(0!= BC66_PHY_URCMsg_Depth())
	{
		uint8_t _depth= BC66_PHY_URCMsg_Depth();
		char* _URCMsg= NULL;

		while(_depth--)
		{
			_URCMsg= BC66_PHY_URCMsg_Peek();

			if(NULL!= strstr(_URCMsg, "+CGSN:"))
			{
				char *_token= _URCMsg+ strlen("+CGSN:");
				uint8_t _len= strlen(_token   );

				memcpy(config.info.imei, _token, (_len> CFG_NBIOT_IMEI_LEN)? CFG_NBIOT_IMEI_LEN: _len);
			}
			else if(NULL!= strstr(_URCMsg, "+QCCID:"))
			{
				char *_token= _URCMsg+ strlen("+QCCID:");
				uint8_t _len= strlen(_token   );

				memcpy(config.info.iccid, _token, (_len> CFG_NBIOT_ICCID_LEN)? CFG_NBIOT_ICCID_LEN: _len);
			}
			else if(NULL!= strstr(_URCMsg, "+CGPADDR:"))//else if(NULL!= strstr(_URCMsg, "+CGPADDR: "))
			{
//				(void)strtok(_URCMsg+ strlen("+CGPADDR:"), ",");/*cid, not used*/
//				char *_token= strtok(NULL, ",");
//				if(NULL!= _token)
//				{
//					uint8_t _len= strlen(_token   );
//					memcpy(config.info.pdpAddress, _token, (_len> CONFIG_BC66_PDP_ADDR_LEN)? CONFIG_BC66_PDP_ADDR_LEN: _len);
//				}
			}
			else if(NULL!= strstr(_URCMsg, "+CGATT:"))
			{
				if(0== strcmp(_URCMsg+ strlen("+CGATT:"), "0"))
				{
					sBC66Link.status.isAttached= false;
				}
				else if(0== strcmp(_URCMsg+ strlen("+CGATT:"), "1"))
				{
					sBC66Link.status.isAttached= true;
				}
				else
				{
					sBC66Link.status.isAttached= false;
				}
			}
			else if(NULL!= strstr(_URCMsg, "+CPSMS:"))
			{
				char *_token= strtok(_URCMsg+ strlen("+CPSMS:"), ",");
				if(1!= atoi(_token))
				{
					sBC66Link.status.cpsmsIsEnabled= false;
				}
				else
				{
					atoi(strtok(NULL, ","));/*RAU value, not used*/
					atoi(strtok(NULL, ","));/*GPRS ready timer value, not used*/
					sBC66Link.status.cpsmsTauValue= atoi(strtok(NULL, ","));/*TAU*/
					sBC66Link.status.cpsmsActiveTimeValue= atoi(strtok(NULL, ","));/*Active Time*/

					sBC66Link.status.cpsmsIsEnabled= true;
				}
			}
			else if(NULL!= strstr(_URCMsg, "+CEDRXRDP:"))
			{
//				char* _paramString = _URCMsg+ strlen("+CEDRXRDP:");
//				char* _marker;
//				sBC66Link.status.eDrx.actType = strtol(_paramString, &_marker, 10);
//				if(5== sBC66Link.status.eDrx.actType )
//				{
//					sBC66Link.status.eDrx.requested= BC66_UTIL_EDrxToMiliseconds(strtol(_marker+ 1, &_marker, 2));
//					sBC66Link.status.eDrx.provided= BC66_UTIL_EDrxToMiliseconds(strtol(_marker+ 1, &_marker, 2));
//					sBC66Link.status.eDrx.pagingTime= BC66_UTIL_PagingTimeToMiliseconds(strtol(_marker+ 2, &_marker, 2));/*in miliseconds*/
//				}
			}
			else if(NULL!= strstr(_URCMsg, "+CEREG:"))
			{
				char* _paramString = _URCMsg+ strlen("+CEREG:");
				char* _marker;
				sBC66Link.status.cereg.regStatus= (BC66_LINK_NetworkRegType)strtol(_paramString, &_marker, 10);
				sBC66Link.status.cereg.trackingAreaCode= strtol(_marker+ 1, &_marker, 16);
				sBC66Link.status.cereg.cellId= strtol(_marker+ 1, &_marker, 16);
				sBC66Link.status.cereg.accessTechnology= strtol(_marker+ 1, &_marker, 10);
				sBC66Link.status.cereg.rejectType= strtol(_marker+ 1, &_marker, 10);
				sBC66Link.status.cereg.rejectCause= strtol(_marker+ 1, &_marker, 10);
				sBC66Link.status.cereg.activeTime_raw= strtol(_marker+ 1, &_marker, 2);
				sBC66Link.status.cereg.periodicTau_raw= strtol(_marker+ 1, &_marker, 2);
				sBC66Link.status.cereg.activeTime= BC66_UTIL_GPRSTimer2ToSeconds(sBC66Link.status.cereg.activeTime_raw);
				sBC66Link.status.cereg.periodicTau= BC66_UTIL_GPRSTimer3ToSeconds(sBC66Link.status.cereg.periodicTau_raw);
			}
			else if(NULL!= strstr(_URCMsg, "+CSQ:"))//+CSQ: 28,99
			{
				char *_token= strtok(_URCMsg+ strlen("+CSQ:"), ",");
				sBC66Link.status.rssi = atoi(_token);
				if((true== eCurrentTrx->transactionInProgress)
						&&(Trx_Rssi== eCurrentTrx->exchangeType))
				{
					eCurrentTrx->rxLen= 1;
					(eCurrentTrx->rxBuffer)[0]= sBC66Link.status.rssi;
					sBC66Link.data.isSent= true;
					sBC66Link.data.isReceived= true;
					eCurrentTrx->txSent= true;
					eCurrentTrx->rxReceived= true;
					eCurrentTrx->transactionInProgress= false;
					eCurrentTrx->transactionCompleted= true;
				}
			}
			else if(NULL!= strstr(_URCMsg, "+NSMI:SENT"))
			{
				if((true== eCurrentTrx->transactionInProgress)
						&&(Trx_Cdp== eCurrentTrx->exchangeType))
				{
					eCurrentTrx->txSent= true;
					if(NULL== eCurrentTrx->rxBuffer)/*requester not expecting any reply*/
					{
						eCurrentTrx->transactionInProgress= false;
						eCurrentTrx->transactionCompleted= true;
					}
				}
			}
			else if(NULL!= strstr(_URCMsg, "+NNMI:"))
			{
				if((true== eCurrentTrx->transactionInProgress)
						&&(Trx_Cdp== eCurrentTrx->exchangeType))
				{
					char *_token= strtok(_URCMsg+ strlen("+NNMI:"), ",");
					eCurrentTrx->rxLen= atoi(_token);
					if(0!= eCurrentTrx->rxLen)
					{
						UTILI_HexStringToBytes(eCurrentTrx->rxBuffer, strtok(NULL, ","), eCurrentTrx->rxLen);
					}
					eCurrentTrx->rxReceived= true;
					eCurrentTrx->transactionInProgress= false;
					eCurrentTrx->transactionCompleted= true;
				}
			}
			else if(NULL!= strstr(_URCMsg, "+UCOAPCD:"))
			{
//				if((true== eCurrentNbiotTrx->transactionInProgress)&& (Trx_Coap== eCurrentNbiotTrx->exchangeType))
//				{
//					bool _payloadExists= (NULL== strstr(_URCMsg, "+UCOAPCD:2,,0"))? true: false;/*had to be done before strtok*/
//					uint8_t _responseCode= atoi(strtok(_URCMsg+ strlen("+UCOAPCD:"), ","));/*responseCode,data,moreBlock(unused)*/
//					if((true== _payloadExists)&& (2== _responseCode))
//					{
//						char *_token= strtok(NULL, ",");
//						uint8_t *_tempBuf= (uint8_t *)_token;
//						uint16_t _tempBufLen= strlen(_token);
//						uint16_t _checksum;
//						uint8_t _packetCounter;
//
//						_tempBufLen/= 2;
//						if(0!= _tempBufLen)
//						{
//							UTILI_HexStringToBytes(_tempBuf, _token, _tempBufLen);/*useback token buf, cos we share eCurrentNbiotTrx's tx and rx buffer. don't want to change buffer if no valid rx received*/
//
//							_checksum= MAKEWORD(_tempBuf[_tempBufLen- 2], _tempBuf[_tempBufLen- 1])
//									^ UTILI_GetChecksum(0x0000, _tempBuf, _tempBufLen- 2);
//
//							_packetCounter= _tempBuf[_tempBufLen- 3];
//							if((0x00== _tempBuf[0])&& (0x00== _checksum)&& (_packetCounter== ucPacketCounter))
//							{
//								_tempBuf+= 1;/*offset status*/
//								_tempBufLen-= 4;/*remove status byte, 2Bcrc and packet counter*/
//
//								uint8_t _packetEncType= (0x0F& config.nbiot.packetType);
//								switch(_packetEncType)
//								{
//									case 0x00:/*plain*/
//									case 0x01:/*upki, which will be decrypted afterwards*/
//									default:
//										eCurrentNbiotTrx->rxLen= _tempBufLen;
//										memcpy(eCurrentNbiotTrx->rxBuffer, _tempBuf, eCurrentNbiotTrx->rxLen);
//										sBC66Link.data.isSent= true;
//										sBC66Link.data.isReceived= true;
//										eCurrentNbiotTrx->txSent= true;
//										eCurrentNbiotTrx->rxReceived= true;/*bugfix*/
//										eCurrentNbiotTrx->transactionInProgress= false;
//										eCurrentNbiotTrx->transactionCompleted= true;
//										break;
//									case 0x02:/*simple ctr encryption*/
//										{
//											SECURE_ELEM_CTR_Transcrypt(3, ucIV, _tempBuf, _tempBufLen);/*decrypt*/
//											uint16_t _encCRC= MAKEWORD(_tempBuf[_tempBufLen- 2], _tempBuf[_tempBufLen- 1])
//																	^ UTILI_GetChecksum(0x00, _tempBuf, _tempBufLen- 2);
//											if(0x00== _encCRC)
//											{
//												_tempBufLen-= 2;/*remove _encCRC*/
//												eCurrentNbiotTrx->rxLen= _tempBufLen;
//												memcpy(eCurrentNbiotTrx->rxBuffer, _tempBuf, eCurrentNbiotTrx->rxLen);
//												sBC66Link.data.isSent= true;
//												sBC66Link.data.isReceived= true;
//												eCurrentNbiotTrx->txSent= true;
//												eCurrentNbiotTrx->rxReceived= true;/*bugfix*/
//												eCurrentNbiotTrx->transactionInProgress= false;
//												eCurrentNbiotTrx->transactionCompleted= true;
//											}
//											else
//											{
//												/*if enc checksum is wrong, no handling just let it wait until timeout, TODO: handling*/
//											}
//										}
//									break;
//								}
//							}
//							else
//							{
//								/*if packet counter is wrong, we might gotten previous packet, thus we ignore and wait for latest packet if any.
//								 * If other packet didn't arrive we escape by timeout*/
//
//								/*if status or checksum is wrong, no handling just let it wait until timeout, TODO: handling*/
//							}
//						}
////						eCurrentNbiotTrx->rxLen= strlen(_token);
////						if(0!= eCurrentNbiotTrx->rxLen)
////						{
////							uint16_t _checksum;
////
////							eCurrentNbiotTrx->rxLen/= 2;
////							UTILI_HexStringToBytes(eCurrentNbiotTrx->rxBuffer, _token, eCurrentNbiotTrx->rxLen);
////
////							_checksum= MAKEWORD(eCurrentNbiotTrx->rxBuffer[eCurrentNbiotTrx->rxLen- 2], eCurrentNbiotTrx->rxBuffer[eCurrentNbiotTrx->rxLen- 1])
////									^ UTILI_GetChecksum(0x0000, eCurrentNbiotTrx->rxBuffer, eCurrentNbiotTrx->rxLen- 2);
////
////							uint8_t _packetCounter= eCurrentNbiotTrx->rxBuffer[eCurrentNbiotTrx->rxLen- 3];
////							eCurrentNbiotTrx->rxLen-= 3;/*remove checksum and packet counter*/
////							if((0x00== eCurrentNbiotTrx->rxBuffer[0])&& (0x00== _checksum)&& (_packetCounter== ucPacketCounter))
////							{
////								memmove(eCurrentNbiotTrx->rxBuffer, eCurrentNbiotTrx->rxBuffer+ 1, eCurrentNbiotTrx->rxLen- 1);/*remove status in-front*/
////								eCurrentNbiotTrx->rxLen-= 1;
////
////								sBC66Link.data.isSent= true;
////								sBC66Link.data.isReceived= true;
////								eCurrentNbiotTrx->txSent= true;
////								eCurrentNbiotTrx->rxReceived= true;/*bugfix*/
////								eCurrentNbiotTrx->transactionInProgress= false;
////								eCurrentNbiotTrx->transactionCompleted= true;
////							}
////							else
////							{
////								/*if packet counter is wrong, we might gotten previous packet, thus we ignore and wait for latest packet if any.
////								 * If other packet didn't arrive we escape by timeout*/
////
////								/*if status or checksum is wrong, no handling just let it wait until timeout, TODO: handling*/
////							}
////						}
//						else/*received with no rx bytes*/
//						{
//							sBC66Link.data.isSent= true;
//							sBC66Link.data.isReceived= true;
//							eCurrentNbiotTrx->txSent= true;
//							eCurrentNbiotTrx->rxReceived= false;/*bugfix*/
//							eCurrentNbiotTrx->transactionInProgress= false;
//							eCurrentNbiotTrx->transactionCompleted= true;
//							config.nbiot.transmitFailed++;
//						}
//					}
//					else/*non 2 respond code*/
//					{
//						sBC66Link.data.isSent= true;
//						sBC66Link.data.isReceived= true;
//						eCurrentNbiotTrx->txSent= true;
//						eCurrentNbiotTrx->rxReceived= false;/*bugfix*/
//						eCurrentNbiotTrx->transactionInProgress= false;
//						eCurrentNbiotTrx->transactionCompleted= true;
//						config.nbiot.transmitFailed++;
//					}
//				}
			}
			else if(NULL!= strstr(_URCMsg, "+UFOTAS:"))
			{
				if(0== strcmp(_URCMsg+ strlen("+UFOTAS:"), "0,1"))
				{
					sBC66Link.status.ufotas01Received= true;/*indicate sara-n2 reset*/
				}
			}
			else if(NULL!= strstr(_URCMsg, "+NPSMR:"))
			{
				if(0== strcmp(_URCMsg+ strlen("+NPSMR:"), "0"))
				{
					sBC66Link.status.inPowerSavingMode= false;
				}
				else if(0== strcmp(_URCMsg+ strlen("+NPSMR:"), "1"))
				{
					sBC66Link.status.inPowerSavingMode= true;
				}
			}
			else if(NULL!= strstr(_URCMsg, "NUESTATS:"))/*special handling for non urc message*//*p/s: " and spaced remove*/
			{
//				char *_token= strtok(_URCMsg+ strlen("NUESTATS:"), ",");
//				if(0== strcmp(_token, "RADIO"))
//				{
//					_token= strtok(NULL, ",");
//					if(0== strcmp(_token, "Signalpower"))		{ sBC66Link.status.radio.signalPower= atoi(strtok(NULL, ",")); }
//					else if(0== strcmp(_token, "Totalpower"))	{ sBC66Link.status.radio.totalPower= atoi(strtok(NULL, ",")); }
//					else if(0== strcmp(_token, "TXpower"))		{ sBC66Link.status.radio.txPower= atoi(strtok(NULL, ",")); }
//					else if(0== strcmp(_token, "TXtime"))		{ sBC66Link.status.radio.txTime= config.nbiot.radioTxTimeOffset+ (atol(strtok(NULL, ","))); }
//					else if(0== strcmp(_token, "RXtime"))		{ sBC66Link.status.radio.rxTime= config.nbiot.radioRxTimeOffset+ (atol(strtok(NULL, ","))); }
//					else if(0== strcmp(_token, "CellID"))		{ sBC66Link.status.radio.cellID= atol(strtok(NULL, ",")); }
//					else if(0== strcmp(_token, "ECL"))			{ sBC66Link.status.radio.ecl= (uint8_t)atoi(strtok(NULL, ",")); }
//					else if(0== strcmp(_token, "SNR"))			{ sBC66Link.status.radio.snr= atoi(strtok(NULL, ",")); }
//					else if(0== strcmp(_token, "EARFCN"))		{ sBC66Link.status.radio.earfcn= atoi(strtok(NULL, ",")); }
//					else if(0== strcmp(_token, "PCI"))			{ sBC66Link.status.radio.pci= atoi(strtok(NULL, ",")); }
//					else if(0== strcmp(_token, "RSRQ"))			{ sBC66Link.status.radio.rsrq= atoi(strtok(NULL, ",")); }
//				}
//				else if(0== strcmp(_token, "BLER"))
//				{
//					_token= strtok(NULL, ",");
//					if(0== strcmp(_token, "RLCULBLER"))				{ sBC66Link.status.bler.rlcUlBler= (uint16_t)atoi(strtok(NULL, ",")); }
//					else if(0== strcmp(_token, "RLCDLBLER"))		{ sBC66Link.status.bler.rlcDlBler= (uint16_t)atoi(strtok(NULL, ",")); }
//					else if(0== strcmp(_token, "MACULBLER"))		{ sBC66Link.status.bler.macUlBler= (uint16_t)atoi(strtok(NULL, ",")); }
//					else if(0== strcmp(_token, "MACDLBLER"))		{ sBC66Link.status.bler.macDlBler= (uint16_t)atoi(strtok(NULL, ",")); }
//					else if(0== strcmp(_token, "TotalTXbytes"))		{ sBC66Link.status.bler.totalTxBytes= config.nbiot.blerTotalTxBytesOffset+ atol(strtok(NULL, ",")); }
//					else if(0== strcmp(_token, "TotalRXbytes"))		{ sBC66Link.status.bler.totalRxBytes= config.nbiot.blerTotalRxBytesOffset+ atol(strtok(NULL, ",")); }
//					else if(0== strcmp(_token, "TotalTXblocks"))	{ sBC66Link.status.bler.totalTxBlocks= config.nbiot.blerTotalTxBlocksOffset+ atol(strtok(NULL, ",")); }
//					else if(0== strcmp(_token, "TotalRXblocks"))	{ sBC66Link.status.bler.totalRxBlocks= config.nbiot.blerTotalRxBlocksOffset+ atol(strtok(NULL, ",")); }
//					else if(0== strcmp(_token, "TotalRTXblocks"))	{ sBC66Link.status.bler.totalRtxBlocks= config.nbiot.blerTotalRtxBlocksOffset+ atol(strtok(NULL, ",")); }
//					else if(0== strcmp(_token, "TotalACK/NACKRX"))	{ sBC66Link.status.bler.totalAckNackRx= config.nbiot.blerTotalAckNackRxOffset+ atol(strtok(NULL, ",")); }
//				}
//				else if(0== strcmp(_token, "THP"))
//				{
//					_token= strtok(NULL, ",");
//					if(0== strcmp(_token, "RLCUL"))				{ sBC66Link.status.thp.rlcUl= (uint16_t)atoi(strtok(NULL, ",")); }
//					else if(0== strcmp(_token, "RLCDL"))		{ sBC66Link.status.thp.rlcDl= (uint16_t)atoi(strtok(NULL, ",")); }
//					else if(0== strcmp(_token, "MACUL"))		{ sBC66Link.status.thp.macUl= (uint16_t)atoi(strtok(NULL, ",")); }
//					else if(0== strcmp(_token, "MACDL"))		{ sBC66Link.status.thp.macDl= (uint16_t)atoi(strtok(NULL, ",")); }
//				}
//				else if(0== strcmp(_token, "APPSMEM"))
//				{
//					_token= strtok(NULL, ",");
//					if(NULL!= strstr(_token, "NumFrees"))
//					{
//						/*use NNUESTATS: "APPSMEM", Num Frees only to mark the end of Nuestats URC that comes one by one*/
//						if((true== eCurrentNbiotTrx->transactionInProgress)
//								&&(Trx_Nuestats== eCurrentNbiotTrx->exchangeType))
//						{
//							BC66_TrxNuestatsTypeDef *_nuestats;
//							_nuestats= (BC66_TrxNuestatsTypeDef *)eCurrentNbiotTrx->rxBuffer;
//							eCurrentNbiotTrx->rxLen= sizeof(BC66_TrxNuestatsTypeDef);
//							_nuestats->signalPower= sBC66Link.status.radio.signalPower;
//							_nuestats->totalPower= sBC66Link.status.radio.totalPower;
//							_nuestats->txPower= sBC66Link.status.radio.txPower;
//							_nuestats->cellID= sBC66Link.status.radio.cellID;
//							_nuestats->ecl= sBC66Link.status.radio.ecl;
//							_nuestats->snr= sBC66Link.status.radio.snr;
//							_nuestats->earfcn= sBC66Link.status.radio.earfcn;
//							_nuestats->pci= sBC66Link.status.radio.pci;
//							_nuestats->rsrq= sBC66Link.status.radio.rsrq;
//							_nuestats->rejectType= sBC66Link.status.cereg.rejectType;
//							_nuestats->rejectCause= sBC66Link.status.cereg.rejectCause;
//							sBC66Link.data.isSent= true;
//							sBC66Link.data.isReceived= true;
//							eCurrentNbiotTrx->txSent= true;
//							eCurrentNbiotTrx->rxReceived= true;
//							eCurrentNbiotTrx->transactionInProgress= false;
//							eCurrentNbiotTrx->transactionCompleted= true;
//						}
//					}
//				}
//				else if(0== strcmp(_token, "CELL"))
//				{
//					/*this should mark the end of neustats query but sometimes we don't get this. so we use appsmem instead*/
//				}

			}
			else if(NULL!= strstr(_URCMsg, "+NCONFIG:"))
			{
				char *_token= strtok(_URCMsg+ strlen("+NCONFIG:"), ",");
				if(0== strcmp(_token, "AUTOCONNECT"))						{ sBC66Link.status.nconfig.autoconnect= (0== strcmp(strtok(NULL, ","), "TRUE"))? 1: 0; }
				else if(0== strcmp(_token, "CR_0354_0338_SCRAMBLING"))		{ sBC66Link.status.nconfig.cr03540338Scrambling= (0== strcmp(strtok(NULL, ","), "TRUE"))? 1: 0; }
				else if(0== strcmp(_token, "CR_0859_SI_AVOID"))				{ sBC66Link.status.nconfig.cr0859CiAvoid= (0== strcmp(strtok(NULL, ","), "TRUE"))? 1: 0; }
				else if(0== strcmp(_token, "COMBINE_ATTACH"))				{ sBC66Link.status.nconfig.combineAttach= (0== strcmp(strtok(NULL, ","), "TRUE"))? 1: 0; }
				else if(0== strcmp(_token, "CELL_RESELECTION"))				{ sBC66Link.status.nconfig.cellReselection= (0== strcmp(strtok(NULL, ","), "TRUE"))? 1: 0; }
				else if(0== strcmp(_token, "ENABLE_BIP"))					{ sBC66Link.status.nconfig.enableBip= (0== strcmp(strtok(NULL, ","), "TRUE"))? 1: 0; }
				else if(0== strcmp(_token, "NAS_SIM_POWER_SAVING_ENABLE"))	{ sBC66Link.status.nconfig.NASSimPowerSavingEnable= (0== strcmp(strtok(NULL, ","), "TRUE"))? 1: 0; }
				else if(0== strcmp(_token, "RLF_UPDATE"))					{ sBC66Link.status.nconfig.rlfUpdate= (0== strcmp(strtok(NULL, ","), "TRUE"))? 1: 0; }
			}
			else if(NULL!= strstr(_URCMsg, "+CMEERROR"))
			{
				sBC66Link.status.cmeErrorReceived= true;/*513 module not registered*/
				sBC66Link.status.cmeErrorType= atoi(_URCMsg+ strlen("+CMEERROR:"));
			}
			else if(NULL!= strstr(_URCMsg, "+QNBIOTEVENT:"))
			{
				char *_token= strtok(_URCMsg+ strlen("+QNBIOTEVENT:"), ",");
				if(0== strcmp(_token, "ENTERPSM"))
				{
					BC66_PHY_Power_EnterPSM();
				}
				else if(0== strcmp(_token, "EXITPSM"))
				{
					BC66_PHY_Power_ExitPSM();
				}
			}

			BC66_PHY_URCMsg_Dequeue();
		}
	}
}

const char *rx_reset[]= 		{"RbbRDY"};
const char *rx_resetFull[]= 	{NULL, "F1:", "V0:", "00:", "01:", "U0:", "T0:", "Leaving the BROM" "OK"};
const char *rx_reboot_part0[]= 	{"REBOOTING"};
const char *rx_reboot_part1[]= 	{"OK", "OK", "REBOOTING"};
const char *rx_reboot_part2[]= 	{NULL, "REBOOT_CAUSE_APPLICATION_AT", "u-blox ", "OK"};
const char *rx_EchoATE0[]=		{"ATE0","OK"};
const char *rx_ATI[]=			{"Quectel_Ltd","Quectel_BC66", NULL, "OK"};
const char *rx_EchoOK[]=		{"ATOK"};/*echo like "AT+IPR=115200"+"OK" will get reduced to "ATOK" cos "+IPR=115200" is treated as URCMsg*/
const char *rx_OK[]= 			{"OK", "OK", "OK", "OK", "OK", "OK"};
const char *socket_OK[]= 		{"0", "OK"};
const char *socketRx_OK[]= 		{"0,0", "OK"};
//const char *rx_NUESTATS[]= 		{"NUESTATS: \"CELL\"", "OK"};
const char *rx_CIMI[]= 			{NULL, "OK"};
const char *rx_CGMR[]= 			{NULL, "OK"};

void BC66_LINK_LowLevelTask(void)
{
	static uint32_t _baudrateToSet= CFG_BC66_LINK_DFT_BAUDRATE;
	static bool _fwu= false;
	if(true== _fwu){_baudrateToSet= 115200;}

	//BC66_LINK_URCHandler();
	BC66_PHY_Job();
	BC66_LINK_URCHandler();//or put b4 and after to increase redundancy
	BC66_LINK_ResetHandler();

	if(BC66_PHY_STATUS_BUSY== BC66_PHY_GetJobStatus())
	{
		return;
	}

	switch(sBC66Link.state)
	{
		case RESET_STATE:
			BC66_LINK_StatusInit();
			BC66_PHY_PrepareRx();//receive interrupt
			BC66_PHY_PowerUp();
			BC66_PHY_Power_EnterPSM();/*turn of dc-dc converter*/
			BC66_PHY_Reset();
			MGT_Delay(500);/*ignore startup message cos it might be in different baudrate*/
			//BC66_PHY_TxRxJob(NULL, 0, NULL, 0, 0);/*to prevent task from sleep when we are moving to next case.*/
			sBC66Link.state= 0;
			break;

		case 0:
			BC66_PHY_Job();/*just place this here to empty queue from POR rubbish*/
			if(9600== _baudrateToSet)
			{
				BC66_PHY_TxRxJob("AT+IPR=9600\r\n", 1, rx_EchoOK, 2, 1);
			}
			else if(115200== _baudrateToSet)
			{
				BC66_PHY_TxRxJob("AT+IPR=115200\r\n", 1, rx_EchoOK, 2, 1);
			}
			sBC66Link.state= 1;
			break;

		case 1:
			if(BC66_PHY_STATUS_SUCCESS!= BC66_PHY_GetJobStatus())
			{
				if(9600== LPUART1_GetBaudrate())
				{
					BC66_PHY_InitBaudrate(115200);
				}
				else if(115200== LPUART1_GetBaudrate())
				{
					BC66_PHY_InitBaudrate(9600);
				}
				sBC66Link.state= RESET_STATE;
			}
			else
			{
				if(_baudrateToSet!= LPUART1_GetBaudrate())
				{
					BC66_PHY_InitBaudrate(_baudrateToSet);
				}
				MGT_Delay(300);/*need some delay for baud change i guess*/
				BC66_PHY_TxRxJob("ATE0\r\n", 2, rx_EchoATE0, 5, 2);/*disable echo*/
				sBC66Link.state= 0xFF01;
			}
			break;

		case 0xFF01:
			BC66_PHY_TxRxJob("AT+CMEE=2\r\n", 1, rx_OK, 5, 2);/*enable +CMEE URC and use numeric values*/
			sBC66Link.state= 2;
			break;

		case 2:
			BC66_PHY_TxRxJob2("ATI\r\n", 4, rx_ATI, 5, 2, (char *)sBC66Link.BC66Info);/*Display Product Identification Information*/
			sBC66Link.state= 3;
			break;

		case 3:
			BC66_PHY_TxRxJob("AT+CGSN=1\r\n", 1, rx_OK, 5, 2);/*get product serial number*/
			sBC66Link.state= 4;
			break;

		case 4:
			BC66_PHY_TxRxJob("AT+CFUN=0,1\r\n", 1, rx_OK, 5, 2);/*set minimum functionality after subsequent reset*/
			BC66_PHY_Power_EnterPSM();
			sBC66Link.state= 5;
			break;

		case 5:
			tfp_sprintf((char *)pucBuffer, "AT+QCGDEFCONT=\"IP\",\"%s\"\r\n", config.info.apn);/*set APN*/
			BC66_PHY_TxRxJob(pucBuffer, 1, rx_OK, 5, 2);
			sBC66Link.state= 0xFF05;

		case 0xFF05:
			BC66_PHY_TxRxJob("AT+QBANDSL=1,3,8,5,20\r\n", 1, rx_OK, 5, 2);/*Set B8,B5 and B20 as the preferred bands to be searched.*/
			//BC66_PHY_TxRxJob("AT+QBANDSL=1,1,8\r\n", 1, rx_OK, 5, 2);/*Set B8bas the preferred band to be searched.*/
			sBC66Link.state= 6;
			break;

		case 6:
			BC66_PHY_TxRxJob("AT+QRST=1\r\n", 1, rx_reset, 5, 2);/*reset*/
			sBC66Link.state= 7;
			break;

		case 7:
			BC66_PHY_TxRxJob(NULL, 5, rx_OK, 3, 0);/*emulate delay after reset*/
			sBC66Link.state= 8;
			break;

		case 8:
			BC66_PHY_Job();/*just place this here to empty queue from POR rubbish*/
			BC66_PHY_TxRxJob("ATE0\r\n", 2, rx_EchoOK, 5, 2);/*disable echo*/
			sBC66Link.state= 0xFF08;
			break;

		case 0xFF08:
			BC66_PHY_TxRxJob("AT+CMEE=2\r\n", 1, rx_OK, 5, 2);/*enable +CMEE URC and use numeric values*/
			sBC66Link.state= 9;
			break;

		case 9:
			BC66_PHY_TxRxJob("AT+QLEDMODE=1\r\n", 1, rx_OK, 5, 2);/*Configure the Network LED Patterns*/
			sBC66Link.state= 10;
			break;

		case 10:
			BC66_PHY_TxRxJob("AT+QNBIOTEVENT=1,1\r\n", 1, rx_OK, 5, 2);/*Enable the indication of PSM event*/
			sBC66Link.state= 11;
			break;

		case 11:
			BC66_PHY_TxRxJob("AT+CGPADDR=1\r\n", 1, rx_OK, 5, 2);/*show pdp address*/
			sBC66Link.state= 12;
			break;

		case 12:
			BC66_PHY_TxRxJob("AT+CEREG=5\r\n", 1, rx_OK, 5, 2);/*enable cereg urc*/
			sBC66Link.state= 13;
			break;

		case 13:
			BC66_PHY_TxRxJob("AT+CSCON=1\r\n", 1, rx_OK, 5, 2);/*enable cereg urc*/
			sBC66Link.state= 14;
			break;

		case 14:
			if(0== config.nbiot.periodicTau)
			{
				/*invalid value, skip*/
				BC66_PHY_TxRxJob(NULL, 0, NULL, 0, 0);/*to prevent task from sleep when we are moving to next case.*/
			}
			else
			{
				tfp_sprintf((char *)pucBuffer, "AT+CPSMS=1,,,\""BYTE_TO_BINARY_PATTERN"\",\""BYTE_TO_BINARY_PATTERN"\"\r\n",
						BYTE_TO_BINARY(BC66_UTIL_SecondsToGPRSTimer3(config.nbiot.periodicTau)),
						BYTE_TO_BINARY(BC66_UTIL_SecondsToGPRSTimer2(config.nbiot.activeTime)));

				BC66_PHY_TxRxJob(pucBuffer, 1, rx_OK, 5, 2);
			}
			sBC66Link.state= 15;
			break;

		case 15:
			if((0== config.nbiot.pagingTime)|| (0== config.nbiot.edrx))
			{
				/*invalid value, skip*/
				BC66_PHY_TxRxJob(NULL, 0, NULL, 0, 0);/*to prevent task from sleep when we are moving to next case.*/
			}
			else
			{
				tfp_sprintf((char *)pucBuffer, "AT+CEDRXS=1,5,\""NIBBLE_TO_BINARY_PATTERN"\",\""NIBBLE_TO_BINARY_PATTERN"\"\r\n",
						NIBBLE_TO_BINARY(BC66_UTIL_MilisecondsToPagingTime(config.nbiot.pagingTime)),
						NIBBLE_TO_BINARY(BC66_UTIL_MilisecondsToEDrx(config.nbiot.edrx)));

				BC66_PHY_TxRxJob(pucBuffer, 1, rx_OK, 5, 2);
			}
			sBC66Link.state= 16;
			break;

		case 16:
			BC66_PHY_TxRxJob("AT+CFUN=1\r\n", 1, rx_OK, 5, 2);
			BC66_PHY_Power_ExitPSM();
			sBC66Link.state= 17;
			break;

		case 17:
			if((true== sBC66Link.status.cmeErrorReceived)&& (4== sBC66Link.status.cmeErrorType))/*cfun=1 cannot execute could be cos of sim card not available*/
			{
				/*disable nbiot*/
				BC66_PHY_TxRxJob(NULL, 0, NULL, 0, 0);/*to prevent task from sleep when we are moving to next case.*/
				sBC66Link.state= DISABLE_NBIOT;
			}
			else
			{
				BC66_PHY_TxRxJob(NULL, 5, rx_OK, 3, 0);/*emulate delay*///for CFUN to power up
				sBC66Link.state= 0xFF17;
			}
			break;

		case 0xFF17:
			BC66_PHY_TxRxJob("AT+CPIN?\r\n", 1, rx_OK, 5, 2);/*this will give us extended error report*//*can only be called when cfun=1*/
			sBC66Link.state= 0xFF18;
			break;

		case 0xFF18:
			BC66_PHY_TxRxJob("AT+CEER\r\n", 1, rx_OK, 5, 2);/*this will give us extended error report*//*can only be called when cfun=1*/
			sBC66Link.state= 18;
			break;

		case 18:
			BC66_PHY_TxRxJob("AT+QCCID\r\n", 1, rx_OK, 10, 2);
			sBC66Link.state= 19;
			break;

		case 19:
			BC66_PHY_TxRxJob2("AT+CIMI\r\n", 2, rx_CIMI, 5, 2, config.info.imsi);
			sBC66Link.state= 20;
			sBC66Link.enable= true;/*TODO: remove this*/
			break;

		case 20:/*here we check whether we need to enable radio or not. Previously we just need to populate until CCID.*/
//			if(true== sBC66Link.enable)
//			{
//				bDoBackoff= true;/*for every failed network attachement, we implement back-off before restarting Sara*/
//				sBC66Link.state= 21;
//				BC66_PHY_TxRxJob(NULL, 0, NULL, 0, 0);/*to prevent task from sleep when we are moving to next case.*/
//			}
//			else
//			{
//				/*disable nbiot*/
//				bDoBackoff= false;/*no need to back off, cos we turn off not because of failed network search.*/
//				BC66_PHY_TxRxJob(NULL, 0, NULL, 0, 0);/*to prevent task from sleep when we are moving to next case.*/
//				sBC66Link.state= DISABLE_NBIOT;
//			}
//			break;

		case 21:/*check signal strength*/
			sBC66Link.status.rssi = 99;
			BC66_PHY_TxRxJob("AT+CSQ\r\n", 1, rx_OK, 5, 2);
			sBC66Link.status.csqAttemptCount++;
			sBC66Link.state= 22;
			break;

		case 22:/*wait for automatic network registration*/
			BC66_PHY_TxRxJob(NULL, 5, rx_OK, config.nbiot.delayBetweenCSQ, 0);/*emulate delay*///TODO: determine delay
			sBC66Link.state= 23;
			break;

		case 23:/*delibrate if we're connected or not*/
			if(false== BC66_LINK_NetworkIsRegistered())
			{
				if((0!= config.nbiot.maximumCSQRetry)/*if 0, we never turn off sara module*/
					&&(
							(config.nbiot.maximumCSQRetry< sBC66Link.status.csqAttemptCount)/*we going to stop trying*/
							||(Network_Registration_Unknown== sBC66Link.status.cereg.regStatus)/*sara it self has stopped trying (it will auto retry later though)*/
						)
					)
				{
					/*disable nbiot*/
					sBC66Link.state= DISABLE_NBIOT;
				}
				else/*wait and check signal/network*/
				{
					sBC66Link.state= 21;
				}
			}
			else/*successfully registered*/
			{
				if(0!= sBC66Link.status.csqAttemptCount)
				{
					sBC66Link.status.csqAttemptCount= 0;
				}
				sBC66Link.state= 35;
			}
			BC66_PHY_TxRxJob(NULL, 0, NULL, 0, 0);/*to prevent task from sleep when we are moving to next case.*/
			break;

		case 30:/*config LwM2M*/
			tfp_sprintf((char *)pucBuffer, "AT"
					"+QLWCONFIG=0,\"%s\",\"%s\""/*server ip:port*/
					",\"GKM_TEST_urn:imei:867997030045602\",20,3"
					//",\"urn:imei:867997030045487\",\"30313233343536373839\" "
					"\r\n", sBC66Link.coapIP, sBC66Link.coapPort);
			BC66_PHY_TxRxJob(pucBuffer, 1, rx_OK, 5, 2);
//			BC66_PHY_TxRxJob("AT+QLWCONFIG=0"
//					",\"223.25.247.73\""
//					",5603"
//					",\"GKM_TEST_urn:imei:867997030045487\",900,3"
//					//",\"urn:imei:867997030045487\",\"30313233343536373839\" "
//					"\r\n", 1, rx_OK, 5, 2);
//			BC66_PHY_TxRxJob("AT+QLWCONFIG=0"
//					",\"leshan.eclipseprojects.io\""
//					",5684"
//					",\"GKM_TEST_urn:imei:867997030045602\",900,0"
//					",\"GKM_TEST_urn:imei:867997030045602\",\"30313233343536373839\" "
//					"\r\n", 1, rx_OK, 5, 2);
//			BC66_PHY_TxRxJob("AT+QLWCONFIG=1"
//					",\"leshan.eclipseprojects.io\""
//					",\"5783\""
//					",\"mud_urn:imei:867997030045602\",900,0"
//					",\"mud_urn:imei:867997030045602\",\"30313233343536373839\" "
//					"\r\n", 1, rx_OK, 5, 2);
			sBC66Link.state= 31;
			break;

		case 31:/*Execute register*/
			BC66_PHY_TxRxJob("AT+QLWREG\r\n", 1, rx_OK, 5, 2);
			sBC66Link.state= 32;
			break;

		case 32:
//			BC66_PHY_TxRxJob("AT+CEER\r\n", 1, rx_OK, 5, 2);/*this will give us extended error report*/
//			sBC66Link.state= 33;
//			break;

		case 33:
//			BC66_PHY_TxRxJob("AT+QPING=1,\"8.8.8.8\"\r\n", 1, rx_OK, 5, 2);/*this will give us extended error report*/
//			sBC66Link.state= 34;
//			break;

		case 34:/*wait for automatic network registration*/
			BC66_PHY_TxRxJob(NULL, 5, rx_OK, 8, 0);/*emulate delay*///TODO: determine delay
			sBC66Link.state= DISABLE_NBIOT;
			break;

		case 35:/*wait to Enter PSM*/
			BC66_PHY_TxRxJob(NULL, 5, rx_OK, 60, 0);/*emulate delay*///TODO: determine delay
			sBC66Link.state= 36;
			DBG_Print(">>>>>Wait to Enter PSM: %d uA. \r\n",  (int32_t)BATTSENSOR_GetCurrent());
			//BC66_PHY_SetRxTxPinOD(true, true);
			break;

		case 36:/*Exit PSM*/
			//BC66_PHY_SetRxTxPinOD(false, false);
			BC66_PHY_ExitPSM();
			sBC66Link.state= 37;
			DBG_Print(">>>>>Exiting PSM: %d uA. \r\n",  (int32_t)BATTSENSOR_GetCurrent());
			break;

		case 37:/*wait to Exit PSM*/
			BC66_PHY_TxRxJob(NULL, 5, rx_OK, 60, 0);/*emulate delay*///TODO: determine delay
			sBC66Link.state= DISABLE_NBIOT;
			DBG_Print(">>>>>Wait to Exit PSM: %d uA. \r\n",  (int32_t)BATTSENSOR_GetCurrent());
			break;

		case DISABLE_NBIOT:
			//BC66_LINK_Init();
			BC66_PHY_SetRxTxPinOD(true, true);
			sBC66Link.state= 0xFFFF;
			DBG_Print(">>>>>Nbiot Disabled: %d uA. \r\n",  (int32_t)BATTSENSOR_GetCurrent());
			break;

		case 0xFFFF:
			break;

		default:
			MGT_FailureHandler();
			break;
	}
}

void BC66_LINK_Task(void)
{
	BC66_LINK_LowLevelTask();
}

uint8_t BC66_LINK_SyncRssi(void)
{
	if(WAIT_FOR_REQUEST_STATE==	sBC66Link.state)
	{
		sBC66Link.status.rssiQueryReceived= true;
		sBC66Link.status.rssi= 99;
		if(true== BC66_PHY_IsIdle())
		{
			BC66_PHY_TxRxJob(NULL, 0, NULL, 0, 0);/*to prevent task from sleep.*/
		}
		return 0;
	}
	return 1;
}

uint8_t BC66_LINK_GetRssi(void)
{
	return sBC66Link.status.rssi;
}

void BC66_LINK_TurnOff(void)
{
	BC66_PHY_PowerPin(0);
	BC66_PHY_PowerBypassPin(1);
	BC66_PHY_PowerSignalPin(0);
	BC66_PHY_ResetPin(0);
}

void BC66_LINK_TurnOn(void)
{
	BC66_PHY_PowerPin(1);
	BC66_PHY_PowerBypassPin(0);
	BC66_PHY_PowerSignalPin(1);
	BC66_PHY_ResetPin(1);
}

void BC66_LINK_HardReset(void)
{
	BC66_LINK_TurnOff();
	MGT_Delay(1000);
	BC66_LINK_TurnOn();
	sBC66Link.status.resetPending= true;
}

bool BC66_LINK_KeepAwake(void)
{
	if(
		(true== BC66_PHY_KeepAwake())
		//|| (0!= BC66_APP_GetTaskState())
	  )
	{
		return true;
	}

	return false;
}



