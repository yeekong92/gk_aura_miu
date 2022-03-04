/*
 * nbiotcoap.c
 *
 *  Created on: 14 Feb 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#include "common.h"
#include "gkcoap.h"
#include "gkcoappacket.h"
#include "bc66link.h"
#include "logger.h"
#include "printf.h"
#include "sensor.h"
#include "msg.h"

static GKCOAP_t *pConfig;
__IO static BC66LINK_Transaction_t eBc66Trx= {
		.type= BC66LINK_TRANSACTION_TYPE_COAP,
		.timeout_ms= 20000,
		.TransactionCompletedCb= NULL,
};
__IO static LOGGER_Transaction_t eLoggerTrx;
__IO static uint8_t pucBuffer[GKCOAP_CFG_BUFFER_SIZE];
__IO static uint8_t pucLogBuffer[GKCOAP_CFG_LOG_BUFFER_SIZE];
__IO static uint8_t pucMsgBuf[GKCOPA_CFG_MSG_BUFFER_SIZE];
__IO static GKCOAP_COAP_Request_t eRequest;

static bool bCoapCreateDone= false;
static uint8_t ucCoapCreateRetry= 0;
static char *cPskId= "";
static char *cPsk= "";

typedef struct
{
	uint8_t configOptionStatus;
	uint8_t sendStatus;/*0= success, 1= failed, 0xFF= pending*/
	uint8_t responseStatus;/*0= success, 1= failed, 0xFF= pending*/

	struct
	{
		GKCOAP_REG_STATE_t state;
		bool isRequested;
		bool isCompleted;
		uint8_t retryCount;
	}reg;

	struct
	{
		GKCOAP_REPORT_STATE_t state;
		bool isRequested;
		bool isCompleted;
		uint8_t retryCount;
		uint32_t noOfLogsToReport;
		uint32_t noOfLogsReported;
	}report;

	struct
	{
		GKCOAP_FotaState_t state;
		GKCOAP_FotaState_t prevState;
		bool isRequested;
		bool isCompleted;
		bool isOnGoing;
		uint8_t retryCount;
		uint16_t currentPacket;
		uint16_t totalPacket;
		uint16_t flashWriteTotal;
		uint16_t flashWriteCount;
		uint32_t flashWrittenBytes;
		uint16_t flashChecksum;
		char version[16];
	}fota;

	struct
	{
		GKCOAP_FotaState_t state;
		GKCOAP_FotaState_t prevState;
		bool isRequested;
		bool isCompleted;
		bool isOnGoing;
		uint8_t retryCount;
		uint16_t currentPacket;
		uint16_t totalPacket;
		uint16_t flashWriteTotal;
		uint16_t flashWriteCount;
		uint32_t flashWrittenBytes;
		uint16_t flashChecksum;
		char version[16];
	}swmgt;

}GKCOAP_Rte_t;

GKCOAP_Rte_t eGKCoap= {
		.reg.state= GKCOAP_REG_STATE_IDLE,
		.reg.isRequested= true,
		.reg.isCompleted= false,
		.reg.retryCount= 0,

		.report.state= GKCOAP_REPORT_STATE_IDLE,
		.report.isRequested= false,
		.report.isCompleted= false,
		.report.retryCount= 0,
		.report.noOfLogsToReport= 0,
		.report.noOfLogsReported= 0,

		.fota.state= Idle_FotaState,
		.fota.isRequested= false,
		.fota.isCompleted= false,
		.fota.retryCount= 0,
};

static void GKCOAP_SetTimeout_s(uint32_t _seconds)
{
	if(0!= _seconds)
	{
		SYS_Sleep(NBIOT_GKCOAP_TaskId, _seconds);
	}
}

static bool GKCOAP_IsTimeout(void)
{
	return (true== SYS_IsAwake(NBIOT_GKCOAP_TaskId));
}

static void GKCOAP_Report_SetTimeout_s(uint32_t _seconds)
{
	DBG_Print("GKCOAP_Report_SetTimeout: %d sec\r\n", _seconds);
	if(0!= _seconds)
	{
		SYS_Sleep(NBIOT_GKCOAP_REPORT_TaskId, _seconds* 1000);
	}
}

static bool GKCOAP_Report_IsTimeout(void)
{
	return (true== SYS_IsAwake(NBIOT_GKCOAP_REPORT_TaskId));
}

void GKCOAP_Link_HardReset(void)
{
	BC66LINK_ResetModem();
}

void GKCOAP_Response(void *_param)
{
	BC66LINK_COAP_Response_t *_response= (BC66LINK_COAP_Response_t *)_param;

	eGKCoap.responseStatus= 0;
}

void GKCOAP_Request(void *_param)
{
	BC66LINK_COAP_Request_t *_request= (BC66LINK_COAP_Request_t *)_param;
}

void GKCOAP_Recovery(void *_param)
{
	BC66LINK_COAP_Recovery_t *_recovery= (BC66LINK_COAP_Recovery_t *)_param;

	DBG_Print("GKCOAP Recovery.\r\n");

	if(1== _recovery->state)/*fail, need to re-create using AT+QCOAPCREATE after failure*/
	{
		bCoapCreateDone= false;
		DBG_Print("GKCOAP Recovery triggered.\r\n");
	}
}

void GKCOAP_Register_Request(void)
{
	eGKCoap.reg.isRequested= true;
}

bool GKCOAP_Register_Completed(void)
{
	return eGKCoap.reg.isCompleted;
}

void GKCOAP_Register_App(void)
{
	switch(eGKCoap.reg.state)
	{
		case GKCOAP_REG_STATE_IDLE:
			if(true== eGKCoap.reg.isRequested)
			{
				eGKCoap.reg.isRequested= false;
				eGKCoap.reg.isCompleted= false;
				eGKCoap.reg.retryCount= 0;
				eGKCoap.reg.state= GKCOAP_REG_STATE_SEND_PACKET;
			}
			break;

		case GKCOAP_REG_STATE_SEND_PACKET:
			{
				uint16_t _len= GKCOAPPKT_PopulateRegisterPacket((uint8_t *)pucBuffer);
				eBc66Trx.coapType= BC66LINK_COAP_GK_POST;
				eBc66Trx.coap.GKPost.uri= pConfig->serverURI;
				eBc66Trx.coap.GKPost.ipAddr= pConfig->server1IP;
				eBc66Trx.coap.GKPost.port= pConfig->server1Port;
				eBc66Trx.coap.GKPost.length= _len;
				eBc66Trx.coap.GKPost.data= (char *)pucBuffer;
				eBc66Trx.coap.GKPost.imei= config.nbiot.imei;
				eBc66Trx.coap.GKPost.packetType= pConfig->packetType;
				eBc66Trx.coap.GKPost.rxLength= 0;
				eBc66Trx.coap.GKPost.rxData= (char *)pucBuffer;/*we can use same buffer as tx, as the txdata will be copied to bc66link own buffer*/

				if(SUCCESS== BC66LINK_Enqueue(&eBc66Trx))
				{
					eGKCoap.sendStatus= 0xFF;/*pending*/
					eGKCoap.responseStatus= 0xFF;/*pending*/
					eGKCoap.reg.state= GKCOAP_REG_STATE_CHECK_SEND_PACKET;
				}
			}
			break;

		case GKCOAP_REG_STATE_CHECK_SEND_PACKET:
			if((0== eGKCoap.sendStatus)&& (0== eGKCoap.responseStatus))
			{
				if(SUCCESS== GKCOAPPKT_ProcessDownlinkPacket(eBc66Trx.coap.GKPost.rxData, eBc66Trx.coap.GKPost.rxLength))
				{
					eGKCoap.reg.state= GKCOAP_REG_STATE_COMPLETE;
				}
				else
				{
					eGKCoap.reg.state= GKCOAP_REG_STATE_SET_BACKOFF;
				}
			}
			else if((1== eGKCoap.sendStatus)|| (1== eGKCoap.responseStatus))
			{
				eGKCoap.reg.state= GKCOAP_REG_STATE_SET_BACKOFF;
			}
			break;

		case GKCOAP_REG_STATE_SET_BACKOFF:
			if(eGKCoap.reg.retryCount< pConfig->retryMax)
			{
				eGKCoap.reg.retryCount++;
				DBG_Print("GKCOAP Register Backoff(%d/ %d).\r\n", eGKCoap.reg.retryCount, pConfig->retryMax);
				GKCOAP_SetTimeout_s(UTILI_GetRandom(pConfig->retryBackoffMin_s, pConfig->retryBackoffMax_s));
				eGKCoap.reg.state= GKCOAP_REG_STATE_BACKOFF;
			}
			else
			{
				/*failed*/
				eGKCoap.reg.state= GKCOAP_REG_STATE_FAILED;
			}
			break;

		case GKCOAP_REG_STATE_BACKOFF:
			if(true== GKCOAP_IsTimeout())
			{
				eGKCoap.reg.state= GKCOAP_REG_STATE_SEND_PACKET;/*retry*/
			}
			break;

		case GKCOAP_REG_STATE_FAILED:
			DBG_Print("GKCOAP Register Failed.\r\n");
			eGKCoap.reg.state= GKCOAP_REG_STATE_IDLE;
			break;

		case GKCOAP_REG_STATE_COMPLETE:
			DBG_Print("GKCOAP Register Completed.\r\n");
			eGKCoap.reg.isCompleted= true;
			GKCOAP_Report_Request();
			eGKCoap.reg.state= GKCOAP_REG_STATE_IDLE;
			break;

		default:
			break;
	}
}

void GKCOAP_Report_Request(void)
{
	eGKCoap.report.isRequested= true;
}

void GKCOAP_Report_Completed(void)
{
	eGKCoap.report.isCompleted= true;
}

void GKCOAP_Report_App(void)
{
	switch(eGKCoap.report.state)
	{
		case GKCOAP_REPORT_STATE_IDLE:
			if(true== eGKCoap.report.isRequested)
			{
				eGKCoap.report.isRequested= false;
				eGKCoap.report.isCompleted= false;
				eGKCoap.report.retryCount= 0;
				eGKCoap.report.state= GKCOAP_REPORT_CHECK_LOG;
			}
			break;

		case GKCOAP_REPORT_CHECK_LOG:
			if(LOGGER_DeviceLog_GetLogCount()> eGKCoap.report.noOfLogsReported)
			{
				DBG_Print("GKCOAP availLogs:%d, reportedLogs:%d.\r\n",LOGGER_DeviceLog_GetLogCount(), eGKCoap.report.noOfLogsReported);
				eGKCoap.report.state= GKCOAP_REPORT_FETCH_LOG;
			}
			else
			{
				eGKCoap.report.state= GKCOAP_REPORT_STATE_IDLE;
			}
			break;

		case GKCOAP_REPORT_FETCH_LOG:
			{
				__IO LOGGER_Transaction_t _trx;
				uint32_t _availableLogs= LOGGER_DeviceLog_GetLogCount()- eGKCoap.report.noOfLogsReported;

				eGKCoap.report.noOfLogsToReport= (_availableLogs<= GKCOAP_CFG_LOG_COUNT_MAX)? _availableLogs: GKCOAP_CFG_LOG_COUNT_MAX;

				_trx.logIndex= eGKCoap.report.noOfLogsReported;
				_trx.logCount= eGKCoap.report.noOfLogsToReport;
				_trx.transactionType= TRANSACTION_TYPE_DEVICELOG_READ;
				_trx.logBuffer= pucLogBuffer;
				_trx.TransactionCompletedCb= NULL;
				LOGGER_Enqueue(&_trx);
				while(false== _trx.transactionCompleted)
				{
					LOGGER_Task();/*sue me for doing this here :p*/
				}
				/*we can use same in and out buffer because out is smaller than in.*/
				GKCOAPUTIL_DeviceToGKCoapLogs(pucLogBuffer, pucLogBuffer, eGKCoap.report.noOfLogsToReport);
			}
			eGKCoap.report.state= GKCOAP_REPORT_STATE_SEND_PACKET;//GKCOAP_REPORT_STATE_CONFIG_URI;
			break;

		case GKCOAP_REPORT_STATE_SEND_PACKET:
			{
				//uint16_t _len= GKCOAPPKT_PopulateReportingPacketSample((uint8_t *)pucBuffer);
				/*
				 * GKCOAPPKT_BuildReportingPacket will change eGKCoap.report.noOfLogsToReport.
				 * The func will cut the log array when the status field different from previous's.*/
				uint16_t _len= GKCOAPPKT_BuildReportingPacket(pConfig->packetType, sBC66Link.status.rssi, &eGKCoap.report.noOfLogsToReport, pucLogBuffer, pucBuffer);
				eBc66Trx.coapType= BC66LINK_COAP_GK_POST;
				eBc66Trx.coap.GKPost.uri= pConfig->serverURI;
				eBc66Trx.coap.GKPost.ipAddr= pConfig->server1IP;
				eBc66Trx.coap.GKPost.port= pConfig->server1Port;
				eBc66Trx.coap.GKPost.length= _len;
				eBc66Trx.coap.GKPost.data= (char *)pucBuffer;
				eBc66Trx.coap.GKPost.imei= config.nbiot.imei;
				eBc66Trx.coap.GKPost.packetType= pConfig->packetType;
				eBc66Trx.coap.GKPost.rxLength= 0;
				eBc66Trx.coap.GKPost.rxData= (char *)pucBuffer;/*we can use same buffer as tx, as the txdata will be copied to bc66link own buffer*/

				if(SUCCESS== BC66LINK_Enqueue(&eBc66Trx))
				{
					eGKCoap.sendStatus= 0xFF;/*pending*/
					eGKCoap.responseStatus= 0xFF;/*pending*/
					eGKCoap.report.state= GKCOAP_REPORT_STATE_CHECK_SEND_PACKET;
				}
			}
			break;

		case GKCOAP_REPORT_STATE_CHECK_SEND_PACKET:
			if((0== eGKCoap.sendStatus)&& (0== eGKCoap.responseStatus))
			{
				if(SUCCESS== GKCOAPPKT_ProcessDownlinkPacket(eBc66Trx.coap.GKPost.rxData, eBc66Trx.coap.GKPost.rxLength))
				{
					eGKCoap.report.state= GKCOAP_REPORT_STATE_COMPLETE;
				}
				else
				{
					eGKCoap.report.state= GKCOAP_REPORT_STATE_SET_BACKOFF;
				}
			}
			else if((1== eGKCoap.sendStatus)|| (1== eGKCoap.responseStatus))
			{
				eGKCoap.report.state= GKCOAP_REPORT_STATE_SET_BACKOFF;
			}
			break;

		case GKCOAP_REPORT_STATE_SET_BACKOFF:
			if(eGKCoap.report.retryCount< pConfig->retryMax)
			{
				eGKCoap.report.retryCount++;
				DBG_Print("GKCOAP Reporting Backoff(%d/ %d).\r\n", eGKCoap.report.retryCount, pConfig->retryMax);
				GKCOAP_SetTimeout_s(UTILI_GetRandom(pConfig->retryBackoffMin_s, pConfig->retryBackoffMax_s));
				eGKCoap.report.state= GKCOAP_REPORT_STATE_BACKOFF;
			}
			else
			{
				/*failed*/
				eGKCoap.report.state= GKCOAP_REPORT_STATE_FAILED;
			}
			break;

		case GKCOAP_REPORT_STATE_BACKOFF:
			if(true== GKCOAP_IsTimeout())
			{
				eGKCoap.report.state= GKCOAP_REPORT_STATE_SEND_PACKET;/*retry*/
			}
			break;

		case GKCOAP_REPORT_STATE_FAILED:
			DBG_Print("GKCOAP Reporting Failed.\r\n");
			eGKCoap.report.state= GKCOAP_REPORT_STATE_IDLE;
			break;

		case GKCOAP_REPORT_STATE_COMPLETE:
			DBG_Print("GKCOAP Reporting Completed.\r\n");
			eGKCoap.report.isCompleted= true;
			eGKCoap.report.state= GKCOAP_REPORT_CHECK_LOG;/*check if we have new logs*/
			eGKCoap.report.noOfLogsReported+= eGKCoap.report.noOfLogsToReport;
			break;

		default:
			break;
	}
}

void GKCOAP_Fota_Request(void)
{
	eGKCoap.fota.isRequested= true;
}

void GKCOAP_Fota_Completed(void)
{
	eGKCoap.fota.isCompleted= true;
}

void GKCOAP_Fota_App(void)
{
	switch(eGKCoap.fota.state)
	{
		case Idle_FotaState:
			if(true== eGKCoap.fota.isRequested)
			{
				eGKCoap.fota.isRequested= false;
				eGKCoap.fota.isCompleted= false;
				eGKCoap.fota.retryCount= 0;
				eGKCoap.fota.isOnGoing= false;
				eGKCoap.fota.currentPacket= 0;
				eGKCoap.fota.flashWrittenBytes= 0x00;
				eGKCoap.fota.flashChecksum= 0x0000;
				eGKCoap.fota.state= Get_Version_FotaState;
			}
			break;

		case Get_Version_FotaState:
			{
				uint16_t _len= GKCOAPPKT_PopulateFotaPacket(0, 0, NULL, (uint8_t *)pucBuffer);
				eBc66Trx.coapType= BC66LINK_COAP_GK_POST;
				eBc66Trx.coap.GKPost.uri= pConfig->serverURI;
				eBc66Trx.coap.GKPost.ipAddr= pConfig->server1IP;
				eBc66Trx.coap.GKPost.port= pConfig->server1Port;
				eBc66Trx.coap.GKPost.length= _len;
				eBc66Trx.coap.GKPost.data= (char *)pucBuffer;
				eBc66Trx.coap.GKPost.imei= config.nbiot.imei;
				eBc66Trx.coap.GKPost.packetType= pConfig->packetType;
				eBc66Trx.coap.GKPost.rxLength= 0;
				eBc66Trx.coap.GKPost.rxData= (char *)pucBuffer;/*we can use same buffer as tx, as the txdata will be copied to bc66link own buffer*/

				if(SUCCESS== BC66LINK_Enqueue(&eBc66Trx))
				{
					eGKCoap.sendStatus= 0xFF;/*pending*/
					eGKCoap.responseStatus= 0xFF;/*pending*/
					eGKCoap.fota.state= Check_Version_FotaState;
				}
			}
			break;

		case Check_Version_FotaState:
			{
				if((0== eGKCoap.sendStatus)&& (0== eGKCoap.responseStatus))
				{
					char _version[6];
					memcpy(_version, (char *)&(config.system.fwVersion[1]), 5); /*format 2.9.3*/
					_version[5]= '\0';

					memcpy(eGKCoap.fota.version, eBc66Trx.coap.GKPost.rxData, 5);
					eGKCoap.fota.version[5]= '\0';

					if(0!= strcmp(_version, eGKCoap.fota.version))
					{
						DBG_Print("GKCOAP Fota version:%s.\r\n", eGKCoap.fota.version);
						eGKCoap.fota.state= Get_Total_FotaState;
					}
					else
					{
						eGKCoap.fota.state= Idle_FotaState;/*no update required*/
					}
				}
				else if((1== eGKCoap.sendStatus)|| (1== eGKCoap.responseStatus))
				{
					eGKCoap.fota.state= Backoff_FotaState;
				}
			}
			break;

		case Get_Total_FotaState:
			{
				uint16_t _len= GKCOAPPKT_PopulateFotaPacket(1, 0, NULL, (uint8_t *)pucBuffer);
				eBc66Trx.coapType= BC66LINK_COAP_GK_POST;
				eBc66Trx.coap.GKPost.uri= pConfig->serverURI;
				eBc66Trx.coap.GKPost.ipAddr= pConfig->server1IP;
				eBc66Trx.coap.GKPost.port= pConfig->server1Port;
				eBc66Trx.coap.GKPost.length= _len;
				eBc66Trx.coap.GKPost.data= (char *)pucBuffer;
				eBc66Trx.coap.GKPost.imei= config.nbiot.imei;
				eBc66Trx.coap.GKPost.packetType= pConfig->packetType;
				eBc66Trx.coap.GKPost.rxLength= 0;
				eBc66Trx.coap.GKPost.rxData= (char *)pucBuffer;/*we can use same buffer as tx, as the txdata will be copied to bc66link own buffer*/

				if(SUCCESS== BC66LINK_Enqueue(&eBc66Trx))
				{
					eGKCoap.sendStatus= 0xFF;/*pending*/
					eGKCoap.responseStatus= 0xFF;/*pending*/
					eGKCoap.fota.state= Flash_Init_FotaState;
				}
			}
			break;

		case Flash_Init_FotaState:
			{
				if((0== eGKCoap.sendStatus)&& (0== eGKCoap.responseStatus))
				{
					eGKCoap.fota.totalPacket= strtol((char *)eBc66Trx.coap.GKPost.rxData, NULL, 10);
					/*For aura, we combine bank1 and bank2 fw. Thus we only need half.*/
					eGKCoap.fota.totalPacket/= 2;
					DBG_Print("GKCOAP Fota total:%d.\r\n", eGKCoap.fota.totalPacket);

					MSG_t _eGKCoapMsg;
					pucMsgBuf[0]= FLASH_TAG;
					pucMsgBuf[1]= 2+ 0;
					pucMsgBuf[2]= FLASH_INIT_TAG;/*tag*/
					pucMsgBuf[3]= 0;/*len*/;
					_eGKCoapMsg.taskId= MSG_TaskId;
					_eGKCoapMsg.buffer= (uint8_t *)pucMsgBuf;
					_eGKCoapMsg.bufferLen=  1+ 1+ _eGKCoapMsg.buffer[1];
					_eGKCoapMsg.sendResponse= true;
					_eGKCoapMsg.responseTaskId= NBIOT_GKCOAP_TaskId;
					MSG_Msg_Enqueue(_eGKCoapMsg);

					eGKCoap.fota.state= Flash_Init_Check_FotaState;
				}
				else if((1== eGKCoap.sendStatus)|| (1== eGKCoap.responseStatus))
				{
					eGKCoap.fota.state= Backoff_FotaState;
				}
			}
			break;

		case Flash_Init_Check_FotaState:
		{
			if((0!= MSG_Msg_Depth())&& (NBIOT_GKCOAP_TaskId== MSG_Msg_TaskId_Peek()))/*check previous response*/
			{
				MSG_t _eGKCoapMsg= MSG_Msg_Dequeue();

				if(MSG_NO_ERROR== _eGKCoapMsg.buffer[MSG_VALUE])
				{
					eGKCoap.fota.state= Get_Packet_FotaState;
				}
				else
				{
					eGKCoap.fota.state= Failed_FotaState;/*we are not expecting this to failed*/
				}
			}
		}
		break;

		case Get_Packet_FotaState:
			{
				DBG_Print("Get_Packet_FotaState.\r\n");
				if(eGKCoap.fota.currentPacket< eGKCoap.fota.totalPacket)
				{
					/*For aura, we combine bank1 and bank2 fw. Thus we get the intended half.*/
#if PARTITION== 2
					uint16_t _currentPactket= eGKCoap.fota.currentPacket;
#else
					uint16_t _currentPactket= eGKCoap.fota.currentPacket+  eGKCoap.fota.totalPacket;
#endif
					uint16_t _len= GKCOAPPKT_PopulateFotaPacket(2,_currentPactket, eGKCoap.fota.version, (uint8_t *)pucBuffer);
					eBc66Trx.coapType= BC66LINK_COAP_GK_POST;
					eBc66Trx.coap.GKPost.uri= pConfig->serverURI;
					eBc66Trx.coap.GKPost.ipAddr= pConfig->server1IP;
					eBc66Trx.coap.GKPost.port= pConfig->server1Port;
					eBc66Trx.coap.GKPost.length= _len;
					eBc66Trx.coap.GKPost.data= (char *)pucBuffer;
					eBc66Trx.coap.GKPost.imei= config.nbiot.imei;
					eBc66Trx.coap.GKPost.packetType= pConfig->packetType;
					eBc66Trx.coap.GKPost.rxLength= 0;
					eBc66Trx.coap.GKPost.rxData= (char *)pucBuffer;/*we can use same buffer as tx, as the txdata will be copied to bc66link own buffer*/

					if(SUCCESS== BC66LINK_Enqueue(&eBc66Trx))
					{
						eGKCoap.sendStatus= 0xFF;/*pending*/
						eGKCoap.responseStatus= 0xFF;/*pending*/
						eGKCoap.fota.state= Process_Packet_FotaState;
					}
				}
				else
				{
					eGKCoap.fota.state= Switch_Bank_FotaState;
				}
			}
			break;

		case Process_Packet_FotaState:
			{
				DBG_Print("Process_Packet_FotaState.\r\n");
				if((0== eGKCoap.sendStatus)&& (0== eGKCoap.responseStatus))
				{
					eGKCoap.fota.currentPacket++;
					DBG_Print("GKCOAP Fota currentPacket:%d.\r\n", eGKCoap.fota.currentPacket);

					eGKCoap.fota.flashWriteTotal= eBc66Trx.coap.GKPost.rxLength/ 128;
					eGKCoap.fota.flashWriteCount= 0;
					eGKCoap.fota.state= Flash_Write_FotaState;
				}
				else if((1== eGKCoap.sendStatus)|| (1== eGKCoap.responseStatus))
				{
					eGKCoap.fota.state= Backoff_FotaState;
				}
			}
			break;

		case Flash_Write_FotaState:
			{
				MSG_t _eGKCoapMsg;
				uint32_t _address= eGKCoap.fota.flashWrittenBytes;/*since we write in sequence so we can use this variable as addres.*/
				pucMsgBuf[0]= FLASH_TAG;
				pucMsgBuf[1]= 2+ 4+ 128+ 2;/*len*/
				pucMsgBuf[2]= FLASH_WRITE_TAG;/*tag*/
				pucMsgBuf[3]= 4+ 128+ 2;/*len*/;
				pucMsgBuf[4]= _address;
				pucMsgBuf[5]= _address>> 8;
				pucMsgBuf[6]= _address>> 16;
				pucMsgBuf[7]= _address>> 24;
				memcpy((uint8_t *)pucMsgBuf+ 8, eBc66Trx.coap.GKPost.rxData+ (eGKCoap.fota.flashWriteCount* 128), 128);
				_eGKCoapMsg.taskId= MSG_TaskId;
				_eGKCoapMsg.buffer= pucMsgBuf;
				_eGKCoapMsg.bufferLen=  1+ 1+ _eGKCoapMsg.buffer[1];
				_eGKCoapMsg.sendResponse= true;
				_eGKCoapMsg.responseTaskId= NBIOT_GKCOAP_TaskId;
				MSG_Msg_Enqueue(_eGKCoapMsg);

				eGKCoap.fota.state= Flash_Write_Check_FotaState;
			}
			break;

		case Flash_Write_Check_FotaState:
			{
				//DBG_Print("Flash_Write_Check_FotaState.\r\n");
				if((0!= MSG_Msg_Depth())&& (NBIOT_GKCOAP_TaskId== MSG_Msg_TaskId_Peek()))/*check previous response*/
				{
					MSG_t _eGKCoapMsg= MSG_Msg_Dequeue();

					if(MSG_NO_ERROR== _eGKCoapMsg.buffer[MSG_VALUE])
					{
						eGKCoap.fota.flashChecksum= UTILI_GetChecksum(eGKCoap.fota.flashChecksum, eBc66Trx.coap.GKPost.rxData+ (eGKCoap.fota.flashWriteCount* 128), 128);
						eGKCoap.fota.flashWriteCount++;
						eGKCoap.fota.flashWrittenBytes+= 128;

						DBG_Print("Flash_Write_FotaState flashWriteCount: %d written: %d offset: %d/%d. checksum: %d \r\n",
								eGKCoap.fota.flashWriteCount, eGKCoap.fota.flashWrittenBytes, (eGKCoap.fota.flashWriteCount* 128) ,eBc66Trx.coap.GKPost.rxLength, eGKCoap.fota.flashChecksum);

						if(eGKCoap.fota.flashWriteCount< eGKCoap.fota.flashWriteTotal)
						{
							eGKCoap.fota.state= Flash_Write_FotaState;
						}
						else
						{
							eGKCoap.fota.state= Get_Packet_FotaState;
						}
					}
					else
					{
						eGKCoap.fota.state= Failed_FotaState;/*we are not expecting this to fail*/
					}
				}
			}
			break;

		case Switch_Bank_FotaState:
			{
				DBG_Print("Switch_Bank_FotaState.\r\n");
				MSG_t _eGKCoapMsg;
				pucMsgBuf[0]= FLASH_TAG;
				pucMsgBuf[1]= 2+ 4+ 2;
				pucMsgBuf[2]= FLASH_SWITCH_TAG;/*tag*/
				pucMsgBuf[3]= 4+ 2;/*len*/;
				memcpy(pucMsgBuf+ 4, &eGKCoap.fota.flashWrittenBytes, 4);
				memcpy(pucMsgBuf+ 8, &eGKCoap.fota.flashChecksum, 2);
				_eGKCoapMsg.taskId= MSG_TaskId;
				_eGKCoapMsg.buffer= (uint8_t *)pucMsgBuf;
				_eGKCoapMsg.bufferLen=  1+ 1+ _eGKCoapMsg.buffer[1];
				_eGKCoapMsg.sendResponse= true;
				_eGKCoapMsg.responseTaskId= NBIOT_GKCOAP_TaskId;
				MSG_Msg_Enqueue(_eGKCoapMsg);

				eGKCoap.fota.state= Switch_Bank_Check_FotaState;
			}
			break;

		case Switch_Bank_Check_FotaState:
			{
				if((0!= MSG_Msg_Depth())&& (NBIOT_GKCOAP_TaskId== MSG_Msg_TaskId_Peek()))/*check previous response*/
				{
					MSG_t _eGKCoapMsg= MSG_Msg_Dequeue();

					if(MSG_NO_ERROR== _eGKCoapMsg.buffer[MSG_VALUE])
					{
						eGKCoap.fota.state= Complete_FotaState;
					}
					else
					{
						DBG_Print("GKCOAP Fota Switch Bank Failed.\r\n", eGKCoap.fota.flashWriteCount);
						eGKCoap.fota.state= Failed_FotaState;/*we are not expecting this to failed*/
					}
				}
			}
			break;

		case Backoff_FotaState:
			eGKCoap.fota.state= Idle_FotaState;
			break;

		case Failed_FotaState:
			eGKCoap.fota.state= Idle_FotaState;
			break;

		case Complete_FotaState:
			eGKCoap.fota.state= Idle_FotaState;
			break;
	}
}

void GKCOAP_Init(GKCOAP_t *_config)
{
	pConfig= _config;

	BC66LINK_Init();
	BC66LINK_COAP_SetResponseCallback(GKCOAP_Response);
	BC66LINK_COAP_SetRequestCallback(GKCOAP_Request);
	BC66LINK_COAP_SetRecoveryCallback(GKCOAP_Recovery);/*this is important, we may need to re-create COAP after deep sleep*/

	//if(0== pConfig->rteStartTime)
	{
		pConfig->rteStartTime= pConfig->rteNextTime= UTILI_Mask_GetMatchedTimeFromNow(pConfig->reportStartMask);
	}
	GKCOAP_Report_SetTimeout_s(pConfig->rteNextTime-  SYS_GetTimestamp_s());

	RTC_AlarmStartMarker_t _marker;
	_marker.date=  pConfig->logTickStartMask>> 24;
	_marker.hour=  pConfig->logTickStartMask>> 16;
	_marker.minute=  pConfig->logTickStartMask>> 8;
	_marker.second=  pConfig->logTickStartMask>> 0;
	DEVICELOG_EnablePeriodicLog(true);
	DEVICELOG_StartLog(NOTSTARTED_StartType, pConfig->logTickType, pConfig->logTickSize, _marker);
}

void GKCOAP_Task(void)
{
	BC66LINK_Task();

	if((true== eBc66Trx.transactionInQueue)|| (true== eBc66Trx.transactionInProgress))
	{
		return;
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
						GKCOAP_Link_HardReset();
					}
				}
				break;

			case BC66LINK_COAP_CONFIG_OPTION:
				eGKCoap.configOptionStatus= (BC66LINK_TRANSACTION_STATUS_SUCCESS== eBc66Trx.status)? 0: 1;
				break;

			case BC66LINK_COAP_SEND:
				eGKCoap.sendStatus= (BC66LINK_TRANSACTION_STATUS_SUCCESS== eBc66Trx.status)? 0: 1;
				break;

			case BC66LINK_COAP_GK_POST:
				eGKCoap.sendStatus= (BC66LINK_TRANSACTION_STATUS_SUCCESS== eBc66Trx.status)? 0: 1;
				break;

			default:
				break;

		}
	}

	/*Check if we can already transmit or not.*/
	if(false== BC66LINK_TransmissionIsReady())
	{
		/*TODO: intermittent network disruption handling required, for example device is de-attached halfway.*/
		return;
	}

	if(false== bCoapCreateDone)
	{
		eBc66Trx.coapType= BC66LINK_COAP_CREATE;
		eBc66Trx.coap.Create.port= pConfig->localPort;
		eBc66Trx.coap.Create.mode= BC66LINK_COAP_ENCRYPTION_NONE;//pConfig->mode;
		eBc66Trx.coap.Create.pskId= cPskId;//pConfig->pskId;
		eBc66Trx.coap.Create.psk= cPsk;//pConfig->psk;

		BC66LINK_Enqueue(&eBc66Trx);
	}
	else
	{
		if((GKCOAP_REPORT_STATE_IDLE== eGKCoap.report.state)&& (Idle_FotaState== eGKCoap.fota.state))
		{
			GKCOAP_Register_App();
		}

		if((GKCOAP_REG_STATE_IDLE== eGKCoap.reg.state)&& (Idle_FotaState== eGKCoap.fota.state))
		{
			GKCOAP_Report_App();
		}

		if((GKCOAP_REPORT_STATE_IDLE== eGKCoap.report.state)&& (GKCOAP_REG_STATE_IDLE== eGKCoap.reg.state))
		{
			GKCOAP_Fota_App();
		}
	}

	if(GKCOAP_Report_IsTimeout())
	{
		pConfig->rteNextTime= UTILI_ComputeNextTime(SYS_GetTimestamp_s(), pConfig->rteStartTime, pConfig->reportInterval_s);
		GKCOAP_Report_SetTimeout_s(pConfig->rteNextTime-  SYS_GetTimestamp_s());

		GKCOAP_Report_Request();
		DBG_Print("GKCOAP_Report_Request.\r\n");
	}

//	/*todo: temporary for esd test*/
//	static uint8_t _prevStatusCode= 0;
//	uint8_t _currStatusCode= SENSORS_GetStatusCode();
//	if(_currStatusCode!= _prevStatusCode)
//	{
//		if(_currStatusCode> _prevStatusCode)/*only care for new flag set, not cleared*/
//		{
//			 if(LOGGER_DeviceLog_GetLogCount()> eGKCoap.report.noOfLogsReported)
//			 {
//				GKCOAP_Report_Request();
//				DBG_Print("GKCOAP_Report_Request. reason: alarm\r\n");
//				_prevStatusCode= _currStatusCode;
//			 }
//		}
//		else
//		{
//			_prevStatusCode= _currStatusCode;
//		}
//	}
}

uint8_t GKCOAP_TaskState(void)
{
	return BC66LINK_TaskState();
}
