/*
 * bc66handler.c
 *
 *  Created on: 6 Feb 2021
 *      Author: muhammad.ahamad@georgekent.net
 */

#include "common.h"
#include "bc66link.h"
#include "bc66phy.h"

void BC66HANDLER_URC(BC66LINK_t *_sBC66Link)
{
	if(0!= BC66PHY_URCMsg_Depth())
	{
		uint8_t _depth= BC66PHY_URCMsg_Depth();
		char* _URCMsg= NULL;

		while(_depth--)
		{
			_URCMsg= BC66PHY_URCMsg_Peek();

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
					_sBC66Link->status.isAttached= false;
				}
				else if(0== strcmp(_URCMsg+ strlen("+CGATT:"), "1"))
				{
					_sBC66Link->status.isAttached= true;
				}
				else
				{
					_sBC66Link->status.isAttached= false;
				}
			}
			else if(NULL!= strstr(_URCMsg, "+CPSMS:"))
			{
				char *_token= strtok(_URCMsg+ strlen("+CPSMS:"), ",");
				if(1!= atoi(_token))
				{
					_sBC66Link->status.cpsmsIsEnabled= false;
				}
				else
				{
					atoi(strtok(NULL, ","));/*RAU value, not used*/
					atoi(strtok(NULL, ","));/*GPRS ready timer value, not used*/
					_sBC66Link->status.cpsmsTauValue= atoi(strtok(NULL, ","));/*TAU*/
					_sBC66Link->status.cpsmsActiveTimeValue= atoi(strtok(NULL, ","));/*Active Time*/

					_sBC66Link->status.cpsmsIsEnabled= true;
				}
			}
			else if(NULL!= strstr(_URCMsg, "+CEDRXRDP:"))
			{
//				char* _paramString = _URCMsg+ strlen("+CEDRXRDP:");
//				char* _marker;
//				_sBC66Link->status.eDrx.actType = strtol(_paramString, &_marker, 10);
//				if(5== _sBC66Link->status.eDrx.actType )
//				{
//					_sBC66Link->status.eDrx.requested= BC66UTIL_EDrxToMiliseconds(strtol(_marker+ 1, &_marker, 2));
//					_sBC66Link->status.eDrx.provided= BC66UTIL_EDrxToMiliseconds(strtol(_marker+ 1, &_marker, 2));
//					_sBC66Link->status.eDrx.pagingTime= BC66UTIL_PagingTimeToMiliseconds(strtol(_marker+ 2, &_marker, 2));/*in miliseconds*/
//				}
			}
			else if(NULL!= strstr(_URCMsg, "+CEREG:"))
			{
				char* _paramString = _URCMsg+ strlen("+CEREG:");
				char* _marker;
				_sBC66Link->status.cereg.regStatus= (BC66LINK_Network_t)strtol(_paramString, &_marker, 10);
				_sBC66Link->status.cereg.trackingAreaCode= strtol(_marker+ 1, &_marker, 16);
				_sBC66Link->status.cereg.cellId= strtol(_marker+ 1, &_marker, 16);
				_sBC66Link->status.cereg.accessTechnology= strtol(_marker+ 1, &_marker, 10);
				_sBC66Link->status.cereg.rejectType= strtol(_marker+ 1, &_marker, 10);
				_sBC66Link->status.cereg.rejectCause= strtol(_marker+ 1, &_marker, 10);
				_sBC66Link->status.cereg.activeTime_raw= strtol(_marker+ 1, &_marker, 2);
				_sBC66Link->status.cereg.periodicTau_raw= strtol(_marker+ 1, &_marker, 2);
				_sBC66Link->status.cereg.activeTime= BC66UTIL_GPRSTimer2ToSeconds(_sBC66Link->status.cereg.activeTime_raw);
				_sBC66Link->status.cereg.periodicTau= BC66UTIL_GPRSTimer3ToSeconds(_sBC66Link->status.cereg.periodicTau_raw);
			}
			else if(NULL!= strstr(_URCMsg, "+CSQ:"))//+CSQ: 28,99
			{
				char *_token= strtok(_URCMsg+ strlen("+CSQ:"), ",");
				_sBC66Link->status.rssi = atoi(_token);
//				if((true== eCurrentTrx->transactionInProgress)
//						&&(Trx_Rssi== eCurrentTrx->exchangeType))
//				{
//					eCurrentTrx->rxLen= 1;
//					(eCurrentTrx->rxBuffer)[0]= _sBC66Link->status.rssi;
//					_sBC66Link->data.isSent= true;
//					_sBC66Link->data.isReceived= true;
//					eCurrentTrx->txSent= true;
//					eCurrentTrx->rxReceived= true;
//					eCurrentTrx->transactionInProgress= false;
//					eCurrentTrx->transactionCompleted= true;
//				}
			}
			else if(NULL!= strstr(_URCMsg, "+NSMI:SENT"))
			{
//				if((true== eCurrentTrx->transactionInProgress)
//						&&(Trx_Cdp== eCurrentTrx->exchangeType))
//				{
//					eCurrentTrx->txSent= true;
//					if(NULL== eCurrentTrx->rxBuffer)/*requester not expecting any reply*/
//					{
//						eCurrentTrx->transactionInProgress= false;
//						eCurrentTrx->transactionCompleted= true;
//					}
//				}
			}
			else if(NULL!= strstr(_URCMsg, "+NNMI:"))
			{
//				if((true== eCurrentTrx->transactionInProgress)
//						&&(Trx_Cdp== eCurrentTrx->exchangeType))
//				{
//					char *_token= strtok(_URCMsg+ strlen("+NNMI:"), ",");
//					eCurrentTrx->rxLen= atoi(_token);
//					if(0!= eCurrentTrx->rxLen)
//					{
//						UTILI_HexStringToBytes(eCurrentTrx->rxBuffer, strtok(NULL, ","), eCurrentTrx->rxLen);
//					}
//					eCurrentTrx->rxReceived= true;
//					eCurrentTrx->transactionInProgress= false;
//					eCurrentTrx->transactionCompleted= true;
//				}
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
//										_sBC66Link->data.isSent= true;
//										_sBC66Link->data.isReceived= true;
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
//												_sBC66Link->data.isSent= true;
//												_sBC66Link->data.isReceived= true;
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
////								_sBC66Link->data.isSent= true;
////								_sBC66Link->data.isReceived= true;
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
//							_sBC66Link->data.isSent= true;
//							_sBC66Link->data.isReceived= true;
//							eCurrentNbiotTrx->txSent= true;
//							eCurrentNbiotTrx->rxReceived= false;/*bugfix*/
//							eCurrentNbiotTrx->transactionInProgress= false;
//							eCurrentNbiotTrx->transactionCompleted= true;
//							config.nbiot.transmitFailed++;
//						}
//					}
//					else/*non 2 respond code*/
//					{
//						_sBC66Link->data.isSent= true;
//						_sBC66Link->data.isReceived= true;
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
					_sBC66Link->status.ufotas01Received= true;/*indicate sara-n2 reset*/
				}
			}
			else if(NULL!= strstr(_URCMsg, "+NPSMR:"))
			{
				if(0== strcmp(_URCMsg+ strlen("+NPSMR:"), "0"))
				{
					_sBC66Link->status.inPowerSavingMode= false;
				}
				else if(0== strcmp(_URCMsg+ strlen("+NPSMR:"), "1"))
				{
					_sBC66Link->status.inPowerSavingMode= true;
				}
			}
			else if(NULL!= strstr(_URCMsg, "NUESTATS:"))/*special handling for non urc message*//*p/s: " and spaced remove*/
			{
//				char *_token= strtok(_URCMsg+ strlen("NUESTATS:"), ",");
//				if(0== strcmp(_token, "RADIO"))
//				{
//					_token= strtok(NULL, ",");
//					if(0== strcmp(_token, "Signalpower"))		{ _sBC66Link->status.radio.signalPower= atoi(strtok(NULL, ",")); }
//					else if(0== strcmp(_token, "Totalpower"))	{ _sBC66Link->status.radio.totalPower= atoi(strtok(NULL, ",")); }
//					else if(0== strcmp(_token, "TXpower"))		{ _sBC66Link->status.radio.txPower= atoi(strtok(NULL, ",")); }
//					else if(0== strcmp(_token, "TXtime"))		{ _sBC66Link->status.radio.txTime= config.nbiot.radioTxTimeOffset+ (atol(strtok(NULL, ","))); }
//					else if(0== strcmp(_token, "RXtime"))		{ _sBC66Link->status.radio.rxTime= config.nbiot.radioRxTimeOffset+ (atol(strtok(NULL, ","))); }
//					else if(0== strcmp(_token, "CellID"))		{ _sBC66Link->status.radio.cellID= atol(strtok(NULL, ",")); }
//					else if(0== strcmp(_token, "ECL"))			{ _sBC66Link->status.radio.ecl= (uint8_t)atoi(strtok(NULL, ",")); }
//					else if(0== strcmp(_token, "SNR"))			{ _sBC66Link->status.radio.snr= atoi(strtok(NULL, ",")); }
//					else if(0== strcmp(_token, "EARFCN"))		{ _sBC66Link->status.radio.earfcn= atoi(strtok(NULL, ",")); }
//					else if(0== strcmp(_token, "PCI"))			{ _sBC66Link->status.radio.pci= atoi(strtok(NULL, ",")); }
//					else if(0== strcmp(_token, "RSRQ"))			{ _sBC66Link->status.radio.rsrq= atoi(strtok(NULL, ",")); }
//				}
//				else if(0== strcmp(_token, "BLER"))
//				{
//					_token= strtok(NULL, ",");
//					if(0== strcmp(_token, "RLCULBLER"))				{ _sBC66Link->status.bler.rlcUlBler= (uint16_t)atoi(strtok(NULL, ",")); }
//					else if(0== strcmp(_token, "RLCDLBLER"))		{ _sBC66Link->status.bler.rlcDlBler= (uint16_t)atoi(strtok(NULL, ",")); }
//					else if(0== strcmp(_token, "MACULBLER"))		{ _sBC66Link->status.bler.macUlBler= (uint16_t)atoi(strtok(NULL, ",")); }
//					else if(0== strcmp(_token, "MACDLBLER"))		{ _sBC66Link->status.bler.macDlBler= (uint16_t)atoi(strtok(NULL, ",")); }
//					else if(0== strcmp(_token, "TotalTXbytes"))		{ _sBC66Link->status.bler.totalTxBytes= config.nbiot.blerTotalTxBytesOffset+ atol(strtok(NULL, ",")); }
//					else if(0== strcmp(_token, "TotalRXbytes"))		{ _sBC66Link->status.bler.totalRxBytes= config.nbiot.blerTotalRxBytesOffset+ atol(strtok(NULL, ",")); }
//					else if(0== strcmp(_token, "TotalTXblocks"))	{ _sBC66Link->status.bler.totalTxBlocks= config.nbiot.blerTotalTxBlocksOffset+ atol(strtok(NULL, ",")); }
//					else if(0== strcmp(_token, "TotalRXblocks"))	{ _sBC66Link->status.bler.totalRxBlocks= config.nbiot.blerTotalRxBlocksOffset+ atol(strtok(NULL, ",")); }
//					else if(0== strcmp(_token, "TotalRTXblocks"))	{ _sBC66Link->status.bler.totalRtxBlocks= config.nbiot.blerTotalRtxBlocksOffset+ atol(strtok(NULL, ",")); }
//					else if(0== strcmp(_token, "TotalACK/NACKRX"))	{ _sBC66Link->status.bler.totalAckNackRx= config.nbiot.blerTotalAckNackRxOffset+ atol(strtok(NULL, ",")); }
//				}
//				else if(0== strcmp(_token, "THP"))
//				{
//					_token= strtok(NULL, ",");
//					if(0== strcmp(_token, "RLCUL"))				{ _sBC66Link->status.thp.rlcUl= (uint16_t)atoi(strtok(NULL, ",")); }
//					else if(0== strcmp(_token, "RLCDL"))		{ _sBC66Link->status.thp.rlcDl= (uint16_t)atoi(strtok(NULL, ",")); }
//					else if(0== strcmp(_token, "MACUL"))		{ _sBC66Link->status.thp.macUl= (uint16_t)atoi(strtok(NULL, ",")); }
//					else if(0== strcmp(_token, "MACDL"))		{ _sBC66Link->status.thp.macDl= (uint16_t)atoi(strtok(NULL, ",")); }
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
//							BC66_TrxNuestats_t *_nuestats;
//							_nuestats= (BC66_TrxNuestats_t *)eCurrentNbiotTrx->rxBuffer;
//							eCurrentNbiotTrx->rxLen= sizeof(BC66_TrxNuestats_t);
//							_nuestats->signalPower= _sBC66Link->status.radio.signalPower;
//							_nuestats->totalPower= _sBC66Link->status.radio.totalPower;
//							_nuestats->txPower= _sBC66Link->status.radio.txPower;
//							_nuestats->cellID= _sBC66Link->status.radio.cellID;
//							_nuestats->ecl= _sBC66Link->status.radio.ecl;
//							_nuestats->snr= _sBC66Link->status.radio.snr;
//							_nuestats->earfcn= _sBC66Link->status.radio.earfcn;
//							_nuestats->pci= _sBC66Link->status.radio.pci;
//							_nuestats->rsrq= _sBC66Link->status.radio.rsrq;
//							_nuestats->rejectType= _sBC66Link->status.cereg.rejectType;
//							_nuestats->rejectCause= _sBC66Link->status.cereg.rejectCause;
//							_sBC66Link->data.isSent= true;
//							_sBC66Link->data.isReceived= true;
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
				if(0== strcmp(_token, "AUTOCONNECT"))						{ _sBC66Link->status.nconfig.autoconnect= (0== strcmp(strtok(NULL, ","), "TRUE"))? 1: 0; }
				else if(0== strcmp(_token, "CR_0354_0338_SCRAMBLING"))		{ _sBC66Link->status.nconfig.cr03540338Scrambling= (0== strcmp(strtok(NULL, ","), "TRUE"))? 1: 0; }
				else if(0== strcmp(_token, "CR_0859_SI_AVOID"))				{ _sBC66Link->status.nconfig.cr0859CiAvoid= (0== strcmp(strtok(NULL, ","), "TRUE"))? 1: 0; }
				else if(0== strcmp(_token, "COMBINE_ATTACH"))				{ _sBC66Link->status.nconfig.combineAttach= (0== strcmp(strtok(NULL, ","), "TRUE"))? 1: 0; }
				else if(0== strcmp(_token, "CELL_RESELECTION"))				{ _sBC66Link->status.nconfig.cellReselection= (0== strcmp(strtok(NULL, ","), "TRUE"))? 1: 0; }
				else if(0== strcmp(_token, "ENABLE_BIP"))					{ _sBC66Link->status.nconfig.enableBip= (0== strcmp(strtok(NULL, ","), "TRUE"))? 1: 0; }
				else if(0== strcmp(_token, "NAS_SIM_POWER_SAVING_ENABLE"))	{ _sBC66Link->status.nconfig.NASSimPowerSavingEnable= (0== strcmp(strtok(NULL, ","), "TRUE"))? 1: 0; }
				else if(0== strcmp(_token, "RLF_UPDATE"))					{ _sBC66Link->status.nconfig.rlfUpdate= (0== strcmp(strtok(NULL, ","), "TRUE"))? 1: 0; }
			}
			else if(NULL!= strstr(_URCMsg, "+CMEERROR"))
			{
				_sBC66Link->status.cmeErrorReceived= true;/*513 module not registered*/
				_sBC66Link->status.cmeErrorType= atoi(_URCMsg+ strlen("+CMEERROR:"));
			}
			else if(NULL!= strstr(_URCMsg, "+QNBIOTEVENT:"))
			{
				char *_token= strtok(_URCMsg+ strlen("+QNBIOTEVENT:"), ",");
				if(0== strcmp(_token, "ENTERPSM"))
				{
					BC66PHY_Power_EnterPSM();
				}
				else if(0== strcmp(_token, "EXITPSM"))
				{
					BC66PHY_Power_ExitPSM();
				}
			}
			else if(NULL!= strstr(_URCMsg, "+QLWREG:"))
			{
				_sBC66Link->urc.QLWREG= (uint8_t)atoi(_URCMsg+ strlen("+QLWREG:"));
			}
			else if(NULL!= strstr(_URCMsg, "+QLWADDOBJ:"))
			{
				char *_token= strtok(_URCMsg+ strlen("+QLWADDOBJ:"), ",");
				_sBC66Link->urc.QLWADDOBJ= atoi(_token);
			}

			BC66PHY_URCMsg_Dequeue();
		}
	}
}


void BC66HANDLER_Reset(BC66LINK_t *_sBC66Link)
{
	if((true== _sBC66Link->status.ufotas01Received)&& (false== _sBC66Link->status.isWaitingForUfotas01))/*uninteded sara-n2 reset*/
	{
		if(true== _sBC66Link->status.resetPending)
		{
			_sBC66Link->status.resetPending= false;
		}
		else
		{
			//config.diagnostic.nbiotSelfResetCount++;
		}

//		if((0!= MSG_Msg_Depth())&& (Nbiot_TaskId== MSG_Msg_TaskId_Peek()))
//		{
//			(void)MSG_Msg_Dequeue();/*consume message; but no process to indicate failure*/
//		}
		while(true== BC66PHY_IsTxInProgress())
		{

		}
		BC66LINK_SaveContext();/*save previous tx/rx time*/
		_sBC66Link->state= BC66LINK_STATE_RESET;
		BC66PHY_ResetJob();
	}
}
