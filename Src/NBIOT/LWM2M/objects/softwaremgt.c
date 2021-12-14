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

__IO static BC66LINK_Transaction_t eBc66Trx= {
		.type= BC66LINK_TRANSACTION_TYPE_COAP,
		.timeout= 60000,
		.TransactionCompletedCb= NULL,
};
__IO static uint8_t pucBuffer[1024];
char cFwVersion[35];
uint32_t ulPacketLen;
char cIPAddr[255];
uint16_t wPort;
char cURI[255];
static bool bCoapCreateDone= false;
static uint8_t ucCoapCreateRetry= 0;
uint8_t ucConfigOptionStatus;/*0= success, 1= failed, 0xFF= pending*/
uint8_t ucSendStatus;/*0= success, 1= failed, 0xFF= pending*/
uint8_t ucResponseStatus;/*0= success, 1= failed, 0xFF= pending*/

void SWMGT_Link_HardReset(void)
{
	BC66LINK_Reset();
}

void SWMGT_Response(void *_param)
{
	BC66LINK_COAP_Response_t *_response= (BC66LINK_COAP_Response_t *)_param;

	ucResponseStatus= 0;
}

void SWMGT_Request(void *_param)
{
	BC66LINK_COAP_Request_t *_request= (BC66LINK_COAP_Request_t *)_param;
}

void SWMGT_Recovery(void *_param)
{
	BC66LINK_COAP_Recovery_t *_recovery= (BC66LINK_COAP_Recovery_t *)_param;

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

		case 1:/*get data*/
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

void SWMGT_Init(LWOBJ_Obj_t *pLwObj)
{
	BC66LINK_Init();
	BC66LINK_COAP_SetResponseCallback(SWMGT_Response);
	BC66LINK_COAP_SetRequestCallback(SWMGT_Request);
	BC66LINK_COAP_SetRecoveryCallback(SWMGT_Recovery);/*this is important, we may need to re-create COAP after deep sleep*/

	/*read only*/
	pLwObj->resource[PKG_NAME_SwMgtResource].value.string= config.system.name;
	pLwObj->resource[PKG_NAME_SwMgtResource].valueLen= strlen(config.system.name);
	pLwObj->resource[PKG_VERSION_SwMgtResource].value.string= config.system.fwVersion;
	pLwObj->resource[PKG_VERSION_SwMgtResource].valueLen= strlen(config.system.fwVersion);
	pLwObj->resource[UPDATE_STATE_SwMgtResource].value.integer= INITIAL_SwMgtUpdateState;
	pLwObj->resource[UPDATE_RESULT_SwMgtResource].value.integer= INITIAL_SwMgtUpdateResult;
	pLwObj->resource[ACTIVATION_STATE_SwMgtResource].value.integer= ENABLED_SwMgtInstance;/*this firmware is the software, thus this would forever be enabled.*/

	/*write*/
	pLwObj->resource[PACKAGE_URI_SwMgtResource].value.string= pLwObj->placeHolder.swMgt.uri;
	pLwObj->resource[PACKAGE_URI_SwMgtResource].valueMaxLen= SWMGT_CFG_URI_MAX_LEN;

	SWMGT_RefreshResources(pLwObj);
}

time_t SWMGT_Task(LWOBJ_Obj_t *pLwObj, time_t _currTime, uint64_t _currMask)
{
	time_t _sleepTime= OBJUTIL_CFG_MAX_SLEEP_TIME_S;

	if(true== pLwObj->written)
	{
		pLwObj->written= false;
		SWMGT_RefreshResources(pLwObj);
	}

	if(Idle_SwUpdateState!= pLwObj->rte.swMgt.swUpdate.state)
	{
		if((true== eBc66Trx.transactionInQueue)|| (true== eBc66Trx.transactionInProgress))
		{
			return OBJUTIL_CFG_MIN_SLEEP_TIME_S;
		}

		if(true== eBc66Trx.transactionCompleted)
		{
			eBc66Trx.transactionCompleted= false;
			switch(eBc66Trx.coapType)
			{
				case BC66LINK_COAP_CREATE:
					if(BC66LINK_TRANSACTION_STATUS_SUCCESS== eBc66Trx.status)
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

				case BC66LINK_COAP_CONFIG_OPTION:
					ucConfigOptionStatus= (BC66LINK_TRANSACTION_STATUS_SUCCESS== eBc66Trx.status)? 0: 1;
					break;

				case BC66LINK_COAP_SEND:
					ucSendStatus= (BC66LINK_TRANSACTION_STATUS_SUCCESS== eBc66Trx.status)? 0: 1;
					break;

				case BC66LINK_COAP_GK_POST:
					ucSendStatus= (BC66LINK_TRANSACTION_STATUS_SUCCESS== eBc66Trx.status)? 0: 1;
					break;

				default:
					break;

			}
		}
	}

	switch(pLwObj->resource[UPDATE_STATE_SwMgtResource].value.integer)
	{
		case INITIAL_SwMgtUpdateState:
			if(0!= strlen(pLwObj->resource[PACKAGE_URI_SwMgtResource].value.string))
			{
				char* serverURI= pLwObj->resource[PACKAGE_URI_SwMgtResource].value.string;
				if(NULL!= strstr(serverURI, "coap://"))
				{
					char *_token= strtok(serverURI+ strlen("coap://"), ":");
					memcpy(cIPAddr, _token, strlen(_token));
					wPort= atoi(strtok(NULL, "/"));
					_token= strtok(NULL, "\0");
					cURI[0]= '/';
					memcpy(cURI+ 1, _token, strlen(_token));

					pLwObj->resource[UPDATE_STATE_SwMgtResource].value.integer= DOWNLOAD_STARTED_SwMgtUpdateState;
					pLwObj->resource[UPDATE_RESULT_SwMgtResource].value.integer= DOWNLOADING_SwMgtUpdateResult;
					_sleepTime= OBJUTIL_CFG_MIN_SLEEP_TIME_S;
					DBG_Print("SwMgt download started. \r\n");
				}
				pLwObj->resource[PACKAGE_URI_SwMgtResource].value.string[0]= '\0';
			}
			break;
		case DOWNLOAD_STARTED_SwMgtUpdateState:
			switch(pLwObj->rte.swMgt.swUpdate.state)
			{
				case Idle_SwUpdateState:
					pLwObj->rte.swMgt.swUpdate.isRequested= false;
					pLwObj->rte.swMgt.swUpdate.isCompleted= false;
					pLwObj->rte.swMgt.swUpdate.retryCount= 0;
					pLwObj->rte.swMgt.swUpdate.isOnGoing= false;
					pLwObj->rte.swMgt.swUpdate.currentPacket= 0;
					pLwObj->rte.swMgt.swUpdate.flashWrittenBytes= 0x00;
					pLwObj->rte.swMgt.swUpdate.flashChecksum= 0x0000;

					if(false== bCoapCreateDone)
					{
						eBc66Trx.coapType= BC66LINK_COAP_CREATE;
						eBc66Trx.coap.Create.port= config.nbiot.gkcoap.localPort;
						eBc66Trx.coap.Create.mode= config.nbiot.gkcoap.mode;
						eBc66Trx.coap.Create.pskId= config.nbiot.gkcoap.pskId;
						eBc66Trx.coap.Create.psk= config.nbiot.gkcoap.psk;

						if(SUCCESS== BC66LINK_Enqueue(&eBc66Trx))
						{
							ucSendStatus= 0xFF;/*pending*/
							ucResponseStatus= 0xFF;/*pending*/
							pLwObj->rte.swMgt.swUpdate.state= GET_INFO_SwUpdateState;
						}
					}
					_sleepTime= OBJUTIL_CFG_MIN_SLEEP_TIME_S;
					break;
				case GET_INFO_SwUpdateState:
					{
						uint16_t _len= SWMGT_PopulateSwUpdatePacket(0, 0, NULL, (uint8_t *)pucBuffer);
						eBc66Trx.coapType= BC66LINK_COAP_GK_POST;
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
							pLwObj->rte.swMgt.swUpdate.state= CHECK_INFO_SwUpdateState;
						}
						_sleepTime= OBJUTIL_CFG_MIN_SLEEP_TIME_S;
					}
					break;
				case CHECK_INFO_SwUpdateState:
					{
						if((0== ucSendStatus)&& (0== ucResponseStatus))
						{
							ucCoapCreateRetry= 0;
							char _version[35];
							uint16_t _size= strlen((char *)(eBc66Trx.coap.GKPost.rxData));
							memcpy(_version, (char *)(config.system.fwVersion), strlen((char *)(config.system.fwVersion)));
							memcpy(cFwVersion, eBc66Trx.coap.GKPost.rxData, _size);
							memcpy(ulPacketLen, eBc66Trx.coap.GKPost.rxData+ _size+ 1, 4);

							if(0!= strcmp(_version, cFwVersion))
							{
								DBG_Print("GKCOAP Fota version:%s.\r\n", cFwVersion);
								pLwObj->rte.swMgt.swUpdate.state= FLASH_INIT_SwUpdateState;
							}
							else
							{
								pLwObj->rte.swMgt.swUpdate.state= COMPLETE_SwUpdateState;/*no update required*/
							}
						}
						else if((1== ucSendStatus)|| (1== ucResponseStatus))
						{
							DBG_Print("swMGT failed!");
							if(3> ucCoapCreateRetry)
							{
								pLwObj->rte.swMgt.swUpdate.state= GET_INFO_SwUpdateState;
								ucCoapCreateRetry++;
								_sleepTime= OBJUTIL_CFG_MIN_SLEEP_TIME_S;
							}
							else
							{
								pLwObj->rte.swMgt.swUpdate.state= FAILED_SwUpdateState;
							}
						}
					}
					break;
				case FLASH_INIT_SwUpdateState:
					break;
				case FLASH_INIT_CHECK_SwUpdateState:
					break;
				case GET_PACKET_SwUpdateState:
					break;
				case PROCESS_PACKET_SwUpdateState:
					break;
				case FLASH_WRITE_SwUpdateState:
					break;
				case FLASH_WRITE_CHECK_SwUpdateState:
					break;
				case UPDATE_SwUpdateState:
					break;
				case BACKOFF_SwUpdateState:
					break;
				case FAILED_SwUpdateState:
					break;
				case COMPLETE_SwUpdateState:
					break;
				default:
					break;
			}
			break;
		case DOWNLOADED_SwMgtUpdateState:
			break;
		case DELIVERED_SwMgtUpdateState:
			break;
		case INSTALLED_SwMgtUpdateState:
			break;
	}

	return _sleepTime;
}
