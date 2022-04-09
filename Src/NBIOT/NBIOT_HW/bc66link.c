/*
 * bc66_link.c
 *
 *  Created on: 5 Jan 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#include <bc66handler.h>
#include "common.h"
#include "bc66link.h"
#include "bc66phy.h"
#include "bc66util.h"
#include "utili.h"
#include "batterysensor.h"
#include "security.h"

static void BC66LINK_SetTimeout(uint32_t _miliseconds);
static bool BC66LINK_IsTimeout(void);

BC66LINK_ProdBreakState_t BC66LINK_ProductionBreakpoint(void);
BC66LINK_ProcessRequestState_t BC66LINK_ProcessRequest(void);
BC66LINK_EndRequestState_t BC66LINK_EndRequest(void);
void BC66LINK_COAP_Create(void *_param);
void BC66LINK_COAP_Delete(void *_param);
void BC66LINK_COAP_AddResource(void *_param);
void BC66LINK_COAP_ConfigHead(void *_param);
void BC66LINK_COAP_ConfigOption(void *_param);
void BC66LINK_COAP_Send(void *_param);
void BC66LINK_COAP_SendStatus(void *_param);
void BC66LINK_COAP_ConfigCommand(void *_param);
void BC66LINK_COAP_AliSign(void *_param);
void BC66LINK_COAP_GKPost(void *_param);
void BC66LINK_LWM2M_Configure(void *_param);
void BC66LINK_LWM2M_Register(void *_param);
void BC66LINK_LWM2M_Update(void *_param);
void BC66LINK_LWM2M_Deregister(void *_param);
void BC66LINK_LWM2M_AddObject(void *_param);
void BC66LINK_LWM2M_DeleteObject(void *_param);
void BC66LINK_LWM2M_WriteResponse(void *_param);
void BC66LINK_LWM2M_ReadResponse(void *_param);
void BC66LINK_LWM2M_ExecuteResponse(void *_param);
void BC66LINK_LWM2M_ObserveResponse(void *_param);
void BC66LINK_LWM2M_Notify(void *_param);
void BC66LINK_LWM2M_ReadData(void *_param);
void BC66LINK_LWM2M_Status(void *_param);

static BC66LINK_Transaction_t	eNoTrx= {
											.txBuffer= NULL,
											.rxBuffer= NULL,
											.transactionInProgress= false,
											.transactionCompleted= false,
											.TransactionCompletedCb= NULL,
										};
static BC66LINK_Transaction_t	*eTrxQueue[BC66LINK_CFG_MAX_TRX_QUEUE];
static BC66LINK_Transaction_t	*eCurrentTrx= &eNoTrx;
static uint8_t 					ucTrxQueueDepth= 0;
static uint8_t 					ucTrxDequeueIndex= 0;
__IO char pucTxBuffer[BC66LINK_CFG_TX_BUF_SIZE];
BC66LINK_t sBC66Link={
							.enable= true,
					};

const char *rx_reset[]= 		{"RbbRDY"};
const char *rx_resetFull[]= 	{NULL, "F1:", "V0:", "00:", "01:", "U0:", "T0:", "Leaving the BROM" "OK"};
const char *rx_reboot_part0[]= 	{"REBOOTING"};
const char *rx_reboot_part1[]= 	{"OK", "OK", "REBOOTING"};
const char *rx_reboot_part2[]= 	{NULL, "REBOOT_CAUSE_APPLICATION_AT", "u-blox ", "OK"};
const char *rx_EchoATE0[]=		{"ATE0","OK"};
const char *rx_ATI[]=			{"Quectel_Ltd","Quectel_BC66", NULL, "OK"};
//const char *rx_EchoOK[]=		{"ATOK"};/*echo like "AT+IPR=115200"+"OK" will get reduced to "ATOK" cos "+IPR=115200" is treated as URCMsg*/
/*new bc66 fw change echoreply from AT\r\n to AT\r*/
const char *rx_EchoOK[]=		{"AT\r", "OK"};/*echo like "AT+IPR=115200"+"OK" will get reduced to "AT\r", "OK" cos "+IPR=115200" is treated as URCMsg*/
const char *rx_OK[]= 			{"OK", "OK", "OK", "OK", "OK", "OK"};
const char *socket_OK[]= 		{"0", "OK"};
const char *socketRx_OK[]= 		{"0,0", "OK"};
//const char *rx_NUESTATS[]= 		{"NUESTATS: \"CELL\"", "OK"};
const char *rx_CIMI[]= 			{NULL, "OK"};
const char *rx_CGMR[]= 			{NULL, "OK"};
const char *rx_QGMR[]= 			{NULL, "OK"};

static void BC66LINK_SetTimeout(uint32_t _miliseconds)
{
	if(0!= _miliseconds)
	{
		SYS_Sleep(BC66_LINK_TaskId, _miliseconds);
	}
}

static bool BC66LINK_IsTimeout(void)
{
	return (true== SYS_IsAwake(BC66_LINK_TaskId));
}

uint8_t BC66LINK_QueueDepth(void)
{
	return ucTrxQueueDepth;
}

ErrorStatus BC66LINK_Enqueue(BC66LINK_Transaction_t *_trx)
{
	if(BC66LINK_CFG_MAX_TRX_QUEUE!= ucTrxQueueDepth)
	{
		_trx->transactionInQueue= true;
		_trx->transactionInProgress= false;
		_trx->transactionCompleted= false;
		_trx->txSent= false;
		_trx->rxReceived= false;
		_trx->state= 0;
		eTrxQueue[(ucTrxDequeueIndex+ ucTrxQueueDepth)% BC66LINK_CFG_MAX_TRX_QUEUE]= _trx;
		ucTrxQueueDepth++;
		return SUCCESS;
	}

	return ERROR;
}

BC66LINK_Transaction_t *BC66LINK_Dequeue(void)
{
	BC66LINK_Transaction_t *_trx= NULL;
	if(0!= ucTrxQueueDepth)
	{
		_trx= eTrxQueue[ucTrxDequeueIndex];
		_trx->transactionInQueue= false;
		_trx->transactionInProgress= true;
		ucTrxQueueDepth--;
		ucTrxDequeueIndex= (ucTrxDequeueIndex+ 1)% BC66LINK_CFG_MAX_TRX_QUEUE;
	}
	return _trx;
}

void SetResponseCallback(void (*Response)(void *))
{
	sBC66Link.coapCallback.Response= Response;
}

void SetRequestCallback(void (*Request)(void *))
{
	sBC66Link.coapCallback.Request= Request;
}

void SetRecoveryCallback(void (*Recovery)(void *))
{
	sBC66Link.coapCallback.Recovery= Recovery;
}

void BC66LINK_LWM2M_SetWriteRequestCallback(void (*WriteRequest)(void *))
{
	sBC66Link.lwm2mCallback.WriteRequest= WriteRequest;
}

void BC66LINK_LWM2M_SetReadRequestCallback(void (*ReadRequest)(void *))
{
	sBC66Link.lwm2mCallback.ReadRequest= ReadRequest;
}

void BC66LINK_LWM2M_SetExecuteRequestCallback(void (ExecuteRequest)(void *))
{
	sBC66Link.lwm2mCallback.ExecuteRequest= ExecuteRequest;
}

void BC66LINK_LWM2M_SetObserveRequestCallback(void (*ObserveRequest)(void *))
{
	sBC66Link.lwm2mCallback.ObserveRequest= ObserveRequest;
}

void BC66LINK_LWM2M_SetRecoveryCallback(void (*Recovery)(void *))
{
	sBC66Link.lwm2mCallback.Recovery= Recovery;
}

void BC66LINK_ClearIP(void)
{
	sBC66Link.status.ip[0]= '\0';
}

bool BC66LINK_IPIsAssigned(void)
{
	return (sBC66Link.status.ip[0]!= '\0')? true: false;
}

void BC66LINK_StatusInit(void)
{
	/*enable is init one time only when declared.*///sBC66Link.enable= false;
	sBC66Link.state= RESET_Bc66LinkState;

	sBC66Link.status.bResetExpected= false;/*we use this to rule out unintended bc66 reset*/
	sBC66Link.status.isConnected= false;
	sBC66Link.status.inPSM= false;
	sBC66Link.status.inPSMRecovering= false;

	sBC66Link.testMode.enable= false;
	sBC66Link.testMode.ongoing= false;
//	sBC66Link.status.ufotas01Received= false;
//	sBC66Link.status.isWaitingForUfotas01= false;
//	sBC66Link.status.cgpaddrCnt= 0;
//	sBC66Link.status.cgpaddrRetried= 0;
//	sBC66Link.status.cmeErrorReceived= false;
//	sBC66Link.status.cmeErrorType= 0;
//	sBC66Link.status.inPowerSavingMode= false;
//	sBC66Link.status.cpsmsIsEnabled= false;
//	sBC66Link.status.cpsmsTauValue= 0;
//	sBC66Link.status.cpsmsActiveTimeValue= 0;
//	sBC66Link.status.rssi= 99;
//	sBC66Link.status.rssiQueryReceived= false;
	sBC66Link.status.csqAttemptCount= 0;
//	sBC66Link.status.ceregAttemptCount= 0;
	sBC66Link.status.regDeniedCount= 0;
	//	sBC66Link.status.isAttached= false;

//
//	sBC66Link.status.eDrx.actType= 0;
//	sBC66Link.status.eDrx.requested= 0;
//	sBC66Link.status.eDrx.provided= 0;
//	sBC66Link.status.eDrx.pagingTime= 0;
//
//	sBC66Link.status.cereg.regStatus= UNREGISTERED;
//	sBC66Link.status.cereg.trackingAreaCode= 0;
//	sBC66Link.status.cereg.cellId= 0;
//	sBC66Link.status.cereg.accessTechnology= 0;
//	sBC66Link.status.cereg.rejectType= 0;
//	sBC66Link.status.cereg.rejectCause= 0;
//	sBC66Link.status.cereg.activeTime= 0;
//	sBC66Link.status.cereg.periodicTau= 0;
//
//	sBC66Link.data.isSent= false;
//	sBC66Link.data.isReceived= false;
//
//	if(1== config.nbiot.activeIPPortSet)
//	{
//		sBC66Link.coapIP= config.info.coapIP;
//		sBC66Link.coapPort= config.info.coapPort;
//	}
//	else
//	{
//		sBC66Link.coapIP= config.info.coapIP2;
//		sBC66Link.coapPort= config.info.coapPort2;
//	}

	sBC66Link.urc.QLWREG= 1;/*not registered*/

	if(true== eCurrentTrx->transactionInProgress)/*sometime sara reset while transaction is still happening*/
	{
		eCurrentTrx->transactionInProgress= false;
		eCurrentTrx->transactionCompleted= true;
	}
}

void BC66LINK_Init(void)
{
	static bool _isInitialized= false;

	if(true== _isInitialized)
	{
		return;
	}
	_isInitialized= true;

	BC66PHY_Init();
	BC66PHY_SetRxTxPinOD(true, true);
	BC66PHY_PowerState(DISABLED_Bc66PhyPower);
	BC66PHY_PowerSignalPin(0);
	BC66PHY_ResetPin(0);

	BC66LINK_StatusInit();
	BC66LINK_ClearIP();
}

void BC66LINK_Enable(bool _enable)
{
	sBC66Link.enable= _enable;
}

bool BC66LINK_IsEnable(void)
{
	return sBC66Link.enable;
}

bool BC66LINK_SIMIsPresent(void)
{
	return BC66PHY_SIMDetected();
}

bool BC66LINK_NetworkIsAvailable(void)
{
	return ((99!= sBC66Link.status.rssi)/*&& (0!= sBC66Link.status.rssi)*/)? true: false;
}

bool BC66LINK_NetworkIsRegistered(void)
{
	return (
			(
				(REGISTERED_AS_HOME_BC66LinkNetwork== sBC66Link.status.cereg.regStatus)
				|| (REGISTERED_AS_ROAMING_BC66LinkNetwork== sBC66Link.status.cereg.regStatus)
			)
			&&(true== BC66LINK_NetworkIsAvailable())
			//&&(true== sBC66Link.status.isConnected)
			)? true: false;
}

uint8_t BC66LINK_RegistrationStatus(void)
{
	return sBC66Link.status.cereg.regStatus;
}

uint8_t BC66LINK_NetworkDeniedCount(void)
{
	return sBC66Link.status.regDeniedCount;
}

bool BC66LINK_TransmissionIsReady(void)
{
	return (
			(WAIT_FOR_REQUEST_Bc66LinkState== sBC66Link.state)
			&&(true== BC66LINK_NetworkIsRegistered())
			)? true: false;
}

bool BC66LINK_LWM2MIsRegistered(void)
{
	return (0== sBC66Link.urc.QLWREG)? true: false;
}

bool BC66LINK_IsInBackOff(void)
{
	return false;
}

bool BC66LINK_IsInPSM(void)
{
	return sBC66Link.status.inPSM;
}

uint8_t BC66LINK_GetState(void)
{
	return sBC66Link.state;
}

void BC66LINK_SaveContext(void)
{

}

void BC66LINK_ResetModem(void)
{
	BC66PHY_Reset();
}

void BC66LINK_Reset(void)
{
	/*Unintended reset occur*/
	while(true== BC66PHY_IsTxInProgress())
	{

	}
	BC66LINK_CancelTransaction();
	BC66LINK_SaveContext();/*save previous tx/rx time*/
	sBC66Link.state= RESET_Bc66LinkState;
	BC66PHY_ResetJob();
	BC66PHY_Job();/*just place this here to empty queue from POR rubbish*/
}

void BC66LINK_CancelTransaction(void)
{
    if(true== eCurrentTrx->transactionInProgress)
    {
    	eCurrentTrx->status= ERROR_TransactionStatus;
    	eCurrentTrx->transactionInProgress= false;
    	eCurrentTrx->transactionCompleted= true;
		if(NULL!= eCurrentTrx->TransactionCompletedCb)
		{
			eCurrentTrx->TransactionCompletedCb();
		}
		eCurrentTrx= &eNoTrx;
		sBC66Link.state= WAIT_FOR_REQUEST_Bc66LinkState;
    }
}

void BC66LINK_TestMode(bool _enable, uint32_t _channel, uint8_t _dbm)
{
	sBC66Link.testMode.enable= _enable;
	sBC66Link.testMode.channel= _channel;
	sBC66Link.testMode.dBm= _dbm;
}

void BC66LINK_Task(void)
{
	static uint32_t _baudrateToSet= BC66LINK_CFG_DFT_BAUDRATE;

	BC66PHY_Job();
	BC66HANDLER_URC(&sBC66Link);//or put b4 and after to increase redundancy
	BC66HANDLER_Reset(&sBC66Link);

	if(BUSY_Bc66PhyJobstatus== BC66PHY_GetJobStatus())
	{
		return;
	}

	if((true== sBC66Link.testMode.enable)&& (false== sBC66Link.testMode.ongoing))
	{
		sBC66Link.testMode.ongoing= true;
		sBC66Link.state= PRE_TEST_MODE_Bc66LinkState;
	}

	switch(sBC66Link.state)
	{
		case RESET_Bc66LinkState:
			DIAG_Code(MODEM_RESET_NbiotDCode, 0);
			DIAG_Code(VOLT_TEMP_MV_C_SensorDCode, ((uint32_t)SENSOR_GetValue(INTERNAL_VOLTAGE_Sensor)<< 16)| ((uint32_t)SENSOR_GetValue(INTERNAL_TEMPERATURE_Sensor)));
			BC66LINK_StatusInit();
			BC66PHY_PrepareRx();//receive interrupt
			if(EMULATION_ModemMode== config.nbiot.modemMode)
			{
				BC66PHY_TxRxJob("AT+QPOWD=1\r\n", 1, rx_OK, 1, 0);/*force power down*/
				sBC66Link.state= CHECK_ECHO_Bc66LinkState;
			}
			else
			{
				BC66PHY_PowerUp();
				BC66PHY_Power_EnterPSM();/*turn of dc-dc converter*/
				BC66PHY_Reset();
				sBC66Link.status.bResetExpected= true;/*we use this to rule out unintended bc66 reset*/

				if(FW_UPDATE_ModemMode== config.nbiot.modemMode)
				{
					BC66PHY_SetRxTxPinOD(true, true);
					DBG_Print("#stat:nb__: FWU mode >\r\n");
					sBC66Link.state= FWU_Bc66LinkState;
				}
				else if(APPLICATION_ModemMode== config.nbiot.modemMode)
				{
					sBC66Link.state= WAIT_RESET_Bc66LinkState;
					BC66PHY_TxRxJob(NULL, 0, NULL, 0, 0);/*to prevent task from sleep when we are moving to next case.*/
				}
			}
			break;

		case WAIT_RESET_Bc66LinkState:
			DBG_Print("#stat:nb__: reset starts >\r\n");
			BC66PHY_PauseJob_s(1);/*emulate delay after reset*/
			sBC66Link.state= CHECK_ECHO_Bc66LinkState;
			break;

		case CHECK_ECHO_Bc66LinkState:
			BC66PHY_Job();/*just place this here to empty queue from POR rubbish*/
			sBC66Link.status.bResetExpected= false;
			BC66PHY_TxRxJob("AT\r\n", 2, rx_EchoOK, 1, 0);
			sBC66Link.state= FIRST_AT_Bc66LinkState;
			break;

		case FIRST_AT_Bc66LinkState:
			if(SUCCESS_Bc66PhyJobstatus== BC66PHY_GetJobStatus())
			{
				sBC66Link.echoEnabled= true;
				BC66PHY_TxRxJob(NULL, 0, NULL, 0, 0);/*to prevent task from sleep when we are moving to next case.*/
			}
			else
			{
				sBC66Link.echoEnabled= false;
				BC66PHY_TxRxJob("AT\r\n", 1, rx_OK, 1, 0);
			}
			sBC66Link.state= SET_BC66_BAUDRATE_Bc66LinkState;
			break;

		case SET_BC66_BAUDRATE_Bc66LinkState:
			if((_baudrateToSet== BC66PHY_GetBaudrate())&& (SUCCESS_Bc66PhyJobstatus== BC66PHY_GetJobStatus()))
			{
				DBG_Print("#stat:nb__: intended and bc66 baud match >\r\n");
				/*we are at intended baudrate and currently at the as baudrate with bc66*/
				/*we can move on*/
				sBC66Link.state= DISABLE_ECHO_Bc66LinkState;
				BC66PHY_TxRxJob(NULL, 0, NULL, 0, 0);/*to prevent task from sleep when we are moving to next case.*/
			}
			else if(SUCCESS_Bc66PhyJobstatus== BC66PHY_GetJobStatus())
			{
				DBG_Print("#stat:nb__: mcu and bc66 baud match >\r\n");
				/*we are not at intended baudrate, but currently at the as baudrate with bc66*/
				/*we have to set bc66 and mcu baudrate*/
				if(9600== _baudrateToSet)
				{
					if(true== sBC66Link.echoEnabled)
					{
						BC66PHY_TxRxJob("AT+IPR=9600\r\n", 2, rx_EchoOK, 2, 1);
					}
					else
					{
						BC66PHY_TxRxJob("AT+IPR=9600\r\n", 1, rx_OK, 2, 1);
					}
				}
				else if(115200== _baudrateToSet)
				{
					if(true== sBC66Link.echoEnabled)
					{
						BC66PHY_TxRxJob("AT+IPR=115200\r\n", 2, rx_EchoOK, 2, 1);
					}
					else
					{
						BC66PHY_TxRxJob("AT+IPR=115200\r\n", 1, rx_OK, 2, 1);
					}
				}
				sBC66Link.state= SET_MCU_BAUDRATE_Bc66LinkState;
			}
			else
			{
				DBG_Print("#stat:nb__: mcu and bc66 baud NOT match >\r\n");
				/*we are not at intended baudrate and not at the same baudrate as bc66*/
				if(9600== BC66PHY_GetBaudrate())
				{
					BC66PHY_InitBaudrate(115200);
				}
				else if(115200== BC66PHY_GetBaudrate())
				{
					BC66PHY_InitBaudrate(9600);
				}
				SYS_Delay(300);/*need some delay for baud change i guess*/
				BC66PHY_TxRxJob(NULL, 0, NULL, 0, 0);/*to prevent task from sleep when we are moving to next case.*/
				sBC66Link.state= RESET_Bc66LinkState;
			}
			break;

		case SET_MCU_BAUDRATE_Bc66LinkState:
			BC66PHY_InitBaudrate(_baudrateToSet);
			SYS_Delay(300);/*need some delay for baud change i guess*/
			sBC66Link.state= RESET_Bc66LinkState;
			break;

		case DISABLE_ECHO_Bc66LinkState:
			BC66PHY_TxRxJob("ATE0\r\n", 2, rx_EchoATE0, 5, 2);/*disable echo*/
			sBC66Link.state= PRODUCTION_BREAKPOINT_Bc66LinkState;//ENABLE_ERROR_REPORTING;//FACTORY_RESET;
			//sBC66Link.state= DISABLE_Bc66LinkState;
			break;

		case FACTORY_RESET_Bc66LinkState:
			//BC66PHY_TxRxJob("AT+QCFG=\"nvrestore\",0\r\n", 1, rx_OK, 5, 2);
			BC66PHY_TxRxJob("AT+QPRTPARA=3\r\n", 1, rx_OK, 5, 2);
			sBC66Link.state= FWU_Bc66LinkState;
			break;

		case FWU_Bc66LinkState:
			break;

		case PRODUCTION_BREAKPOINT_Bc66LinkState:
			if(END_ProdBreakState== BC66LINK_ProductionBreakpoint())
			{
				sBC66Link.state= ENABLE_ERROR_REPORTING_Bc66LinkState;
			}
			break;

		case ENABLE_ERROR_REPORTING_Bc66LinkState:
			BC66PHY_TxRxJob("AT+CMEE=1\r\n", 1, rx_OK, 5, 2);/*enable +CMEE URC and use numeric values(1= numeric, 2= verbose)*/
			sBC66Link.state= GET_PRODUCT_VERSION_Bc66LinkState;
			break;

		case GET_PRODUCT_VERSION_Bc66LinkState:
			BC66PHY_TxRxJob2("AT+QGMR\r\n", 2, rx_QGMR, 5, 2, (char *)sBC66Link.BC66Version);/*Display Product Identification Information*/
			sBC66Link.state= GET_PRODUCT_SNO_Bc66LinkState;
			break;

		case GET_PRODUCT_SNO_Bc66LinkState:
			BC66PHY_TxRxJob("AT+CGSN=1\r\n", 1, rx_OK, 5, 2);/*get product serial number*/
			sBC66Link.state= SET_MIN_FUNCT_Bc66LinkState;
			break;

		case SET_MIN_FUNCT_Bc66LinkState:
			BC66PHY_TxRxJob("AT+CFUN=0,1\r\n", 1, rx_OK, 5, 2);/*set minimum functionality after subsequent reset*/
			BC66PHY_Power_EnterPSM();
			sBC66Link.state= SET_APN_Bc66LinkState;
			break;

		case SET_APN_Bc66LinkState:
			sprintf((char *)pucTxBuffer, "AT+QCGDEFCONT=\"IP\",\"%s\"\r\n", config.nbiot.apn);/*set APN*/
			BC66PHY_TxRxJob(pucTxBuffer, 1, rx_OK, 5, 2);
			sBC66Link.state= SOFT_RESET_Bc66LinkState;//SET_BAND_LIST;
			break;

			/*replaced by AT_QBAND after cfun=1. untested. instructed by LW*/
		case SET_BAND_LIST_Bc66LinkState:
			BC66PHY_TxRxJob("AT+QBANDSL=1,3,8,5,20\r\n", 1, rx_OK, 5, 2);/*Set B8,B5 and B20 as the preferred bands to be searched.*/
			//BC66PHY_TxRxJob("AT+QBANDSL=1,1,8\r\n", 1, rx_OK, 5, 2);/*Set B8bas the preferred band to be searched.*/
			//BC66PHY_TxRxJob("AT+QBANDSL=1,2,8,5\r\n", 1, rx_OK, 5, 2);/*Set B8bas the preferred band to be searched.*/
			sBC66Link.state= SOFT_RESET_Bc66LinkState;
			break;

		case SOFT_RESET_Bc66LinkState:
			BC66PHY_TxRxJob("AT+QRST=1\r\n", 1, rx_reset, 5, 2);/*reset*/
			sBC66Link.state= WAIT_SOFT_RESET_Bc66LinkState;
			sBC66Link.status.bResetExpected= true;/*we use this to rule out unintended bc66 reset*/
			break;

		case WAIT_SOFT_RESET_Bc66LinkState:
			BC66PHY_PauseJob_s(3);/*emulate delay after reset*/
			sBC66Link.state= DISABLE_ECHO_2_Bc66LinkState;
			break;

		case DISABLE_ECHO_2_Bc66LinkState:
			BC66PHY_Job();/*just place this here to empty queue from POR rubbish*/
			sBC66Link.status.bResetExpected= false;
			BC66PHY_TxRxJob("ATE0\r\n", 2, rx_EchoATE0, 5, 2);/*disable echo*/
			sBC66Link.state= ENABLE_ERROR_REPORTING_2_Bc66LinkState;
			break;

		case ENABLE_ERROR_REPORTING_2_Bc66LinkState:
			BC66PHY_TxRxJob("AT+CMEE=1\r\n", 1, rx_OK, 5, 2);/*enable +CMEE URC and use numeric values(1= numeric, 2= verbose)*/
			sBC66Link.state= SET_NETWORK_LED_Bc66LinkState;
			break;

		case SET_NETWORK_LED_Bc66LinkState:
			BC66PHY_TxRxJob("AT+QLEDMODE=1\r\n", 1, rx_OK, 5, 2);/*Configure the Network LED Patterns*/
			sBC66Link.state= ENABLE_PSM_URC_Bc66LinkState;
			break;

		case ENABLE_PSM_URC_Bc66LinkState:
			BC66PHY_TxRxJob("AT+QNBIOTEVENT=1,1\r\n", 1, rx_OK, 5, 2);/*Enable the indication of PSM event*/
			sBC66Link.state= ENABLE_PDP_ADDRESS_URC_Bc66LinkState;
			break;

		case ENABLE_PDP_ADDRESS_URC_Bc66LinkState:
			BC66PHY_TxRxJob("AT+CGPADDR=1\r\n", 1, rx_OK, 5, 2);/*show pdp address*/
			sBC66Link.state= ENABLE_CEREG_URC_Bc66LinkState;
			break;

		case ENABLE_CEREG_URC_Bc66LinkState:
			BC66PHY_TxRxJob("AT+CEREG=5\r\n", 1, rx_OK, 5, 2);/*enable cereg urc*/
			sBC66Link.state= ENABLE_CONNECTION_URC_Bc66LinkState;
			break;

		case ENABLE_CONNECTION_URC_Bc66LinkState:
			BC66PHY_TxRxJob("AT+CSCON=1\r\n", 1, rx_OK, 5, 2);/*enable connection status signalling*/
			sBC66Link.state= SET_TAU_ACTIVETIME_Bc66LinkState;
			break;

		case SET_TAU_ACTIVETIME_Bc66LinkState:
			if(0== config.nbiot.periodicTau)
			{
				/*invalid value, skip*/
				BC66PHY_TxRxJob(NULL, 0, NULL, 0, 0);/*to prevent task from sleep when we are moving to next case.*/
			}
			else
			{
				sprintf((char *)pucTxBuffer, "AT+CPSMS=1,,,\""BYTE_TO_BINARY_PATTERN"\",\""BYTE_TO_BINARY_PATTERN"\"\r\n",
						BYTE_TO_BINARY(BC66UTIL_SecondsToGPRSTimer3(config.nbiot.periodicTau)),
						BYTE_TO_BINARY(BC66UTIL_SecondsToGPRSTimer2(config.nbiot.activeTime)));

				BC66PHY_TxRxJob(pucTxBuffer, 1, rx_OK, 5, 2);
			}
			sBC66Link.state= SET_PAGING_EDRX_Bc66LinkState;
			break;

		case SET_PAGING_EDRX_Bc66LinkState:
			if((0== config.nbiot.pagingTime)|| (0== config.nbiot.edrx))
			{
				/*invalid value, skip*/
				BC66PHY_TxRxJob(NULL, 0, NULL, 0, 0);/*to prevent task from sleep when we are moving to next case.*/
			}
			else
			{
				sprintf((char *)pucTxBuffer, "AT+QEDRXCFG=2,5,\""NIBBLE_TO_BINARY_PATTERN"\",\""NIBBLE_TO_BINARY_PATTERN"\"\r\n",
						NIBBLE_TO_BINARY(BC66UTIL_MilisecondsToEDrx(config.nbiot.edrx)),
						NIBBLE_TO_BINARY(BC66UTIL_MilisecondsToPagingTime(config.nbiot.pagingTime)));

				BC66PHY_TxRxJob(pucTxBuffer, 1, rx_OK, 5, 2);
			}
			sBC66Link.state= SET_SLEEP_MODE_Bc66LinkState;
			break;

		case SET_SLEEP_MODE_Bc66LinkState:
			/*
			 * 	0 Disable sleep mode
				1 Enable light sleep and deep sleep, wakeup by PSM_EINT (falling edge)
				2 Enable light sleep only, wakeup by the Main UART
			 */
			BC66PHY_TxRxJob("AT+QSCLK=1\r\n", 1, rx_OK, 5, 2);
			sBC66Link.state= AT_AFTER_SET_SLEEP_MODE_Bc66LinkState;
			break;

		case AT_AFTER_SET_SLEEP_MODE_Bc66LinkState:/*to make uart responsive again*/
			BC66PHY_TxRxJob("AT\r\n", 1, rx_OK, 1, 0);
			sBC66Link.state= SET_FULL_FUNCT_Bc66LinkState;
			break;

		case SET_FULL_FUNCT_Bc66LinkState:
			BC66PHY_TxRxJob("AT+CFUN=1\r\n", 1, rx_OK, 5, 2);
			BC66PHY_Power_ExitPSM();
			sBC66Link.state= WAIT_FULL_FUNCT_Bc66LinkState;
			break;

		case WAIT_FULL_FUNCT_Bc66LinkState:
			if((true== sBC66Link.status.cmeErrorReceived)&& (4== sBC66Link.status.cmeErrorType))/*cfun=1 cannot execute could be cos of sim card not available*/
			{
				/*disable nbiot*/
				BC66PHY_TxRxJob(NULL, 0, NULL, 0, 0);/*to prevent task from sleep when we are moving to next case.*/
				sBC66Link.state= DISABLE_Bc66LinkState;
			}
			else
			{
				BC66PHY_PauseJob_s(3);/*emulate delay*///for CFUN to power up
				sBC66Link.state= SET_BAND_Bc66LinkState;
			}
			break;

		case SET_BAND_Bc66LinkState:
			//BC66PHY_TxRxJob("AT+QBAND=1,3\r\n", 1, rx_OK, 5, 2);
			//BC66PHY_TxRxJob("AT+QBAND=5,5,8,18,19,20\r\n", 1, rx_OK, 5, 2);
			//BC66PHY_TxRxJob("AT+QBAND=6,3,5,8,18,19,20\r\n", 1, rx_OK, 5, 2);
			//BC66PHY_TxRxJob("AT+QBAND=6,8,3,5,18,19,20\r\n", 1, rx_OK, 5, 2);
			//BC66PHY_TxRxJob("AT+QBAND=1,8\r\n", 1, rx_OK, 5, 2);
			BC66PHY_TxRxJob("AT+QBAND=3,8,5,20\r\n", 1, rx_OK, 5, 2);
			sBC66Link.state= CHECK_SIM_READY_Bc66LinkState;
			break;

		case CHECK_SIM_READY_Bc66LinkState:
			BC66PHY_TxRxJob("AT+CPIN?\r\n", 1, rx_OK, 5, 2);
			sBC66Link.state= GET_CCID_Bc66LinkState;
			break;

		case GET_CCID_Bc66LinkState:
			if((true== sBC66Link.status.cmeErrorReceived)&&
					((10== sBC66Link.status.cmeErrorType)/*USIM not inserted*/
					||(13== sBC66Link.status.cmeErrorType)/*USIM failure*/
					||(14== sBC66Link.status.cmeErrorType)/*USIM busy*/
					||(14== sBC66Link.status.cmeErrorType))/*USIM memory full*/
			)
			{
				/*disable nbiot*/
				BC66PHY_TxRxJob(NULL, 0, NULL, 0, 0);/*to prevent task from sleep when we are moving to next case.*/
				sBC66Link.state= DISABLE_Bc66LinkState;
			}
			else
			{
				BC66PHY_TxRxJob("AT+QCCID\r\n", 1, rx_OK, 10, 2);
				sBC66Link.state= ENABLE_EXT_ERROR_REPORTING_Bc66LinkState;
			}
			break;

		case ENABLE_EXT_ERROR_REPORTING_Bc66LinkState:/*failed on new bc66 firmware*/
//			BC66PHY_TxRxJob("AT+CEER\r\n", 1, rx_OK, 5, 2);/*this will give us extended error report*//*can only be called when cfun=1*/
//			sBC66Link.state= GET_CCID;
//			break;

		case GET_IMSI_Bc66LinkState:
			BC66PHY_TxRxJob2("AT+CIMI\r\n", 2, rx_CIMI, 5, 2, config.nbiot.imsi);
			sBC66Link.state= CHECK_SIGNAL_STRENGTH_Bc66LinkState;
			break;

		case CHECK_SIGNAL_STRENGTH_Bc66LinkState:/*check signal strength*/
			sBC66Link.status.rssi = 99;
			BC66PHY_TxRxJob("AT+CSQ\r\n", 1, rx_OK, 1, 0);
			sBC66Link.status.csqAttemptCount++;
			sBC66Link.state= WAIT_DEVICE_ATTACHMENT_Bc66LinkState;
			break;

		case WAIT_DEVICE_ATTACHMENT_Bc66LinkState:/*wait for automatic network registration*/
			BC66PHY_PauseJob_s(config.nbiot.delayBetweenCSQ_s);/*emulate delay*///TODO: determine delay
			sBC66Link.state= CHECK_DEVICE_ATTACHMENT_Bc66LinkState;
			break;

		case CHECK_DEVICE_ATTACHMENT_Bc66LinkState:/*delibrate if we're connected or not*/
			if(false== BC66LINK_NetworkIsRegistered())
			{
				if((0!= config.nbiot.maximumCSQRetry)/*if 0, we never turn off sara module*/
					&&(
							(config.nbiot.maximumCSQRetry< sBC66Link.status.csqAttemptCount)/*we going to stop trying*/
							||(REGISTRATION_UNKWON_BC66LinkNetwork== sBC66Link.status.cereg.regStatus)/*sara it self has stopped trying (it will auto retry later though)*/
						)
					)
				{
					/*disable nbiot*/
					sBC66Link.state= DISABLE_Bc66LinkState;
				}
//				else if(true== BC66LINK_NetworkIsDenied())
//				{
//					/*disable nbiot*/
//					sBC66Link.state= DISABLE_Bc66LinkState;
//				}
				else/*wait and check signal/network*/
				{
					sBC66Link.state= CHECK_SIGNAL_STRENGTH_Bc66LinkState;
				}
			}
			else/*successfully registered*/
			{
				if(0!= sBC66Link.status.csqAttemptCount)
				{
					sBC66Link.status.csqAttemptCount= 0;
					sBC66Link.status.regDeniedCount= 0;
				}
				sBC66Link.state= WAIT_FOR_REQUEST_Bc66LinkState;
			}
			BC66PHY_TxRxJob(NULL, 0, NULL, 0, 0);/*to prevent task from sleep when we are moving to next case.*/
			break;

		case RAI_UDP_OPEN_Bc66LinkState:
			BC66PHY_TxRxJob("AT+QIOPEN=1,0,\"UDP\",\"223.25.247.73\",2100\r\n", 1, rx_OK, 1, 1);
			sBC66Link.state= SET_TIME_ZONE_Bc66LinkState;
			break;

		case SET_TIME_ZONE_Bc66LinkState:
			BC66PHY_TxRxJob("AT+CTZU=3\r\n", 1, rx_OK, 1, 1);/*update Local time to RTC*/
			sBC66Link.state= WAIT_FOR_REQUEST_Bc66LinkState;
			break;

		case WAIT_FOR_REQUEST_Bc66LinkState:
			if(true== sBC66Link.status.cmeErrorReceived)
			{
				if(32== sBC66Link.status.cmeErrorType)
				{
					/*lwm2m Keep connecting error*/
					BC66PHY_TxRxJob(NULL, 0, NULL, 0, 0);
					sBC66Link.state= DISABLE_Bc66LinkState;
					break;
				}
			}
			switch(sBC66Link.status.cereg.regStatus)/*we check network*/
			{
				case REGISTERED_AS_HOME_BC66LinkNetwork:
				case REGISTERED_AS_ROAMING_BC66LinkNetwork:
					/*network is still ok, no need to do anything, just wait for request*/
				    if(0!= BC66LINK_QueueDepth())/*transaction queued by other task*/
				    {
						if(true== sBC66Link.status.inPSM)
						{
							/*In deep sleep, wakeup using PSM_EINT pin and immediate AT command.*/
							DBG_Print("Exiting PSM\r\n");
							BC66LINK_ClearIP();
							BC66PHY_ExitPSM();
							BC66PHY_TxRxJob("AT\r\n", 1, rx_OK, 1, 2);
							sBC66Link.status.inPSM= false;
							sBC66Link.status.inPSMRecovering= true;
						}
						else
						{
							if(false== sBC66Link.status.isConnected)
							{
								/*In light sleep, wakeup using AT command.*/
								DBG_Print("Exiting Light Sleep\r\n");
								BC66PHY_ExitPSM();/*TODO: sometimes we need this even for light sleep*/
								BC66PHY_TxRxJob("AT\r\n", 1, rx_OK, 1, 2);
							}
							else
							{
						    	BC66PHY_TxRxJob(NULL, 0, NULL, 0, 0);/*to prevent task from sleep when we are moving to next case.*/
							}
						}
				    	sBC66Link.state= PROCESS_REQUEST_Bc66LinkState;
				    }
					break;
				case REGISTERING_BC66LinkNetwork:/*network searching for network*//*for bc66, when waking up from PSM, cereg will be 2*/
				case REGISTRATION_UNKWON_BC66LinkNetwork:/*when out of coverage, this will happen*/
					break;
				case UNREGISTERED_BC66LinkNetwork:/*when sim card is lifted after connect, this will happen*/
				case REGISTRATION_DENIED_BC66LinkNetwork:/*not sure what will cause this*/
					//break;/*TODO: this is only experimental to check for autoconnect. remove/handle accordingly*/
				default:
					/*when network remove our profile this case could happen, so we simply reset sara*/
					BC66PHY_TxRxJob(NULL, 0, NULL, 0, 0);/*to prevent task from sleep when we are moving to next case.*/
					sBC66Link.state= DISABLE_Bc66LinkState;
					//bDoBackoff= false;/*but dont back off, restart immediately*/
					break;
			}
			break;

		case PROCESS_REQUEST_Bc66LinkState:
			if(false== sBC66Link.status.inPSMRecovering)
			{
				if(END_ProcessRequestState== BC66LINK_ProcessRequest())
				{
					sBC66Link.state= END_REQUEST_Bc66LinkState;
				}
			}
			else
			{
				BC66PHY_PauseJob_s(1);/*emulate delay*///TODO: determine delay
				sBC66Link.status.inPSMRecovering= false;
			}
			break;

		case END_REQUEST_Bc66LinkState:
			if(END_BC66EndRequestState== BC66LINK_EndRequest())
			{
				sBC66Link.state= WAIT_FOR_REQUEST_Bc66LinkState;
			}
			break;

		case DISABLE_Bc66LinkState:
			DIAG_Code(MODEM_POWER_DOWN_NbiotDCode, SYS_GetTimestamp_s()+ config.nbiot.restartDelay_s);
			BC66LINK_SetTimeout(config.nbiot.restartDelay_s* 1000);
			BC66PHY_TxRxJob("AT+CFUN=0\r\n", 1, rx_OK, 1, 2);
			sBC66Link.state= DISABLE_2_Bc66LinkState;
			break;

		case DISABLE_2_Bc66LinkState:
			BC66PHY_TxRxJob("AT+QPOWD=0\r\n", 1, rx_OK, 1, 2);
			sBC66Link.state= DISABLE_POWER_Bc66LinkState;
			break;

		case DISABLE_POWER_Bc66LinkState:
			BC66PHY_SetRxTxPinOD(true, true);
			BC66PHY_PowerState(DISABLED_Bc66PhyPower);
			BC66PHY_PowerSignalPin(0);
			BC66PHY_ResetPin(0);
			sBC66Link.state= CHECK_ENABLE_Bc66LinkState;
			break;

		case CHECK_ENABLE_Bc66LinkState:
			if(true== BC66LINK_IsTimeout())
			{
				BC66PHY_TxRxJob(NULL, 0, NULL, 0, 0);/*to prevent task from sleep when we are moving to next case.*/
				sBC66Link.state= RESET_Bc66LinkState;
			}
			break;

		case PRE_TEST_MODE_Bc66LinkState:
			BC66PHY_TxRxJob("AT+CFUN=0\r\n", 1, rx_OK, 5, 2);/*set minimum functionality*/
			sBC66Link.state= ENTER_TEST_MODE_Bc66LinkState;
			break;

		case ENTER_TEST_MODE_Bc66LinkState:
			BC66PHY_TxRxJob("AT*MCALDEV=1\r\n", 1, rx_OK, 5, 2);/*enter caldev mode*/
			sBC66Link.state= START_TEST_MODE_Bc66LinkState;
			break;

		case START_TEST_MODE_Bc66LinkState:
			{
				uint8_t _tempBuf1[9];
				uint8_t _tempBuf2[3];
				UTILI_BytesToHexString((uint8_t*)&(sBC66Link.testMode.channel), 4, _tempBuf1);
				UTILI_BytesToHexString((uint8_t*)&(sBC66Link.testMode.dBm), 1, _tempBuf2);
				sprintf((char *)pucTxBuffer, "AT*MCAL=\"NRF\",0,21,8,\"L%s000000%s\"\r\n", _tempBuf1, _tempBuf2);/*open single tone power*/
				BC66PHY_TxRxJob(pucTxBuffer, 1, rx_OK, 5, 2);
				sBC66Link.testMode.currChannel= sBC66Link.testMode.channel;
				sBC66Link.testMode.currDBm= sBC66Link.testMode.dBm;
				sBC66Link.state= CHECK_TEST_MODE_Bc66LinkState;
			}
			break;

		case CHECK_TEST_MODE_Bc66LinkState:
			if(false== sBC66Link.testMode.enable)
			{
				BC66PHY_TxRxJob("AT*MCAL=\"NRF\",0,1,1,\"L00\"\r\n", 1, rx_OK, 5, 2);/*stop single tone power*/
				sBC66Link.testMode.ongoing= false;
				sBC66Link.state= EXIT_TEST_MODE_Bc66LinkState;
			}
			else if((sBC66Link.testMode.currChannel!= sBC66Link.testMode.channel)|| (sBC66Link.testMode.currDBm!= sBC66Link.testMode.dBm))
			{
				BC66PHY_TxRxJob("AT*MCAL=\"NRF\",0,1,1,\"L00\"\r\n", 1, rx_OK, 5, 2);/*stop single tone power*/
				sBC66Link.state= START_TEST_MODE_Bc66LinkState;
			}
			break;

		case EXIT_TEST_MODE_Bc66LinkState:
			BC66PHY_TxRxJob("AT*MCALDEV=0\r\n", 1, rx_OK, 5, 2);/*exit caldev mode*/
			sBC66Link.state= RESET_Bc66LinkState;
			break;

		default:
			SYS_FailureHandler();
			break;
	}
}

BC66LINK_ProdBreakState_t BC66LINK_ProductionBreakpoint(void)
{
	static BC66LINK_ProdBreakState_t _state= PWR_DOWN_ProdBreakState;
	switch(_state)
	{
		case END_ProdBreakState:
		case PWR_DOWN_ProdBreakState:
			BC66PHY_TxRxJob("AT+QPOWD=1\r\n", 1, rx_OK, 1, 0);/*force power down*/
			_state= PAUSE_1_ProdBreakState;
			break;
		case PAUSE_1_ProdBreakState:
			BC66PHY_PauseJob_s(4);/*emulate delay*/
			_state= PWR_UP_ProdBreakState;
			break;
		case PWR_UP_ProdBreakState:
			sBC66Link.status.bResetExpected= true;/*we use this to rule out unintended bc66 reset*/
			BC66PHY_PowerUp();
			_state= PAUSE_2_ProdBreakState;
			break;
		case PAUSE_2_ProdBreakState:
			BC66PHY_PauseJob_s(3);/*emulate delay after reset*/
			_state= CLEAR_FLAGS_ProdBreakState;
			break;
		case CLEAR_FLAGS_ProdBreakState:
			sBC66Link.status.bResetExpected= false;/*we use this to rule out unintended bc66 reset*/
			_state= END_ProdBreakState;
			break;
	}

	return _state;
}

BC66LINK_ProcessRequestState_t BC66LINK_ProcessRequest(void)
{
    if((0!= BC66LINK_QueueDepth())&& (false== eCurrentTrx->transactionInProgress)&& (eCurrentTrx->TransactionProcess== NULL))
    {
    	eCurrentTrx= BC66LINK_Dequeue();
    	switch(eCurrentTrx->type)
    	{
    		case COAP_Bc66LinkTransactionType:
				DBG_Print("#stat:nb__: COAP_Bc66LinkTransactionType>\r\n");
    			switch(eCurrentTrx->coapType)
    			{
					case CREATE_Bc66LinkCoap:
						eCurrentTrx->TransactionProcess= BC66LINK_COAP_Create;
						break;

					case DELETE_Bc66LinkCoap:
						eCurrentTrx->TransactionProcess= BC66LINK_COAP_Delete;
						break;

					case ADD_RESOURCE_Bc66LinkCoap:
						eCurrentTrx->TransactionProcess= BC66LINK_COAP_AddResource;
						break;

					case CONFIG_HEAD_Bc66LinkCoap:
						eCurrentTrx->TransactionProcess= BC66LINK_COAP_ConfigHead;
						break;

					case CONFIG_OPTION_Bc66LinkCoap:
						eCurrentTrx->TransactionProcess= BC66LINK_COAP_ConfigOption;
						break;

					case SEND_Bc66LinkCoap:
						eCurrentTrx->TransactionProcess= BC66LINK_COAP_Send;
						break;

					case SEND_STATUS_Bc66LinkCoap:
						eCurrentTrx->TransactionProcess= BC66LINK_COAP_SendStatus;
						break;

					case CONFIG_COMMAND_Bc66LinkCoap:
						eCurrentTrx->TransactionProcess= BC66LINK_COAP_ConfigCommand;
						break;

					case ALI_SIGN_Bc66LinkCoap:
						eCurrentTrx->TransactionProcess= BC66LINK_COAP_AliSign;
						break;

					case GK_POST_Bc66LinkCoap:
						eCurrentTrx->TransactionProcess= BC66LINK_COAP_GKPost;
						break;

					default:
						SYS_FailureHandler();
						break;
    			}
    			break;

    		case LWM2M_Bc66LinkTransactionType:
				DBG_Print("#stat:nb__: LWM2M_Bc66LinkTransactionType>\r\n");
    			switch(eCurrentTrx->lwm2mType)
    			{
					case CONFIGURE_Bc66LinkLwm2m:
						eCurrentTrx->TransactionProcess= BC66LINK_LWM2M_Configure;
						break;

					case REGISTER_Bc66LinkLwm2m:
						eCurrentTrx->TransactionProcess= BC66LINK_LWM2M_Register;
						break;

    				case UPDATE_Bc66LinkLwm2m:
    					eCurrentTrx->TransactionProcess= BC66LINK_LWM2M_Update;
    					break;

    				case DEREGISTER_Bc66LinkLwm2m:
    					eCurrentTrx->TransactionProcess= BC66LINK_LWM2M_Deregister;
    					break;

    				case ADD_OBJECT_Bc66LinkLwm2m:
    					eCurrentTrx->TransactionProcess= BC66LINK_LWM2M_AddObject;
    					break;

    				case DELETE_OBJECT_Bc66LinkLwm2m:
    					eCurrentTrx->TransactionProcess= BC66LINK_LWM2M_DeleteObject;
    					break;

    				case WRITE_RESPONSE_Bc66LinkLwm2m:
    					eCurrentTrx->TransactionProcess= BC66LINK_LWM2M_WriteResponse;
    					break;

    				case READ_RESPONSE_Bc66LinkLwm2m:
    					eCurrentTrx->TransactionProcess= BC66LINK_LWM2M_ReadResponse;
    					break;

    				case EXECUTE_RESPONSE_Bc66LinkLwm2m:
    					eCurrentTrx->TransactionProcess= BC66LINK_LWM2M_ExecuteResponse;
    					break;

    				case OBSERVE_RESPONSE_Bc66LinkLwm2m:
    					eCurrentTrx->TransactionProcess= BC66LINK_LWM2M_ObserveResponse;
    					break;

    				case NOTIFY_Bc66LinkLwm2m:
    					eCurrentTrx->TransactionProcess= BC66LINK_LWM2M_Notify;
    					break;

    				case READ_DATA_Bc66LinkLwm2m:
    					eCurrentTrx->TransactionProcess= BC66LINK_LWM2M_ReadData;
    					break;

    				case STATUS_Bc66LinkLwm2m:
    					eCurrentTrx->TransactionProcess= BC66LINK_LWM2M_Status;
    					break;

    	    		default:
    	    			SYS_FailureHandler();
    	    			break;
    			}
    			break;

    		default:
    			SYS_FailureHandler();
    			break;
    	}
    }

    if((true== eCurrentTrx->transactionInProgress)&& (eCurrentTrx->TransactionProcess!= NULL))
    {
    	if(0== eCurrentTrx->state)
    	{
			BC66LINK_SetTimeout(eCurrentTrx->timeout_ms);
    		eCurrentTrx->state= 1;
    	}
    	eCurrentTrx->TransactionProcess((void *)eCurrentTrx);
    }

    if(true== eCurrentTrx->transactionCompleted)/*transaction completed*/
	{
		if(NULL!= eCurrentTrx->TransactionCompletedCb)
		{
			eCurrentTrx->TransactionCompletedCb();
		}
		eCurrentTrx= &eNoTrx;
		return END_ProcessRequestState;
	}

    return PROCESSING_ProcessRequestState;
}

BC66LINK_EndRequestState_t BC66LINK_EndRequest(void)
{
	static BC66LINK_EndRequestState_t _state= PAUSE_BC66EndRequestState;
	switch(_state)
	{
		case END_BC66EndRequestState:
		case PAUSE_BC66EndRequestState:
			BC66PHY_PauseJob_s(1);
			_state= GET_CLK_BC66EndRequestState;
			break;
		case GET_CLK_BC66EndRequestState:
			BC66PHY_TxRxJob("AT+QCCLK?\r\n", 1, rx_OK, 1, 1);
			_state= QENG_0_BC66EndRequestState;
			break;
		case QENG_0_BC66EndRequestState:
			BC66PHY_TxRxJob("AT+QENG=0\r\n", 1, rx_OK, 5, 2);
			_state= QENG_1_BC66EndRequestState;
			break;
		case QENG_1_BC66EndRequestState:
			BC66PHY_TxRxJob("AT+QENG=1\r\n", 1, rx_OK, 5, 2);
			_state= QENG_2_BC66EndRequestState;
			break;
		case QENG_2_BC66EndRequestState:
			BC66PHY_TxRxJob("AT+QENG=2\r\n", 1, rx_OK, 5, 2);
			_state= QENG_3_BC66EndRequestState;
			break;
		case QENG_3_BC66EndRequestState:
			BC66PHY_TxRxJob("AT+QENG=3\r\n", 1, rx_OK, 5, 2);
			_state= RAI_BC66EndRequestState;
		case RAI_BC66EndRequestState:
//			BC66PHY_TxRxJob("AT+QISENDEX=0,\"00\",1\r\n", 1, rx_OK, 5, 2);
			_state= END_BC66EndRequestState;
			break;
	}

	return _state;
}

void BC66LINK_COAP_Create(void *_param)
{
	BC66LINK_Transaction_t *_trx= (BC66LINK_Transaction_t *)_param;

	switch(_trx->state)
	{
		case 0:
			BC66LINK_SetTimeout(_trx->timeout_ms);

		case 1:
			if(PSK_Bc66LinkCoapEncryption== _trx->coap.Create.mode)
			{
				sprintf((char *)pucTxBuffer, "AT"
						"+QCOAPCREATE="
						"%d,"/*localport*/
						"%d,"/*mode*/
						"%s,"/*pskId*/
						"%s"/*psk*/
						"\r\n",
						_trx->coap.Create.port,
						_trx->coap.Create.mode,
						_trx->coap.Create.pskId,
						_trx->coap.Create.psk
						);
			}
			else
			{
				sprintf((char *)pucTxBuffer, "AT"
						"+QCOAPCREATE="
						"%d,"/*localport*/
						"%d"/*mode*/
						"\r\n",
						_trx->coap.Create.port,
						_trx->coap.Create.mode
						);
			}

			BC66PHY_TxRxJob(pucTxBuffer, 1, rx_OK, 5, 2);
			_trx->state= 2;
		break;

		case 2:

		case 3:
			if(true== BC66LINK_IsTimeout())/*transaction timeout*/
			{
				_trx->status= TIMEOUT_TransactionStatus;
				_trx->txSent= true;
				_trx->rxReceived= true;
				_trx->transactionInProgress= false;
				_trx->transactionCompleted= true;
				_trx->state= 4;
			}
			else
			{
				_trx->status= (SUCCESS_Bc66PhyJobstatus== BC66PHY_GetJobStatus())? SUCCESS_TransactionStatus: ERROR_TransactionStatus;
				_trx->txSent= true;
				_trx->rxReceived= true;
				_trx->transactionInProgress= false;
				_trx->transactionCompleted= true;
				_trx->state= 4;
			}
			break;

		case 4:
			break;

	}
}

void BC66LINK_COAP_Delete(void *_param)
{
	BC66LINK_Transaction_t *_trx= (BC66LINK_Transaction_t *)_param;

	switch(_trx->state)
	{
		case 0:
			BC66LINK_SetTimeout(_trx->timeout_ms);

		case 1:
			sprintf((char *)pucTxBuffer, "AT"
					"+QCOAPDEL"
					"\r\n"
					);

			BC66PHY_TxRxJob(pucTxBuffer, 1, rx_OK, 5, 2);
			_trx->state= 2;
		break;

		case 2:

		case 3:
			if(true== BC66LINK_IsTimeout())/*transaction timeout*/
			{
				_trx->status= TIMEOUT_TransactionStatus;
				_trx->txSent= true;
				_trx->rxReceived= true;
				_trx->transactionInProgress= false;
				_trx->transactionCompleted= true;
				_trx->state= 4;
			}
			else
			{
				_trx->status= (SUCCESS_Bc66PhyJobstatus== BC66PHY_GetJobStatus())? SUCCESS_TransactionStatus: ERROR_TransactionStatus;
				_trx->txSent= true;
				_trx->rxReceived= true;
				_trx->transactionInProgress= false;
				_trx->transactionCompleted= true;
				_trx->state= 4;
			}
			break;

		case 4:
			break;

	}
}

void BC66LINK_COAP_AddResource(void *_param)
{
	BC66LINK_Transaction_t *_trx= (BC66LINK_Transaction_t *)_param;

	switch(_trx->state)
	{
		case 0:
			BC66LINK_SetTimeout(_trx->timeout_ms);

		case 1:
			sprintf((char *)pucTxBuffer, "AT"
					"+QCOAPADDRES="
					"%d,"/*length*/
					"%s,"/*resource*/
					"\r\n",
					_trx->coap.AddResource.length,
					_trx->coap.AddResource.resourceName
					);

			BC66PHY_TxRxJob(pucTxBuffer, 1, rx_OK, 5, 2);
			_trx->state= 2;
		break;

		case 2:

		case 3:
			if(true== BC66LINK_IsTimeout())/*transaction timeout*/
			{
				_trx->status= TIMEOUT_TransactionStatus;
				_trx->txSent= true;
				_trx->rxReceived= true;
				_trx->transactionInProgress= false;
				_trx->transactionCompleted= true;
				_trx->state= 4;
			}
			else
			{
				_trx->status= (SUCCESS_Bc66PhyJobstatus== BC66PHY_GetJobStatus())? SUCCESS_TransactionStatus: ERROR_TransactionStatus;
				_trx->txSent= true;
				_trx->rxReceived= true;
				_trx->transactionInProgress= false;
				_trx->transactionCompleted= true;
				_trx->state= 4;
			}
			break;

		case 4:
			break;

	}
}

void BC66LINK_COAP_ConfigHead(void *_param)
{
	BC66LINK_Transaction_t *_trx= (BC66LINK_Transaction_t *)_param;

	switch(_trx->state)
	{
		case 0:
			BC66LINK_SetTimeout(_trx->timeout_ms);

		case 1:
			if((2== _trx->coap.ConfigHead.mode)|| (5== _trx->coap.ConfigHead.mode))
			{
				sprintf((char *)pucTxBuffer, "AT"
						"+QCOAPHEAD=="
						"%d,"/*mode*/
						"%d,"/*msgid*/
						"%d,"/*tkl*/
						"%s"/*token*/
						"\r\n",
						_trx->coap.ConfigHead.mode,
						_trx->coap.ConfigHead.msgid,
						_trx->coap.ConfigHead.tokenLength,
						_trx->coap.ConfigHead.token
						);
			}
			else
			{
				sprintf((char *)pucTxBuffer, "AT"
						"+QCOAPHEAD=="
						"%d,"/*mode*/
						"%d,"/*msgid*/
						"%s"/*token*/
						"\r\n",
						_trx->coap.ConfigHead.mode,
						_trx->coap.ConfigHead.msgid,
						_trx->coap.ConfigHead.token
						);
			}

			BC66PHY_TxRxJob(pucTxBuffer, 1, rx_OK, 5, 2);
			_trx->state= 2;
		break;

		case 2:

		case 3:
			if(true== BC66LINK_IsTimeout())/*transaction timeout*/
			{
				_trx->status= TIMEOUT_TransactionStatus;
				_trx->txSent= true;
				_trx->rxReceived= true;
				_trx->transactionInProgress= false;
				_trx->transactionCompleted= true;
				_trx->state= 4;
			}
			else
			{
				_trx->status= (SUCCESS_Bc66PhyJobstatus== BC66PHY_GetJobStatus())? SUCCESS_TransactionStatus: ERROR_TransactionStatus;
				_trx->txSent= true;
				_trx->rxReceived= true;
				_trx->transactionInProgress= false;
				_trx->transactionCompleted= true;
				_trx->state= 4;
			}
			break;

		case 4:
			break;

	}
}

void BC66LINK_COAP_ConfigOption(void *_param)
{
	BC66LINK_Transaction_t *_trx= (BC66LINK_Transaction_t *)_param;

	switch(_trx->state)
	{
		case 0:
			BC66LINK_SetTimeout(_trx->timeout_ms);

		case 1:
			sprintf((char *)pucTxBuffer, "AT"
					"+QCOAPOPTION="
					"%d",
					_trx->coap.ConfigOption.optCount
					);
			uint32_t _strLen= strlen((char *)pucTxBuffer);
			for(int i= 0; i< _trx->coap.ConfigOption.optCount; i++)
			{
				sprintf((char *)(pucTxBuffer+ _strLen), ",%d,\"%s\"", _trx->coap.ConfigOption.optName[i], _trx->coap.ConfigOption.optValue[i]);
				_strLen= strlen((char *)pucTxBuffer);
			}
			sprintf((char *)(pucTxBuffer+ _strLen), "\r\n");

			BC66PHY_TxRxJob(pucTxBuffer, 1, rx_OK, 5, 2);
			_trx->state= 2;
		break;

		case 2:

		case 3:
			if(true== BC66LINK_IsTimeout())/*transaction timeout*/
			{
				_trx->status= TIMEOUT_TransactionStatus;
				_trx->txSent= true;
				_trx->rxReceived= true;
				_trx->transactionInProgress= false;
				_trx->transactionCompleted= true;
				_trx->state= 4;
			}
			else
			{
				_trx->status= (SUCCESS_Bc66PhyJobstatus== BC66PHY_GetJobStatus())? SUCCESS_TransactionStatus: ERROR_TransactionStatus;
				_trx->txSent= true;
				_trx->rxReceived= true;
				_trx->transactionInProgress= false;
				_trx->transactionCompleted= true;
				_trx->state= 4;
			}
			break;

		case 4:
			break;

	}
}

void BC66LINK_COAP_Send(void *_param)
{
	BC66LINK_Transaction_t *_trx= (BC66LINK_Transaction_t *)_param;

	switch(_trx->state)
	{
		case 0:
			DIAG_Code(TXRX_ATTEMPT_NbiotDCode, ++config.nbiot.rteTxRxAttemptCount);
			BC66LINK_SetTimeout(_trx->timeout_ms);

		case 1:
			sprintf((char *)pucTxBuffer, "AT"
					"+QCOAPSEND="
					"%d,"/*type*/
					"%d,"/*method/rspCode*/
					"%s,"/*ipAddr*/
					"%d,"/*port*/
					"%d,",/*length*/
					_trx->coap.Send.type,
					_trx->coap.Send.methodRspcode,
					_trx->coap.Send.ipAddr,
					_trx->coap.Send.port,
					_trx->coap.Send.length
					);
			uint32_t _strLen= strlen((char *)pucTxBuffer);
			if(0== _trx->coap.Send.length)
			{
				_strLen--;/*remove the last ','*/
			}
			else
			{
				for(int i= 0; i< _trx->coap.Send.length; i++)
				{
					sprintf((char *)(pucTxBuffer+ _strLen), "%02X", _trx->coap.Send.data[i]);
					_strLen+= 2;
				}
			}
			sprintf((char *)(pucTxBuffer+ _strLen), "\r\n");

			sBC66Link.urc.QCOAPSEND= 0xFF;
			sBC66Link.urc.QCOAPURC.rsp.rspCode= 0xFFFF;
			BC66PHY_TxRxJob(pucTxBuffer, 1, rx_OK, 5, 2);
			_trx->state= 2;
		break;

		case 2:

		case 3:
			if((0== sBC66Link.urc.QCOAPSEND)&& (203== sBC66Link.urc.QCOAPURC.rsp.rspCode))/*lwm2m successfully registered*/
			{
				_trx->status= SUCCESS_TransactionStatus;
				_trx->txSent= true;
				_trx->rxReceived= true;
				_trx->transactionInProgress= false;
				_trx->transactionCompleted= true;
				_trx->state= 4;
			}
			else if((1== sBC66Link.urc.QCOAPSEND)|| ((0xFFFF!= sBC66Link.urc.QCOAPURC.rsp.rspCode)&& (203!= sBC66Link.urc.QCOAPURC.rsp.rspCode)))/*lwm2m successfully registered*/
			{
				_trx->status= ERROR_TransactionStatus;
				_trx->txSent= true;
				_trx->rxReceived= true;
				_trx->transactionInProgress= false;
				_trx->transactionCompleted= true;
				_trx->state= 4;
			}
			else if(true== BC66LINK_IsTimeout())/*transaction timeout*/
			{
				_trx->status= TIMEOUT_TransactionStatus;
				_trx->txSent= true;
				_trx->rxReceived= true;
				_trx->transactionInProgress= false;
				_trx->transactionCompleted= true;
				_trx->state= 4;
			}
			break;

		case 4:
			break;

	}
}

void BC66LINK_COAP_SendStatus(void *_param)
{
	BC66LINK_Transaction_t *_trx= (BC66LINK_Transaction_t *)_param;
	_trx->status= SUCCESS_TransactionStatus;
	_trx->txSent= true;
	_trx->rxReceived= true;
	_trx->transactionInProgress= false;
	_trx->transactionCompleted= true;
}

void BC66LINK_COAP_ConfigCommand(void *_param)
{
	BC66LINK_Transaction_t *_trx= (BC66LINK_Transaction_t *)_param;
	_trx->status= SUCCESS_TransactionStatus;
	_trx->txSent= true;
	_trx->rxReceived= true;
	_trx->transactionInProgress= false;
	_trx->transactionCompleted= true;
}

void BC66LINK_COAP_AliSign(void *_param)
{
	BC66LINK_Transaction_t *_trx= (BC66LINK_Transaction_t *)_param;
	_trx->status= SUCCESS_TransactionStatus;
	_trx->txSent= true;
	_trx->rxReceived= true;
	_trx->transactionInProgress= false;
	_trx->transactionCompleted= true;
}

void BC66LINK_COAP_GKPost(void *_param)/*modification of Send to include GK packet header, footer and encryption*/
{
	BC66LINK_Transaction_t *_trx= (BC66LINK_Transaction_t *)_param;
	static uint8_t packetCounter= 0;
	static uint32_t encIVCounter= 0;
	static uint8_t IV[16];
	static uint16_t totalLen= 0;

	switch(_trx->state)
	{
		case 0:
			DIAG_Code(TXRX_ATTEMPT_NbiotDCode, ++config.nbiot.rteTxRxAttemptCount);
			BC66LINK_SetTimeout(_trx->timeout_ms);

		case 1:
			sBC66Link.status.rssi = 99;
			BC66PHY_TxRxJob("AT+CSQ\r\n", 1, rx_OK, 5, 2);
			_trx->state= 2;
			break;

		case 2:
			sprintf((char *)pucTxBuffer, "AT"
					"+QCOAPOPTION="
					"%d,"
					"%d,"
					"\"%s\""
					"\r\n",
					1,/*ConfigOption.optCount*/
					11,/*ConfigOption.optName= 11 as uri*/
					_trx->coap.GKPost.uri);

			BC66PHY_TxRxJob(pucTxBuffer, 1, rx_OK, 5, 2);
			_trx->state= 3;
			break;

		case 3:
			if(SUCCESS_Bc66PhyJobstatus== BC66PHY_GetJobStatus())
			{
				_trx->state= 4;
			}
			else
			{
				_trx->status= ERROR_TransactionStatus;
				_trx->txSent= false;
				_trx->rxReceived= false;
				_trx->state= 7;
			}
			break;

		case 4:
		{
			totalLen= 30+ 2+ (4* 2)+ ((_trx->coap.GKPost.length+ 2)* 2)+ 2+ 2+ 2;
			totalLen/= 2;
			sprintf((char *)pucTxBuffer, "AT"
					"+QCOAPSEND="
					"%d,"/*type*/
					"%d,"/*method/rspCode*/
					"%s,"/*ipAddr*/
					"%d,"/*port*/
					"%d,",/*length*/
					0,/*CON*/
					2,/*POST*/
					_trx->coap.GKPost.ipAddr,
					_trx->coap.GKPost.port,
					totalLen//_trx->coap.GKPost.length
					);
			uint32_t _strLen= strlen((char *)pucTxBuffer);
    		int j = _strLen;

    		/*append imei*/
			for(int i= 0; i< 15; i++, j+=2)
			{
				sprintf((char *)(pucTxBuffer+ j), "%02X", _trx->coap.GKPost.imei[i]);
			}
			_strLen+= 30;

			/*append packet type*/
			sprintf((char *)(pucTxBuffer+ j), "%02X", _trx->coap.GKPost.packetType);
			j+=2;
			_strLen+= 2;

			/*pre-calculate header checksum*/
			uint16_t _checksum= UTILI_GetChecksum(0x00, (uint8_t *)_trx->coap.GKPost.imei, 15);/*imei checksum*/
			_checksum= UTILI_GetChecksum(_checksum, &(_trx->coap.GKPost.packetType), 1);/*messageCode cheksum*/

			/*simple ctr encryption*/
			encIVCounter++;
			memcpy(IV, _trx->coap.GKPost.imei+ 2, 12); memcpy(IV+ 12, (uint8_t*)(&encIVCounter), 4);/*update IV*/

			_checksum= UTILI_GetChecksum(_checksum, (uint8_t*)(&encIVCounter), 4);
			for(int i= 0; i< 4; i++, j+=2)
			{
				sprintf((char *)(pucTxBuffer+ j), "%02X", ((uint8_t*)(&encIVCounter))[i]);
			}
			_strLen+= (4* 2);

			uint8_t *_tempEncBuf= (uint8_t *)(pucTxBuffer+ j+ 2/*encCrc size*/+ _trx->coap.GKPost.length);/*temporary using last half of buffer(will be overwritten shortly with hex string)*/
			memcpy(_tempEncBuf, _trx->coap.GKPost.data, _trx->coap.GKPost.length);
			uint16_t _encCRC= UTILI_GetChecksum(0x00, _trx->coap.GKPost.data, _trx->coap.GKPost.length);/*append crc before encrypt to check after decrypt*/
			_tempEncBuf[_trx->coap.GKPost.length]= (uint8_t)(_encCRC>> 8);
			_tempEncBuf[_trx->coap.GKPost.length+ 1]= (uint8_t)(_encCRC);

			SECURE_CTR_Transcrypt(2, IV, _tempEncBuf, _trx->coap.GKPost.length+ 2);
			_checksum= UTILI_GetChecksum(_checksum, _tempEncBuf, _trx->coap.GKPost.length+ 2);/*packet checksum*/
			for(int i= 0; i< _trx->coap.GKPost.length+ 2; i++, j+=2)
			{
				sprintf((char *)(pucTxBuffer+ j), "%02X", _tempEncBuf[i]);
			}
			_strLen+= ((_trx->coap.GKPost.length+ 2)* 2);

			/*append packet counter*/
			packetCounter++;
			_checksum= UTILI_GetChecksum(_checksum, &packetCounter, 1);
			sprintf((char *)(pucTxBuffer+ j), "%02X", packetCounter);j+= 2;
			_strLen+= 2;
			/*end append packet counter*/

			/*append checksum*/
			sprintf((char *)(pucTxBuffer+ j), "%02X", (uint8_t)(_checksum>> 8));j+= 2;
			_strLen+= 2;
			sprintf((char *)(pucTxBuffer+ j), "%02X", (uint8_t)(_checksum));j+= 2;
			_strLen+= 2;

			/*append new line*/
			sprintf((char *)(pucTxBuffer+ _strLen), "\r\n");

			sBC66Link.urc.QCOAPSEND= 0xFF;
			sBC66Link.urc.QCOAPURC.rsp.rspCode= 0xFFFF;
			BC66PHY_TxRxJob(pucTxBuffer, 1, rx_OK, 5, 2);
			_trx->state= 5;
		}
		break;

		case 5:

		case 6:
			if(/*(0== sBC66Link.urc.QCOAPSEND)&& */
					(203== sBC66Link.urc.QCOAPURC.rsp.rspCode)/*valid*/
					|| (205== sBC66Link.urc.QCOAPURC.rsp.rspCode)/*content*/
					)
			{
				if(0!= sBC66Link.urc.QCOAPURC.rsp.len)
				{
					uint8_t *_tempBuf= (uint8_t *)sBC66Link.urc.QCOAPURC.rsp.data;
					uint16_t _tempBufLen= sBC66Link.urc.QCOAPURC.rsp.len;
					uint16_t _checksum;
					uint8_t _packetCounter;

					UTILI_HexStringToBytes(_tempBuf, sBC66Link.urc.QCOAPURC.rsp.data, _tempBufLen);/*useback data buf, cos we share tx and rx buffer. don't want to change buffer if no valid rx received*/

					_checksum= MAKEWORD(_tempBuf[_tempBufLen- 2], _tempBuf[_tempBufLen- 1])
							^ UTILI_GetChecksum(0x0000, _tempBuf, _tempBufLen- 2);

					_packetCounter= _tempBuf[_tempBufLen- 3];

					if(_packetCounter!= packetCounter)
					{
						/*sometimes we received previous packet, we ignore and wait again*/
						sBC66Link.urc.QCOAPSEND= 0xFF;
						sBC66Link.urc.QCOAPURC.rsp.rspCode= 0xFFFF;
						/*note: (0== sBC66Link.urc.QCOAPSEND) only comes once though*/
					}
					else if((0x00== _tempBuf[0])&& (0x00== _checksum))
					{
						_tempBuf+= 1;/*offset status*/
						_tempBufLen-= 4;/*remove status byte, 2Bcrc and packet counter*/

						uint8_t _packetEncType= (0x0F& config.nbiot.gkcoap.packetType);/*unused, only support 0x32 packetType*/

						/*simple ctr encryption*/
						SECURE_CTR_Transcrypt(3, IV, _tempBuf, _tempBufLen);/*decrypt*/
						uint16_t _encCRC= MAKEWORD(_tempBuf[_tempBufLen- 2], _tempBuf[_tempBufLen- 1])
												^ UTILI_GetChecksum(0x00, _tempBuf, _tempBufLen- 2);
						if(0x00== _encCRC)
						{
							_tempBufLen-= 2;/*remove _encCRC*/
							_trx->coap.GKPost.rxLength= _tempBufLen;
							memcpy(_trx->coap.GKPost.rxData, _tempBuf, _trx->coap.GKPost.rxLength);
							_trx->status= SUCCESS_TransactionStatus;
							_trx->txSent= true;
							_trx->rxReceived= true;
							_trx->state= 7;
							DBG_Print("#stat:nb__: reply-success >\r\n");
						}
						else
						{
							/*wrong enc checksum*/
							_trx->status= ERROR_TransactionStatus;
							_trx->txSent= true;
							_trx->rxReceived= false;
							_trx->state= 7;
							DBG_Print("#stat:nb__: reply-wrongcrc >\r\n");
						}
					}
					else
					{
						/*wrong enc checksum*/
						_trx->status= ERROR_TransactionStatus;
						_trx->txSent= true;
						_trx->rxReceived= false;
						_trx->state= 7;
						DBG_Print("#stat:nb__: reply-wrongcrc >\r\n");
					}
				}
				else
				{
					_trx->status= ERROR_TransactionStatus;
					_trx->txSent= true;
					_trx->rxReceived= false;
					_trx->state= 7;
					DBG_Print("#stat:nb__: reply-wronglencrc >\r\n");
				}
			}
			else if(/*(1== sBC66Link.urc.QCOAPSEND)|| */((0xFFFF!= sBC66Link.urc.QCOAPURC.rsp.rspCode)&& (203!= sBC66Link.urc.QCOAPURC.rsp.rspCode)))
			{
				_trx->status= ERROR_TransactionStatus;
				_trx->txSent= true;
				_trx->rxReceived= false;
				_trx->state= 7;
			}
			else if(true== BC66LINK_IsTimeout())/*transaction timeout*/
			{
				_trx->status= TIMEOUT_TransactionStatus;
				_trx->txSent= true;
				_trx->rxReceived= false;
				_trx->state= 7;
			}
			break;

		case 7:
			_trx->transactionInProgress= false;
			_trx->transactionCompleted= true;
			break;
	}
}

void BC66LINK_LWM2M_Configure(void *_param)
{
	BC66LINK_Transaction_t *_trx= (BC66LINK_Transaction_t *)_param;

	switch(_trx->state)
	{
		case 0:
			BC66LINK_SetTimeout(_trx->timeout_ms);

//		case 1:
//			BC66PHY_TxRxJob("AT+QLWDELOBJ=3303\r\n", 1, rx_OK, 5, 2);
//			_trx->state= 2;
//			break;
//
//		case 2:
//			BC66PHY_TxRxJob("AT+QLWDELOBJ=10266\r\n", 1, rx_OK, 5, 2);
//			_trx->state= 3;
//			break;
//
//		case 3:
//			BC66PHY_TxRxJob("AT+QLWDELOBJ=10278\r\n", 1, rx_OK, 5, 2);
//			_trx->state= 4;
//			break;
//
//		case 4:
//			BC66PHY_TxRxJob("AT+QLWDELOBJ=10376\r\n", 1, rx_OK, 5, 2);
//			_trx->state= 5;
//			break;
//
//		case 5:
//			BC66PHY_TxRxJob("AT+QLWDELOBJ=10377\r\n", 1, rx_OK, 5, 2);
//			_trx->state= 6;
//			break;
//
//		case 6:
//			BC66PHY_TxRxJob("AT+QLWDELOBJ=9\r\n", 1, rx_OK, 5, 2);
//			_trx->state= 20;
//			break;
		case 20:
			BC66PHY_TxRxJob("AT+QLWCFG?\r\n", 1, rx_OK, 5, 2);
			_trx->state= 21;
			break;

		case 21:
			if(PSK_Bc66LinkLwm2mSecurityMode== _trx->lwm2m.Configure.securityMode)
			{
				sprintf((char *)pucTxBuffer, "AT"
						"+QLWCONFIG=%d,"/*enableBootstrap*/
						"\"%s\",\"%d\","/*serverIP, port*/
						"\"%s\","		/*endpointName*/
						"%d,"			/*lifetime*/
						"%d,"			/*securityMode*/
						"\"%s\","		/*pskId*/
						"\"%s\""		/*psk*/
						"\r\n",
						(false== _trx->lwm2m.Configure.enableBootstrap)? 0: 1,
						_trx->lwm2m.Configure.serverIP, _trx->lwm2m.Configure.serverPort,
						_trx->lwm2m.Configure.endpointName,
						_trx->lwm2m.Configure.lifetime,
						_trx->lwm2m.Configure.securityMode,
						_trx->lwm2m.Configure.pskId,
						_trx->lwm2m.Configure.psk
						);
			}
			else
			{
				sprintf((char *)pucTxBuffer, "AT"
						"+QLWCONFIG=%d,"/*enableBootstrap*/
						"\"%s\",\"%d\","/*serverIP, port*/
						"\"%s\","		/*endpointName*/
						"%d,"			/*lifetime*/
						"%d"			/*securityMode*/
						"\r\n",
						(false== _trx->lwm2m.Configure.enableBootstrap)? 0: 1,
						_trx->lwm2m.Configure.serverIP, _trx->lwm2m.Configure.serverPort,
						_trx->lwm2m.Configure.endpointName,
						_trx->lwm2m.Configure.lifetime,
						_trx->lwm2m.Configure.securityMode
						);
			}

			BC66PHY_TxRxJob(pucTxBuffer, 1, rx_OK, 5, 2);
			_trx->state= 22;
		break;

		case 22:
			if(SUCCESS_Bc66PhyJobstatus== BC66PHY_GetJobStatus())
			{
				_trx->status= SUCCESS_TransactionStatus;
				_trx->txSent= true;
				_trx->rxReceived= true;
				_trx->transactionInProgress= false;
				_trx->transactionCompleted= true;
				_trx->state= 23;
			}
			else if(true== BC66LINK_IsTimeout())/*transaction timeout*/
			{
				_trx->status= TIMEOUT_TransactionStatus;
				_trx->txSent= true;
				_trx->rxReceived= true;
				_trx->transactionInProgress= false;
				_trx->transactionCompleted= true;
				//config.nbiot.transmitFailed++;
				_trx->state= 23;
			}
			break;

		case 23:
			break;

	}
}

void BC66LINK_LWM2M_Register(void *_param)
{
	BC66LINK_Transaction_t *_trx= (BC66LINK_Transaction_t *)_param;

	switch(_trx->state)
	{
		case 0:
			DIAG_Code(TXRX_ATTEMPT_NbiotDCode, ++config.nbiot.rteTxRxAttemptCount);
			BC66LINK_SetTimeout(_trx->timeout_ms);

		case 1:
			sBC66Link.urc.QLWREG= 0xFF;/*unset the indication of registration*/
			BC66PHY_TxRxJob("AT+QLWREG\r\n", 1, rx_OK, 5, 2);
			_trx->state= 2;
			break;

		case 2:
			if(0== sBC66Link.urc.QLWREG)/*lwm2m successfully registered*/
			{
				_trx->state= 3;
			}
			else if(1== sBC66Link.urc.QLWREG)/*lwm2m failed to register*/
			{
				_trx->status= ERROR_TransactionStatus;
				_trx->txSent= true;
				_trx->rxReceived= true;
				//_trx->transactionInProgress= false;
				//_trx->transactionCompleted= true;
				//config.nbiot.transmitFailed++;
				_trx->state= 4;
			}
			else if(true== BC66LINK_IsTimeout())/*transaction timeout*/
			{
				_trx->status= TIMEOUT_TransactionStatus;
				_trx->txSent= true;
				_trx->rxReceived= true;
				//_trx->transactionInProgress= false;
				//_trx->transactionCompleted= true;
				//config.nbiot.transmitFailed++;
				_trx->state= 4;
			}
			break;

		case 3:
			BC66PHY_TxRxJob("AT+QLWUPDATE=1,1\r\n", 1, rx_OK, 5, 1);
			_trx->status= SUCCESS_TransactionStatus;
			_trx->txSent= true;
			_trx->rxReceived= true;
			//_trx->transactionInProgress= false;
			//_trx->transactionCompleted= true;
			_trx->state= 4;
			break;

		case 4:
		case 5:
		case 6:
		case 7:
			BC66PHY_TxRxJob("AT+QISENDEX=0,\"00\",1\r\n", 1, rx_OK, 5, 2);
			_trx->state= 8;
			break;

		case 8:
			BC66PHY_TxRxJob("AT+QENG=0\r\n", 1, rx_OK, 5, 2);
			_trx->state= 9;
			break;

		case 9:
			BC66PHY_TxRxJob("AT+QENG=1\r\n", 1, rx_OK, 5, 2);
			_trx->state= 10;
			break;

		case 10:
			BC66PHY_TxRxJob("AT+QENG=2\r\n", 1, rx_OK, 5, 2);
			_trx->state= 11;
			break;

		case 11:
			BC66PHY_TxRxJob("AT+QENG=3\r\n", 1, rx_OK, 5, 2);
			_trx->state= 12;
			break;

		case 12:
			_trx->transactionInProgress= false;
			_trx->transactionCompleted= true;
			break;

	}
}

void BC66LINK_LWM2M_Update(void *_param)
{
	BC66LINK_Transaction_t *_trx= (BC66LINK_Transaction_t *)_param;
	_trx->status= SUCCESS_TransactionStatus;
	_trx->txSent= true;
	_trx->rxReceived= true;
	_trx->transactionInProgress= false;
	_trx->transactionCompleted= true;
}

void BC66LINK_LWM2M_Deregister(void *_param)
{
	BC66LINK_Transaction_t *_trx= (BC66LINK_Transaction_t *)_param;

	switch(_trx->state)
	{
		case 0:
			DIAG_Code(TXRX_ATTEMPT_NbiotDCode, ++config.nbiot.rteTxRxAttemptCount);
			BC66LINK_SetTimeout(_trx->timeout_ms);

		case 1:
			sprintf((char *)pucTxBuffer, "AT+QLWDEREG"
					"\r\n"
					);

			sBC66Link.urc.QLWDEREG= 0xFF;
			sBC66Link.status.cmeErrorReceived= false;
			sBC66Link.status.cmeErrorType= 0;
			BC66PHY_TxRxJob(pucTxBuffer, 1, rx_OK, 5, 2);
			_trx->state= 2;
		break;

		case 2:
			if(((true== sBC66Link.status.cmeErrorReceived)&& (4== sBC66Link.status.cmeErrorType)) /*not register error*/
				||(0== sBC66Link.urc.QLWDEREG))/*lwm2m successfully de-registered*/
			{
				/*we need some delay before we can reregister again*/
				BC66PHY_PauseJob_s(1);/*emulate 1s delay*/
				_trx->state= 3;
			}
			else if(1== sBC66Link.urc.QLWDEREG)/*lwm2m failed to de-register*/
			{
				_trx->status= ERROR_TransactionStatus;
				_trx->txSent= true;
				_trx->rxReceived= true;
				_trx->transactionInProgress= false;
				_trx->transactionCompleted= true;
				//config.nbiot.transmitFailed++;
				_trx->state= 4;
			}
			else if(true== BC66LINK_IsTimeout())/*transaction timeout*/
			{
				_trx->status= TIMEOUT_TransactionStatus;
				_trx->txSent= true;
				_trx->rxReceived= true;
				_trx->transactionInProgress= false;
				_trx->transactionCompleted= true;
				//config.nbiot.transmitFailed++;
				_trx->state= 4;
			}
			break;

		case 3:
			_trx->status= SUCCESS_TransactionStatus;
			_trx->txSent= true;
			_trx->rxReceived= true;
			_trx->transactionInProgress= false;
			_trx->transactionCompleted= true;
			_trx->state= 4;
			break;

		case 4:
			break;

	}
}

void BC66LINK_LWM2M_AddObject(void *_param)
{
	BC66LINK_Transaction_t *_trx= (BC66LINK_Transaction_t *)_param;

	switch(_trx->state)
	{
		case 0:
			BC66LINK_SetTimeout(_trx->timeout_ms);

		case 1:/*delete first cos we always change object definition*/
			/*commented cos cannot delete specific instance, stoopid*/
//			sprintf((char *)pucTxBuffer, "AT"
//					"+QLWDELOBJ=%d"/*objectId*/
//					"\r\n",
//					_trx->lwm2m.AddObject.objectId
//					);
//			BC66PHY_TxRxJob(pucTxBuffer, 1, rx_OK, 5, 2);
//			_trx->state= 2;
//			break;

		case 2:
			sprintf((char *)pucTxBuffer, "AT"
					"+QLWADDOBJ=%d,"/*objectId*/
					"%d,"			/*instanceId*/
					"%d",			/*noOfResource*/
					_trx->lwm2m.AddObject.objectId,
					_trx->lwm2m.AddObject.instanceId,
					_trx->lwm2m.AddObject.noOfResource
					);
			uint32_t _strLen= strlen((char *)pucTxBuffer);
			for(int i= 0; i<_trx->lwm2m.AddObject.noOfResource; i++)
			{
				sprintf((char *)(pucTxBuffer+ _strLen), ",%d", _trx->lwm2m.AddObject.resourceId[i]);
				_strLen= strlen((char *)pucTxBuffer);
			}
			sprintf((char *)(pucTxBuffer+ _strLen), "\r\n");

			BC66PHY_TxRxJob(pucTxBuffer, 1, rx_OK, 5, 2);
			_trx->state= 3;
		break;

		case 3:
			sBC66Link.urc.QLWADDOBJCount= 0;
			BC66PHY_TxRxJob("AT+QLWADDOBJ?\r\n", 1, rx_OK, 5, 2);
			_trx->state= 4;
			break;

		case 4:
			for(int i= 0; i< sBC66Link.urc.QLWADDOBJCount; i++)
			{
				if(_trx->lwm2m.AddObject.objectId== sBC66Link.urc.QLWADDOBJ[i])/*successfully added*/
				{
					_trx->status= SUCCESS_TransactionStatus;
					_trx->txSent= true;
					_trx->rxReceived= true;
					_trx->transactionInProgress= false;
					_trx->transactionCompleted= true;
					_trx->state= 5;
					break;
				}
			}

			if(true== BC66LINK_IsTimeout())/*transaction timeout*/
			{
				_trx->status= TIMEOUT_TransactionStatus;
				_trx->txSent= true;
				_trx->rxReceived= true;
				_trx->transactionInProgress= false;
				_trx->transactionCompleted= true;
				//config.nbiot.transmitFailed++;
				_trx->state= 5;
			}
			break;

		case 5:
			break;

	}
}

void BC66LINK_LWM2M_DeleteObject(void *_param)
{
	BC66LINK_Transaction_t *_trx= (BC66LINK_Transaction_t *)_param;
	_trx->status= SUCCESS_TransactionStatus;
	_trx->txSent= true;
	_trx->rxReceived= true;
	_trx->transactionInProgress= false;
	_trx->transactionCompleted= true;
}

void BC66LINK_LWM2M_WriteResponse(void *_param)
{
	BC66LINK_Transaction_t *_trx= (BC66LINK_Transaction_t *)_param;

	switch(_trx->state)
	{
		case 0:
			DIAG_Code(TXRX_ATTEMPT_NbiotDCode, ++config.nbiot.rteTxRxAttemptCount);
			BC66LINK_SetTimeout(_trx->timeout_ms);

		case 1:
			sprintf((char *)pucTxBuffer, "AT+QLWWRRSP="
					"%d,"/*messageId*/
					"%d,"			/*result*/
					"\r\n",
					_trx->lwm2m.WriteResponse.messageId,
					(uint8_t)_trx->lwm2m.WriteResponse.result
					);

			sBC66Link.urc.QLWWRRSP= 0xFF;
			sBC66Link.status.cmeErrorReceived= false;
			sBC66Link.status.cmeErrorType= 0;
			BC66PHY_TxRxJob(pucTxBuffer, 1, rx_OK, 5, 2);
			_trx->state= 2;
		break;

		case 2:

		case 3:
			if((WRITE_RESPONSE_Bc66LinkLwm2m== _trx->lwm2mType)&& (0== sBC66Link.urc.QLWWRRSP))
			{
				_trx->status= SUCCESS_TransactionStatus;
				_trx->txSent= true;
				_trx->rxReceived= true;
				_trx->transactionInProgress= false;
				_trx->transactionCompleted= true;
				_trx->state= 4;
			}
			else if((true== sBC66Link.status.cmeErrorReceived)&& (3== sBC66Link.status.cmeErrorType)) /*parameter value error*/
			{
				_trx->status= ERROR_TransactionStatus;
				_trx->txSent= true;
				_trx->rxReceived= true;
				_trx->transactionInProgress= false;
				_trx->transactionCompleted= true;
				//config.nbiot.transmitFailed++;
				_trx->state= 4;
			}
			else if(true== BC66LINK_IsTimeout())/*transaction timeout*/
			{
				_trx->status= TIMEOUT_TransactionStatus;
				_trx->txSent= true;
				_trx->rxReceived= true;
				_trx->transactionInProgress= false;
				_trx->transactionCompleted= true;
				//config.nbiot.transmitFailed++;
				_trx->state= 4;
			}
			break;

		case 4:
			break;

	}
}

void BC66LINK_LWM2M_ReadResponse(void *_param)
{
	BC66LINK_Transaction_t *_trx= (BC66LINK_Transaction_t *)_param;

	switch(_trx->state)
	{
		case 0:
			DIAG_Code(TXRX_ATTEMPT_NbiotDCode, ++config.nbiot.rteTxRxAttemptCount);
			BC66LINK_SetTimeout(_trx->timeout_ms);

		case 1:
			sprintf((char *)pucTxBuffer, "AT+QLWRDRSP="
					"%d,"/*messageId*/
					"%d,"			/*result*/
					"%d,"			/*objectId*/
					"%d,"			/*instanceId*/
					"%d,"			/*resourceId*/
					"%d,"			/*valueType*/
					"%d,"			/*len*/
					"%s,"			/*value*/
					"%d"			/*index*/
					"\r\n",
					_trx->lwm2m.ReadResponse.messageId,
					(uint8_t)_trx->lwm2m.ReadResponse.result,
					_trx->lwm2m.ReadResponse.objectId,
					_trx->lwm2m.ReadResponse.instanceId,
					_trx->lwm2m.ReadResponse.resourceId,
					_trx->lwm2m.ReadResponse.valueType,
					_trx->lwm2m.ReadResponse.len,
					_trx->lwm2m.ReadResponse.value,
					_trx->lwm2m.ReadResponse.index
					);

			sBC66Link.urc.QLWRDRSP= 0xFF;
			sBC66Link.status.cmeErrorReceived= false;
			sBC66Link.status.cmeErrorType= 0;
			BC66PHY_TxRxJob(pucTxBuffer, 1, rx_OK, 5, 2);
			_trx->state= 2;
		break;

		case 2:

		case 3:
			if(0!= _trx->lwm2m.ReadResponse.index)/*not the last transaction, thus cannot expect QLWRDRSP urc.*/
			{
				_trx->status= SUCCESS_TransactionStatus;
				_trx->txSent= true;
				_trx->rxReceived= true;
				_trx->transactionInProgress= false;
				_trx->transactionCompleted= true;
				_trx->state= 4;
			}
			else if((READ_RESPONSE_Bc66LinkLwm2m== _trx->lwm2mType)&& (0== sBC66Link.urc.QLWRDRSP))
			{
				_trx->status= SUCCESS_TransactionStatus;
				_trx->txSent= true;
				_trx->rxReceived= true;
				_trx->transactionInProgress= false;
				_trx->transactionCompleted= true;
				_trx->state= 4;
			}
			else if((true== sBC66Link.status.cmeErrorReceived)&& (3== sBC66Link.status.cmeErrorType)) /*parameter value error*/
			{
				_trx->status= ERROR_TransactionStatus;
				_trx->txSent= true;
				_trx->rxReceived= true;
				_trx->transactionInProgress= false;
				_trx->transactionCompleted= true;
				//config.nbiot.transmitFailed++;
				_trx->state= 4;
			}
			else if(true== BC66LINK_IsTimeout())/*transaction timeout*/
			{
				_trx->status= TIMEOUT_TransactionStatus;
				_trx->txSent= true;
				_trx->rxReceived= true;
				_trx->transactionInProgress= false;
				_trx->transactionCompleted= true;
				//config.nbiot.transmitFailed++;
				_trx->state= 4;
			}
			break;

		case 4:
			break;

	}
}

void BC66LINK_LWM2M_ExecuteResponse(void *_param)
{
	BC66LINK_Transaction_t *_trx= (BC66LINK_Transaction_t *)_param;

	switch(_trx->state)
	{
		case 0:
			DIAG_Code(TXRX_ATTEMPT_NbiotDCode, ++config.nbiot.rteTxRxAttemptCount);
			BC66LINK_SetTimeout(_trx->timeout_ms);

		case 1:
			sprintf((char *)pucTxBuffer, "AT+QLWEXERSP="
					"%d,"/*messageId*/
					"%d,"/*result*/
					"\r\n",
					_trx->lwm2m.ExecuteResponse.messageId,
					(uint8_t)_trx->lwm2m.ExecuteResponse.result
					);

			sBC66Link.urc.QLWEXERSP= 0xFF;
			sBC66Link.status.cmeErrorReceived= false;
			sBC66Link.status.cmeErrorType= 0;
			BC66PHY_TxRxJob(pucTxBuffer, 1, rx_OK, 5, 2);
			_trx->state= 2;
		break;

		case 2:

		case 3:
			if((EXECUTE_RESPONSE_Bc66LinkLwm2m== _trx->lwm2mType)&& (0== sBC66Link.urc.QLWEXERSP))
			{
				_trx->status= SUCCESS_TransactionStatus;
				_trx->txSent= true;
				_trx->rxReceived= true;
				_trx->transactionInProgress= false;
				_trx->transactionCompleted= true;
				_trx->state= 4;
			}
			else if((true== sBC66Link.status.cmeErrorReceived)&& (3== sBC66Link.status.cmeErrorType)) /*parameter value error*/
			{
				_trx->status= ERROR_TransactionStatus;
				_trx->txSent= true;
				_trx->rxReceived= true;
				_trx->transactionInProgress= false;
				_trx->transactionCompleted= true;
				//config.nbiot.transmitFailed++;
				_trx->state= 4;
			}
			else if(true== BC66LINK_IsTimeout())/*transaction timeout*/
			{
				_trx->status= TIMEOUT_TransactionStatus;
				_trx->txSent= true;
				_trx->rxReceived= true;
				_trx->transactionInProgress= false;
				_trx->transactionCompleted= true;
				//config.nbiot.transmitFailed++;
				_trx->state= 4;
			}
			break;

		case 4:
			break;

	}
}

void BC66LINK_LWM2M_ObserveResponse(void *_param)
{
	BC66LINK_Transaction_t *_trx= (BC66LINK_Transaction_t *)_param;

	switch(_trx->state)
	{
		case 0:
			DIAG_Code(TXRX_ATTEMPT_NbiotDCode, ++config.nbiot.rteTxRxAttemptCount);
			BC66LINK_SetTimeout(_trx->timeout_ms);

		case 1:
			sprintf((char *)pucTxBuffer, "AT+QLWOBSRSP="
					"%d,"/*messageId*/
					"%d,"			/*result*/
					"%d,"			/*objectId*/
					"%d,"			/*instanceId*/
					"%d,"			/*resourceId*/
					"%d,"			/*valueType*/
					"%d,"			/*len*/
					"%s,"			/*value*/
					"%d"			/*index*/
					"\r\n",
					_trx->lwm2m.ReadResponse.messageId,
					(uint8_t)_trx->lwm2m.ReadResponse.result,
					_trx->lwm2m.ReadResponse.objectId,
					_trx->lwm2m.ReadResponse.instanceId,
					_trx->lwm2m.ReadResponse.resourceId,
					_trx->lwm2m.ReadResponse.valueType,
					_trx->lwm2m.ReadResponse.len,
					_trx->lwm2m.ReadResponse.value,
					_trx->lwm2m.ReadResponse.index
					);

			sBC66Link.urc.QLWOBSRSP= 0xFF;
			sBC66Link.status.cmeErrorReceived= false;
			sBC66Link.status.cmeErrorType= 0;
			BC66PHY_TxRxJob(pucTxBuffer, 1, rx_OK, 5, 2);
			_trx->state= 2;
		break;

		case 2:

		case 3:
			if(0!= _trx->lwm2m.ReadResponse.index)/*not the last transaction, thus cannot expect QLWRDRSP urc.*/
			{
				_trx->status= SUCCESS_TransactionStatus;
				_trx->txSent= true;
				_trx->rxReceived= true;
				_trx->transactionInProgress= false;
				_trx->transactionCompleted= true;
				_trx->state= 4;
			}
			else if((OBSERVE_RESPONSE_Bc66LinkLwm2m== _trx->lwm2mType)&& (0== sBC66Link.urc.QLWOBSRSP))
			{
				_trx->status= SUCCESS_TransactionStatus;
				_trx->txSent= true;
				_trx->rxReceived= true;
				_trx->transactionInProgress= false;
				_trx->transactionCompleted= true;
				_trx->state= 4;
			}
			else if((true== sBC66Link.status.cmeErrorReceived)&& (3== sBC66Link.status.cmeErrorType)) /*parameter value error*/
			{
				_trx->status= ERROR_TransactionStatus;
				_trx->txSent= true;
				_trx->rxReceived= true;
				_trx->transactionInProgress= false;
				_trx->transactionCompleted= true;
				//config.nbiot.transmitFailed++;
				_trx->state= 4;
			}
			else if(true== BC66LINK_IsTimeout())/*transaction timeout*/
			{
				_trx->status= TIMEOUT_TransactionStatus;
				_trx->txSent= true;
				_trx->rxReceived= true;
				_trx->transactionInProgress= false;
				_trx->transactionCompleted= true;
				//config.nbiot.transmitFailed++;
				_trx->state= 4;
			}
			break;

		case 4:
			break;

	}
}

void BC66LINK_LWM2M_Notify(void *_param)
{
	BC66LINK_Transaction_t *_trx= (BC66LINK_Transaction_t *)_param;

	switch(_trx->state)
	{
		case 0:
			DIAG_Code(TXRX_ATTEMPT_NbiotDCode, ++config.nbiot.rteTxRxAttemptCount);
			BC66LINK_SetTimeout(_trx->timeout_ms);

//		case 1:
//			BC66PHY_TxRxJob("AT+QLWUPDATE=1,0\r\n", 1, rx_OK, 5, 1);
//			_trx->state= 2;
//			break;

		case 2:
			sprintf((char *)pucTxBuffer, "AT+QLWNOTIFY="
					"%d,"			/*objectId*/
					"%d,"			/*instanceId*/
					"%d,"			/*resourceId*/
					"%d,"			/*valueType*/
					"%d,"			/*len*/
					"%s,"			/*value*/
					"%d,"			/*index*/
					"%d,"			/*ack*/
					"%d"			/*raiFlag*/
					"\r\n",
					_trx->lwm2m.Notify.objectId,
					_trx->lwm2m.Notify.instanceId,
					_trx->lwm2m.Notify.resourceId,
					_trx->lwm2m.Notify.valueType,
					_trx->lwm2m.Notify.len,
					_trx->lwm2m.Notify.value,
					_trx->lwm2m.Notify.index,
					_trx->lwm2m.Notify.ack,
					_trx->lwm2m.Notify.raiFlag
					);

			sBC66Link.urc.QLWNOTIFY= 0xFF;
			sBC66Link.status.cmeErrorReceived= false;
			sBC66Link.status.cmeErrorType= 0;
			sBC66Link.urc.QLWURC.report_ack= false;
			sBC66Link.urc.QLWURC.report_ack_status= 0xFF;
			BC66PHY_TxRxJob(pucTxBuffer, 1, rx_OK, 20, 1);
			_trx->state= 3;
		break;

		case 3:

		case 4:
			if(
					((0== _trx->lwm2m.Notify.ack)&& (0== sBC66Link.urc.QLWNOTIFY)) ||
					((1== _trx->lwm2m.Notify.ack)&& (0== sBC66Link.urc.QLWNOTIFY)&& (true== sBC66Link.urc.QLWURC.report_ack)&& (0== sBC66Link.urc.QLWURC.report_ack_status)))
			{
				_trx->status= SUCCESS_TransactionStatus;
				_trx->txSent= true;
				_trx->rxReceived= true;
				_trx->transactionInProgress= false;
				_trx->transactionCompleted= true;
				_trx->lwm2m.Notify.ackStatus= sBC66Link.urc.QLWURC.report_ack_status;
				_trx->state= 5;
			}
			else if((1== sBC66Link.urc.QLWNOTIFY)
					|| ((true== sBC66Link.status.cmeErrorReceived)&& (3== sBC66Link.status.cmeErrorType))/*parameter value error*/
					|| ((true== sBC66Link.urc.QLWURC.report_ack)&& (0!= sBC66Link.urc.QLWURC.report_ack_status))
					)
			{
				_trx->status= ERROR_TransactionStatus;
				_trx->txSent= true;
				_trx->rxReceived= true;
				_trx->transactionInProgress= false;
				_trx->transactionCompleted= true;
				_trx->lwm2m.Notify.ackStatus= sBC66Link.urc.QLWURC.report_ack_status;
				//config.nbiot.transmitFailed++;
				_trx->state= 5;
			}
			else if(true== BC66LINK_IsTimeout())/*transaction timeout*/
			{
				_trx->status= TIMEOUT_TransactionStatus;
				_trx->txSent= true;
				_trx->rxReceived= true;
				_trx->transactionInProgress= false;
				_trx->transactionCompleted= true;
				_trx->lwm2m.Notify.ackStatus= sBC66Link.urc.QLWURC.report_ack_status;
				//config.nbiot.transmitFailed++;
				_trx->state= 5;
			}
			break;

		case 5:
			break;

	}
}

void BC66LINK_LWM2M_ReadData(void *_param)
{
	BC66LINK_Transaction_t *_trx= (BC66LINK_Transaction_t *)_param;
	_trx->status= SUCCESS_TransactionStatus;
	_trx->txSent= true;
	_trx->rxReceived= true;
	_trx->transactionInProgress= false;
	_trx->transactionCompleted= true;
}

void BC66LINK_LWM2M_Status(void *_param)
{
	BC66LINK_Transaction_t *_trx= (BC66LINK_Transaction_t *)_param;
	_trx->status= SUCCESS_TransactionStatus;
	_trx->txSent= true;
	_trx->rxReceived= true;
	_trx->transactionInProgress= false;
	_trx->transactionCompleted= true;
}

uint8_t BC66LINK_TaskState(void)
{
	SYS_TaskState_t _taskState=
			((0!= BC66LINK_QueueDepth())&& (sBC66Link.state!= PROCESS_REQUEST_Bc66LinkState))? /**/
			RUN_TaskState: SLEEP_TaskState;

	return (_taskState| BC66PHY_TaskState());
}

