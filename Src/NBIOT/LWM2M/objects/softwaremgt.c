/*
 * softwaremgt.c
 *
 *  Created on: 9 Dec 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#include "common.h"
#include "lwm2m.h"
#include "cbor.h"
#include "lwobject.h"
#include "sensor.h"
#include "softwaremgt.h"
#include "msg.h"

//#define DBG_Print

bool _domne= false;
__IO static BC66LINK_Transaction_t eBc66Trx= {
		.type= COAP_Bc66LinkTransactionType,
		.timeout_ms= 20000,
		.TransactionCompletedCb= NULL,
};
__IO static uint8_t pucBuffer[1024];
char cIPAddr[255];
uint16_t wPort;
char cURI[255];
static bool bCoapCreateDone= false;
static uint8_t ucCoapCreateRetry= 0;
uint8_t ucConfigOptionStatus;/*0= success, 1= failed, 0xFF= pending*/
uint8_t ucSendStatus;/*0= success, 1= failed, 0xFF= pending*/
uint8_t ucResponseStatus;/*0= success, 1= failed, 0xFF= pending*/
time_t tTimestamp;
static char *cPskId= "";
static char *cPsk= "";

void SWMGT_Link_HardReset(void)
{
	BC66LINK_ResetModem();
}

void SWMGT_Response(void *_param)
{
	BC66LINK_Coap_Response_t *_response= (BC66LINK_Coap_Response_t *)_param;

	ucResponseStatus= 0;
}

void SWMGT_Request(void *_param)
{
	BC66LINK_Coap_Request_t *_request= (BC66LINK_Coap_Request_t *)_param;
}

void SWMGT_Recovery(void *_param)
{
	BC66LINK_Coap_Recovery_t *_recovery= (BC66LINK_Coap_Recovery_t *)_param;

	DBG_Print("GKCOAP Recovery.\r\n");

	if(1== _recovery->state)/*fail, need to re-create using AT+QCOAPCREATE after failure*/
	{
		bCoapCreateDone= false;
		DBG_Print("GKCOAP Recovery triggered.\r\n");
	}
}

uint16_t SWMGT_PopulateSwUpdatePacket(uint8_t _type, uint32_t _currPacket, char * _version, uint8_t *_payloadBuf)
{
	uint16_t _payloadLen= 0;

	switch(_type)
	{
		case 0:/*get info*/
			_payloadBuf[_payloadLen++]= _type;/*request type: get info*/
			_payloadBuf[_payloadLen++]= (uint8_t)((config.flash.partition== CFG_PARTITION_1)? CFG_PARTITION_2: CFG_PARTITION_1);
			break;

		case 1:/*get packet*/
			_payloadBuf[_payloadLen++]= _type;/*request type: get data*/
			_payloadBuf[_payloadLen++]= (uint8_t)((config.flash.partition== CFG_PARTITION_1)? CFG_PARTITION_2: CFG_PARTITION_1);
			memcpy(_payloadBuf+ _payloadLen, _version, strlen(_version));
			_payloadLen+= strlen(_version);
			_payloadBuf[_payloadLen++]= '\0';/*string termination*/
			memcpy(_payloadBuf+ _payloadLen, &_currPacket, 4);
			_payloadLen+= 4;
			break;
	}

	return _payloadLen;
}

void SWMGT_RefreshResources(LWOBJ_Obj_t *pLwObj)
{
}

void SWMGT_NotifyResource(LWOBJ_Obj_t *pLwObj, uint8_t _resourceNo, bool _force)
{
	if((false== _force) && (false== pLwObj->resource[_resourceNo].observe))
	{
		return;
	}
	else
	{
		pLwObj->resource[_resourceNo].notify= true;
	}
}

void SWMGT_Execute(LWOBJ_Obj_t *pLwObj, uint8_t _resourceNo)
{
	switch(_resourceNo)
	{
		case UNINSTALL_SwMgtResource:
			pLwObj->resource[UPDATE_STATE_SwMgtResource].value.integer=	INITIAL_SwMgtUpdateState;
			PRACT_NotifyResource(pLwObj, UPDATE_STATE_SwMgtResource, false);
			break;

		case INSTALL_SwMgtResource:
			pLwObj->resource[UPDATE_STATE_SwMgtResource].value.integer=	INSTALLED_SwMgtUpdateState;
			PRACT_NotifyResource(pLwObj, UPDATE_STATE_SwMgtResource, false);
			pLwObj->resource[UPDATE_RESULT_SwMgtResource].value.integer= SUCCESSSFULLY_INSTALLED_SwMgtUpdateResult;
			PRACT_NotifyResource(pLwObj, UPDATE_RESULT_SwMgtResource, false);
			break;

		case ACTIVATE_SwMgtResource:
			/*do a bank switch*/
			DBG_Print("SWMGT_Activate.\r\n");
			TLV_t _tlv;
			uint8_t _v[6];
			uint8_t _rv[1];
			_tlv.Tg= SYS_TLVTag;
			_tlv.t= SWITCH_FLASH_SysTLVTag;
			_tlv.v= _v;
			_tlv.rv= _rv;
			_v[0]= (uint8_t)((config.flash.partition== CFG_PARTITION_1)? CFG_PARTITION_2: CFG_PARTITION_1);
			memcpy(_v+ 1, &pLwObj->rte.swMgt->swUpdate.flashWrittenBytes, 4);
			memcpy(_v+ 5, &pLwObj->rte.swMgt->swUpdate.flashChecksum, 2);
			SYS_TLVRequest(&_tlv);

			pLwObj->resource[PACKAGE_URI_SwMgtResource].valueLen= 0;
			pLwObj->resource[PACKAGE_URI_SwMgtResource].value.string[0]= '\0';
			PRACT_NotifyResource(pLwObj, PACKAGE_URI_SwMgtResource, false);
			pLwObj->resource[UPDATE_STATE_SwMgtResource].value.integer=	INITIAL_SwMgtUpdateState;
			PRACT_NotifyResource(pLwObj, UPDATE_STATE_SwMgtResource, false);
			pLwObj->resource[ACTIVATION_STATE_SwMgtResource].value.integer=	1;/*1: enabled*/
			PRACT_NotifyResource(pLwObj, ACTIVATION_STATE_SwMgtResource, false);
			_domne= true;
			break;

		case DEACTIVATE_SwMgtResource:
			pLwObj->resource[UPDATE_STATE_SwMgtResource].value.integer=	INITIAL_SwMgtUpdateState;
			PRACT_NotifyResource(pLwObj, UPDATE_STATE_SwMgtResource, false);
			break;
	}
}

ErrorStatus SWMGT_ProcessPackageURI(LWOBJ_Obj_t *pLwObj)
{
	if(0!= strlen(pLwObj->resource[PACKAGE_URI_SwMgtResource].value.string))
	{
		char serverURI[SWMGT_CFG_URI_MAX_LEN]= {0};
		memcpy(serverURI, pLwObj->resource[PACKAGE_URI_SwMgtResource].value.string,  pLwObj->resource[PACKAGE_URI_SwMgtResource].valueLen);
		if(NULL!= strstr(serverURI, "coap://"))
		{
			char *_token= strtok(serverURI+ strlen("coap://"), ":");
			memcpy(cIPAddr, _token, strlen(_token));
			wPort= atoi(strtok(NULL, "/"));
			_token= strtok(NULL, "\0");
			cURI[0]= '/';
			memcpy(cURI+ 1, _token, strlen(_token));

			return SUCCESS;
		}
	}

	return ERROR;
}

void SWMGT_Init(LWOBJ_Obj_t *pLwObj)
{
	BC66LINK_Init();
	BC66LINK_COAP_SetResponseCallback(SWMGT_Response);
	BC66LINK_COAP_SetRequestCallback(SWMGT_Request);
	BC66LINK_COAP_SetRecoveryCallback(SWMGT_Recovery);/*this is important, we may need to re-create COAP after deep sleep*/

//	/*read only*/
//	if((DOWNLOADED_SwMgtUpdateState<= pLwObj->resource[UPDATE_STATE_SwMgtResource].value.integer)
//		|| (SUCCESSSFULLY_INSTALLED_SwMgtUpdateResult== pLwObj->resource[UPDATE_RESULT_SwMgtResource].value.integer))
//	{
//		pLwObj->resource[PKG_NAME_SwMgtResource].value.string= config.system.name;
//		pLwObj->resource[PKG_NAME_SwMgtResource].valueLen= strlen(config.system.name);
//		pLwObj->resource[PKG_VERSION_SwMgtResource].value.string= config.system.fwVersion;
//		pLwObj->resource[PKG_VERSION_SwMgtResource].valueLen= strlen(config.system.fwVersion);
//	}
//	else
//	{
//		pLwObj->resource[PKG_NAME_SwMgtResource].value.string= 0;
//		pLwObj->resource[PKG_NAME_SwMgtResource].valueLen= 0;
//		pLwObj->resource[PKG_VERSION_SwMgtResource].value.string= 0;
//		pLwObj->resource[PKG_VERSION_SwMgtResource].valueLen= 0;
//	}
//	pLwObj->resource[UPDATE_STATE_SwMgtResource].value.integer= INITIAL_SwMgtUpdateState;
//	pLwObj->resource[UPDATE_RESULT_SwMgtResource].value.integer= INITIAL_SwMgtUpdateResult;
//	pLwObj->resource[ACTIVATION_STATE_SwMgtResource].value.integer= ENABLED_SwMgtInstance;/*this firmware is the software, thus this would forever be enabled.*/
//
//	/*write*/
//	pLwObj->resource[PACKAGE_URI_SwMgtResource].valueLen= strlen(pLwObj->resource[PACKAGE_URI_SwMgtResource].value.string);

	pLwObj->resource[INSTALL_SwMgtResource].value.execute=
	pLwObj->resource[UNINSTALL_SwMgtResource].value.execute=
	pLwObj->resource[ACTIVATE_SwMgtResource].value.execute=
	pLwObj->resource[DEACTIVATE_SwMgtResource].value.execute= SWMGT_Execute;

	SWMGT_RefreshResources(pLwObj);
	SWMGT_ProcessPackageURI(pLwObj);/*to support resuming download after reboot(untested)*/

	//pLwObj->resource[UPDATE_STATE_SwMgtResource].value.integer= INITIAL_SwMgtUpdateState;
	//pLwObj->rte.swMgt->swUpdate.state= 0;
	//pLwObj->resource[UPDATE_STATE_SwMgtResource].value.integer=	DOWNLOADED_SwMgtUpdateState;
	//pLwObj->resource[UPDATE_RESULT_SwMgtResource].value.integer= DOWNLOADING_SwMgtUpdateResult;
}

time_t SWMGT_Task(LWOBJ_Obj_t *pLwObj, time_t _currTime, uint64_t _currMask)
{
	time_t _awakeTime= _currTime+ LWOBJ_CFG_MAX_SLEEP_TIME_S;

	if(true== pLwObj->written)
	{
		pLwObj->written= false;
		SWMGT_RefreshResources(pLwObj);
	}

	if(IDLE_SwDownloadState!= pLwObj->rte.swMgt->swUpdate.state)
	{
		if((true== eBc66Trx.transactionInQueue)|| (true== eBc66Trx.transactionInProgress))
		{
			return LWOBJ_CFG_MIN_SLEEP_TIME_S;
		}

		if(true== eBc66Trx.transactionCompleted)
		{
			eBc66Trx.transactionCompleted= false;
			switch(eBc66Trx.coapType)
			{
				case CREATE_Bc66LinkCoap:
					if(SUCCESS_TransactionStatus== eBc66Trx.status)
					{
						bCoapCreateDone= true;
						ucCoapCreateRetry= 0;
					}
					else
					{
						ucCoapCreateRetry++;
						if(3<= ucCoapCreateRetry)
						{
							DBG_Print("GKCOAP Create retry exceeded.\r\n");
							ucCoapCreateRetry= 0;
							/*TODO: request bc66 reboot*/
							SWMGT_Link_HardReset();
						}
					}
					break;

				case CONFIG_OPTION_Bc66LinkCoap:
					ucConfigOptionStatus= (SUCCESS_TransactionStatus== eBc66Trx.status)? 0: 1;
					break;

				case SEND_Bc66LinkCoap:
					ucSendStatus= (SUCCESS_TransactionStatus== eBc66Trx.status)? 0: 1;
					break;

				case GK_POST_Bc66LinkCoap:
					ucSendStatus= (SUCCESS_TransactionStatus== eBc66Trx.status)? 0: 1;
					break;

				default:
					break;

			}
		}
	}
	switch(pLwObj->resource[UPDATE_STATE_SwMgtResource].value.integer)
	{
		case INITIAL_SwMgtUpdateState:
			if(0== tTimestamp)
			{
				if(SUCCESS== SWMGT_ProcessPackageURI(pLwObj))
				{
					tTimestamp= SYS_GetTimestamp_s()+ 5;
				}
				else if(0!= strlen(pLwObj->resource[PACKAGE_URI_SwMgtResource].value.string))
				{
					pLwObj->resource[UPDATE_RESULT_SwMgtResource].value.integer= INVALID_URI_SwMgtUpdateResult;
				}
			}
			else if(SYS_GetTimestamp_s()>= tTimestamp)
			{
				if(_domne)
				{
					pLwObj->resource[ACTIVATION_STATE_SwMgtResource].value.integer=	0;/*1: enabled*/
					PRACT_NotifyResource(pLwObj, ACTIVATION_STATE_SwMgtResource, false);
					pLwObj->resource[UPDATE_STATE_SwMgtResource].value.integer= DOWNLOADED_SwMgtUpdateState;
					PRACT_NotifyResource(pLwObj, UPDATE_STATE_SwMgtResource, false);
//					pLwObj->rte.swMgt->swUpdate.state= IDLE_SwDownloadState;/*no update required*/
//					pLwObj->resource[UPDATE_STATE_SwMgtResource].value.integer=	INITIAL_SwMgtUpdateState;
//					PRACT_NotifyResource(pLwObj, UPDATE_STATE_SwMgtResource, false);
//					pLwObj->resource[UPDATE_RESULT_SwMgtResource].value.integer= SUCCESSSFULLY_INSTALLED_SwMgtUpdateResult;
//					PRACT_NotifyResource(pLwObj, UPDATE_RESULT_SwMgtResource, false);
//					pLwObj->resource[ACTIVATION_STATE_SwMgtResource].value.integer=	1;/*1: enabled*/
//					PRACT_NotifyResource(pLwObj, ACTIVATION_STATE_SwMgtResource, false);
				}
				else
				{
					pLwObj->resource[UPDATE_STATE_SwMgtResource].value.integer= DOWNLOAD_STARTED_SwMgtUpdateState;
					PRACT_NotifyResource(pLwObj, UPDATE_STATE_SwMgtResource, false);

					DBG_Print("SwMgt download started. \r\n");
					pLwObj->rte.swMgt->swUpdate.state= IDLE_SwDownloadState;
				}
				_awakeTime= _currTime;
			}
			else
			{
				_awakeTime= UTILI_GetSmallerTime(_awakeTime, tTimestamp);
			}
			break;
		case DOWNLOAD_STARTED_SwMgtUpdateState:
			_awakeTime= _currTime;
			if(false== bCoapCreateDone)
			{
				eBc66Trx.coapType= CREATE_Bc66LinkCoap;
				eBc66Trx.coap.Create.port= config.nbiot.gkcoap.localPort;
				eBc66Trx.coap.Create.mode= NONE_Bc66LinkCoapEncryption;//config.nbiot.gkcoap.mode;
				eBc66Trx.coap.Create.pskId= cPskId;//config.nbiot.gkcoap.pskId;
				eBc66Trx.coap.Create.psk= cPsk;//config.nbiot.gkcoap.psk;

				if(SUCCESS== BC66LINK_Enqueue(&eBc66Trx))
				{
					ucSendStatus= 0xFF;/*pending*/
					ucResponseStatus= 0xFF;/*pending*/
					pLwObj->rte.swMgt->swUpdate.state= GET_INFO_SwDownloadState;
				}
				break;
			}
			else
			{
				if(IDLE_SwDownloadState== pLwObj->rte.swMgt->swUpdate.state)
				{
					pLwObj->rte.swMgt->swUpdate.state= pLwObj->rte.swMgt->swUpdate.prevState= GET_INFO_SwDownloadState;
				}
			}
			switch(pLwObj->rte.swMgt->swUpdate.state)
			{
				case IDLE_SwDownloadState:
					pLwObj->rte.swMgt->swUpdate.isRequested= false;
					pLwObj->rte.swMgt->swUpdate.isCompleted= false;
					pLwObj->rte.swMgt->swUpdate.retryCount= 0;
					pLwObj->rte.swMgt->swUpdate.isOnGoing= false;
					pLwObj->rte.swMgt->swUpdate.currentPacket= 0;
					pLwObj->rte.swMgt->swUpdate.flashWrittenBytes= 0x00;
					pLwObj->rte.swMgt->swUpdate.flashChecksum= 0x0000;
					pLwObj->rte.swMgt->swUpdate.status= 0;
					break;
				case GET_INFO_SwDownloadState:
					{
						uint16_t _len= SWMGT_PopulateSwUpdatePacket(0, 0, NULL, (uint8_t *)pucBuffer);
						eBc66Trx.coapType= GK_POST_Bc66LinkCoap;
						eBc66Trx.coap.GKPost.uri= cURI;
						eBc66Trx.coap.GKPost.ipAddr= cIPAddr;
						eBc66Trx.coap.GKPost.port= wPort;
						eBc66Trx.coap.GKPost.length= _len;
						eBc66Trx.coap.GKPost.data= (char *)pucBuffer;
						eBc66Trx.coap.GKPost.imei= config.nbiot.imei;
						eBc66Trx.coap.GKPost.packetType= 0x32;//config.nbiot.gkcoap.packetType;
						eBc66Trx.coap.GKPost.rxLength= 0;
						eBc66Trx.coap.GKPost.rxData= (char *)pucBuffer;/*we can use same buffer as tx, as the txdata will be copied to bc66link own buffer*/

						if(SUCCESS== BC66LINK_Enqueue(&eBc66Trx))
						{
							ucSendStatus= 0xFF;/*pending*/
							ucResponseStatus= 0xFF;/*pending*/
							pLwObj->rte.swMgt->swUpdate.state= CHECK_INFO_SwDownloadState;
						}
					}
					break;
				case CHECK_INFO_SwDownloadState:
					{
						if((0== ucSendStatus)&& (0== ucResponseStatus))
						{
							pLwObj->rte.swMgt->swUpdate.retryCount= 0;
							char _version[35];
							uint16_t _size= strlen((char *)(eBc66Trx.coap.GKPost.rxData));
							memcpy(_version, (char *)(config.system.fwVersion), strlen((char *)(config.system.fwVersion)));
							_version[strlen((char *)(config.system.fwVersion))]= '\0';
							memcpy(pLwObj->rte.swMgt->swUpdate.version, eBc66Trx.coap.GKPost.rxData, _size);
							memcpy(&pLwObj->rte.swMgt->swUpdate.totalPacket, eBc66Trx.coap.GKPost.rxData+ _size+ 1, 4);
							memcpy(&pLwObj->rte.swMgt->swUpdate.packetSize, eBc66Trx.coap.GKPost.rxData+ _size+ 1+ 4, 4);

							if(0!= strcmp(_version, pLwObj->rte.swMgt->swUpdate.version))
							{
								DBG_Print("FW version: %s\r\n", _version);
								DBG_Print("GKCOAP Fota version: %s\r\n", pLwObj->rte.swMgt->swUpdate.version);
								pLwObj->resource[PKG_NAME_SwMgtResource].value.string= config.system.name;
								pLwObj->resource[PKG_NAME_SwMgtResource].valueLen= strlen(config.system.name);
								PRACT_NotifyResource(pLwObj, PKG_NAME_SwMgtResource, false);
								pLwObj->resource[PKG_VERSION_SwMgtResource].value.string= pLwObj->rte.swMgt->swUpdate.version;
								pLwObj->resource[PKG_VERSION_SwMgtResource].valueLen= strlen(pLwObj->rte.swMgt->swUpdate.version);
								PRACT_NotifyResource(pLwObj, PKG_VERSION_SwMgtResource, false);
								pLwObj->rte.swMgt->swUpdate.state= ERASE_PARTITION_SwDownloadState;

								pLwObj->resource[UPDATE_STATE_SwMgtResource].value.integer= DOWNLOAD_STARTED_SwMgtUpdateState;
								PRACT_NotifyResource(pLwObj, UPDATE_STATE_SwMgtResource, false);
								pLwObj->resource[UPDATE_RESULT_SwMgtResource].value.integer= DOWNLOADING_SwMgtUpdateResult;
								PRACT_NotifyResource(pLwObj, UPDATE_RESULT_SwMgtResource, false);
								pLwObj->resource[ACTIVATION_STATE_SwMgtResource].value.integer=	0;/*0: disabled*/
								PRACT_NotifyResource(pLwObj, ACTIVATION_STATE_SwMgtResource, false);
							}
							else
							{
								pLwObj->rte.swMgt->swUpdate.state= IDLE_SwDownloadState;/*no update required*/
								pLwObj->resource[UPDATE_STATE_SwMgtResource].value.integer=	INITIAL_SwMgtUpdateState;
								PRACT_NotifyResource(pLwObj, UPDATE_STATE_SwMgtResource, false);
								pLwObj->resource[UPDATE_RESULT_SwMgtResource].value.integer= SUCCESSSFULLY_INSTALLED_SwMgtUpdateResult;
								PRACT_NotifyResource(pLwObj, UPDATE_RESULT_SwMgtResource, false);
								pLwObj->resource[ACTIVATION_STATE_SwMgtResource].value.integer=	1;/*1: enabled*/
								PRACT_NotifyResource(pLwObj, ACTIVATION_STATE_SwMgtResource, false);
							}
						}
						else if((1== ucSendStatus)|| (1== ucResponseStatus))
						{
							DBG_Print("swMGT get info failed!");
							pLwObj->rte.swMgt->swUpdate.state= SET_BACKOFF_SwDownloadState;
						}
					}
					break;
				case ERASE_PARTITION_SwDownloadState:
					{
						TLV_t _tlv;
						uint8_t _v[1];
						uint8_t _rv[1];
						_tlv.Tg= SYS_TLVTag;
						_tlv.t= ERASE_PARTITION_SysTLVTag;
						_tlv.v= _v;
						_tlv.rv= _rv;
						_v[0]= (uint8_t)((config.flash.partition== CFG_PARTITION_1)? CFG_PARTITION_2: CFG_PARTITION_1);
						SYS_TLVRequest(&_tlv);
						if(SUCCESS== _tlv.rv[0])
						{
							pLwObj->rte.swMgt->swUpdate.state= pLwObj->rte.swMgt->swUpdate.prevState= GET_PACKET_SwDownloadState;
							pLwObj->rte.swMgt->swUpdate.currentPacket= 0;
						}
						else
						{
							pLwObj->rte.swMgt->swUpdate.state= FAILED_SwDownloadState;
							pLwObj->rte.swMgt->swUpdate.status= (uint8_t)NOT_ENOUGH_STORAGE_SwMgtUpdateResult;
						}
					}
					break;
				case GET_PACKET_SwDownloadState:
					{
						DBG_Print("Get_Packet_FotaState.\r\n");
						if(pLwObj->rte.swMgt->swUpdate.currentPacket< pLwObj->rte.swMgt->swUpdate.totalPacket)
						{
							uint16_t _len= SWMGT_PopulateSwUpdatePacket(1, pLwObj->rte.swMgt->swUpdate.currentPacket, pLwObj->rte.swMgt->swUpdate.version, (uint8_t *)pucBuffer);
							eBc66Trx.coapType= GK_POST_Bc66LinkCoap;
							eBc66Trx.coap.GKPost.uri= cURI;
							eBc66Trx.coap.GKPost.ipAddr= cIPAddr;
							eBc66Trx.coap.GKPost.port= wPort;
							eBc66Trx.coap.GKPost.length= _len;
							eBc66Trx.coap.GKPost.data= (char *)pucBuffer;
							eBc66Trx.coap.GKPost.imei= config.nbiot.imei;
							eBc66Trx.coap.GKPost.packetType= 0x32;//config.nbiot.gkcoap.packetType;
							eBc66Trx.coap.GKPost.rxLength= 0;
							eBc66Trx.coap.GKPost.rxData= (char *)pucBuffer+ 6;/*We can use same buffer as tx, as the txdata will be copied to bc66link own buffer.
							We shift the buffer by 6 since we also want to use the buffer for SysRequest which requires header*/

							if(SUCCESS== BC66LINK_Enqueue(&eBc66Trx))
							{
								ucSendStatus= 0xFF;/*pending*/
								ucResponseStatus= 0xFF;/*pending*/
								pLwObj->rte.swMgt->swUpdate.state= STORE_PACKET_SwDownloadState;
							}
						}
						else
						{
							pLwObj->rte.swMgt->swUpdate.state= DOWNLOADED_SwDownloadState;
						}
					}
					break;
				case STORE_PACKET_SwDownloadState:
					if((0== ucSendStatus)&& (0== ucResponseStatus))
					{
						pLwObj->rte.swMgt->swUpdate.retryCount= 0;

						uint32_t _offset= pLwObj->rte.swMgt->swUpdate.currentPacket* pLwObj->rte.swMgt->swUpdate.packetSize;
						uint16_t _length= (uint16_t)pLwObj->rte.swMgt->swUpdate.packetSize;
						/*Note: We already shift 6 places from Get Packet*/
						memcpy(pucBuffer, &_offset, 4);
						memcpy(pucBuffer+ 4, &_length, 2);

						TLV_t _tlv;
						uint8_t _rv[1];
						_tlv.Tg= SYS_TLVTag;
						_tlv.t= WRITE_FLASH_SysTLVTag;
						_tlv.v= pucBuffer;
						_tlv.rv= _rv;
						SYS_TLVRequest(&_tlv);
						if(SUCCESS== _tlv.rv[0])
						{
							pLwObj->rte.swMgt->swUpdate.flashChecksum= UTILI_GetChecksum(pLwObj->rte.swMgt->swUpdate.flashChecksum, pucBuffer+ 6, pLwObj->rte.swMgt->swUpdate.packetSize);
							pLwObj->rte.swMgt->swUpdate.flashWriteCount++;
							pLwObj->rte.swMgt->swUpdate.flashWrittenBytes+= pLwObj->rte.swMgt->swUpdate.packetSize;

							pLwObj->rte.swMgt->swUpdate.state= pLwObj->rte.swMgt->swUpdate.prevState= GET_PACKET_SwDownloadState;
							pLwObj->rte.swMgt->swUpdate.currentPacket++;
						}
						else
						{
							pLwObj->rte.swMgt->swUpdate.state= FAILED_SwDownloadState;
							pLwObj->rte.swMgt->swUpdate.status= (uint8_t)INTEGRITY_FAILURE_SwMgtUpdateResult;
						}
					}
					else if((1== ucSendStatus)|| (1== ucResponseStatus))
					{
						DBG_Print("STORE_PACKET failed!");
						pLwObj->rte.swMgt->swUpdate.state= SET_BACKOFF_SwDownloadState;
					}
					break;
				case SET_BACKOFF_SwDownloadState:
					if(pLwObj->rte.swMgt->swUpdate.retryCount< 3)
					{
						pLwObj->rte.swMgt->swUpdate.retryCount++;
						tTimestamp= SYS_GetTimestamp_s()+ UTILI_GetRandom(config.nbiot.gkcoap.retryBackoffMin_s, config.nbiot.gkcoap.retryBackoffMax_s);
						pLwObj->rte.swMgt->swUpdate.state= BACKOFF_SwDownloadState;
						DBG_Print("Backoff.\r\n");
					}
					else
					{
						pLwObj->rte.swMgt->swUpdate.state= SUSPEND_SwDownloadState;
						tTimestamp= SYS_GetTimestamp_s()+ (2*3600);
						DBG_Print("Suspend.\r\n");
					}
					break;
				case BACKOFF_SwDownloadState:
					if(SYS_GetTimestamp_s()>= tTimestamp)
					{
						pLwObj->rte.swMgt->swUpdate.state= pLwObj->rte.swMgt->swUpdate.prevState;
						_awakeTime= _currTime;
					}
					else
					{
						_awakeTime= UTILI_GetSmallerTime(_awakeTime, tTimestamp);
					}
					break;
				case SUSPEND_SwDownloadState:
					if(SYS_GetTimestamp_s()>= tTimestamp)
					{
						pLwObj->rte.swMgt->swUpdate.state= pLwObj->rte.swMgt->swUpdate.prevState;
						_awakeTime= _currTime;
					}
					else
					{
						_awakeTime= UTILI_GetSmallerTime(_awakeTime, tTimestamp);
					}
					//pLwObj->rte.swMgt->swUpdate.state= FAILED_SwDownloadState;
					//pLwObj->rte.swMgt->swUpdate.status= (uint8_t)CONNECTION_LOST_SwMgtUpdateResult;
					break;
				case DOWNLOADED_SwDownloadState:
					pLwObj->resource[UPDATE_STATE_SwMgtResource].value.integer= DOWNLOADED_SwMgtUpdateState;
					PRACT_NotifyResource(pLwObj, UPDATE_STATE_SwMgtResource, false);
					break;
				case FAILED_SwDownloadState:
					pLwObj->resource[UPDATE_STATE_SwMgtResource].value.integer=	INITIAL_SwMgtUpdateState;
					PRACT_NotifyResource(pLwObj, UPDATE_STATE_SwMgtResource, false);
					pLwObj->resource[UPDATE_RESULT_SwMgtResource].value.integer= pLwObj->rte.swMgt->swUpdate.status;
					PRACT_NotifyResource(pLwObj, UPDATE_RESULT_SwMgtResource, false);
					break;
				default:
					break;
			}
			break;
		case DOWNLOADED_SwMgtUpdateState:
			pLwObj->resource[UPDATE_STATE_SwMgtResource].value.integer=	DELIVERED_SwMgtUpdateState;
			PRACT_NotifyResource(pLwObj, UPDATE_STATE_SwMgtResource, false);
			break;
		case DELIVERED_SwMgtUpdateState:
			/*wait for install execution*/
			break;
		case INSTALLED_SwMgtUpdateState:
			/*wait for activate / de-activation execution*/
			break;
	}

	return _awakeTime;
}
