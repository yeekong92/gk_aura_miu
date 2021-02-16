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
#include "batterysensor.h"

static void BC66LINK_SetTimeout(uint16_t _seconds);
static bool BC66LINK_IsTimeout(void);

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
__IO char pucBuffer[BC66LINK_CFG_BUF_SIZE];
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
const char *rx_EchoOK[]=		{"ATOK"};/*echo like "AT+IPR=115200"+"OK" will get reduced to "ATOK" cos "+IPR=115200" is treated as URCMsg*/
const char *rx_OK[]= 			{"OK", "OK", "OK", "OK", "OK", "OK"};
const char *socket_OK[]= 		{"0", "OK"};
const char *socketRx_OK[]= 		{"0,0", "OK"};
//const char *rx_NUESTATS[]= 		{"NUESTATS: \"CELL\"", "OK"};
const char *rx_CIMI[]= 			{NULL, "OK"};
const char *rx_CGMR[]= 			{NULL, "OK"};

static void BC66LINK_SetTimeout(uint16_t _seconds)
{
	if(0!= _seconds)
	{
		MGT_Sleep(BC66_Link_TaskId, _seconds* 1000);
	}
}

static bool BC66LINK_IsTimeout(void)
{
	return (true== MGT_IsAwake(BC66_Link_TaskId));
}

uint8_t BC66LINK_QueueDepth(void)
{
	return ucTrxQueueDepth;
}

ErrorStatus BC66LINK_Enqueue(BC66LINK_Transaction_t *_trx)
{
	if(BC66LINK_CFG_MAX_TRX_QUEUE!= ucTrxQueueDepth)
	{
		_trx->transactionInProgress= false;
		_trx->transactionCompleted= false;
		_trx->txSent= false;
		_trx->rxReceived= false;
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
		ucTrxQueueDepth--;
		ucTrxDequeueIndex= (ucTrxDequeueIndex+ 1)% BC66LINK_CFG_MAX_TRX_QUEUE;
	}
	return _trx;
}

void BC66LINK_StatusInit(void)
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
	BC66PHY_PowerState(BC66PHY_POWER_DISABLED);
	BC66PHY_PowerSignalPin(0);
	BC66PHY_ResetPin(0);

	BC66LINK_StatusInit();
}

void BC66LINK_Enable(bool _enable)
{
	sBC66Link.enable= _enable;
}

bool BC66LINK_IsEnable(void)
{
	return sBC66Link.enable;
}

bool BC66LINK_NetworkIsAvailable(void)
{
	return ((99!= sBC66Link.status.rssi)&& (0!= sBC66Link.status.rssi))? true: false;
}

bool BC66LINK_NetworkIsRegistered(void)
{
	return (
			(
				(Network_Registered_Home== sBC66Link.status.cereg.regStatus)
				|| (Network_Registered_Roaming== sBC66Link.status.cereg.regStatus)
			)
			&&(true== BC66LINK_NetworkIsAvailable())
			)? true: false;
}

bool BC66LINK_TransmissionIsReady(void)
{
	return (
			(WAIT_FOR_REQUEST_STATE== sBC66Link.state)
			&&(true== BC66LINK_NetworkIsRegistered())
			)? true: false;
}

bool BC66LINK_IsInBackOff(void)
{
	return false;
}

void BC66LINK_SaveContext(void)
{

}

void BC66LINK_Task(void)
{
	static uint32_t _baudrateToSet= BC66LINK_CFG_DFT_BAUDRATE;
	static bool _fwu= false;
	if(true== _fwu){_baudrateToSet= 115200;}

	BC66PHY_Job();
	BC66HANDLER_URC(&sBC66Link);//or put b4 and after to increase redundancy
	BC66HANDLER_Reset(&sBC66Link);

	if(BC66PHY_STATUS_BUSY== BC66PHY_GetJobStatus())
	{
		return;
	}

	switch(sBC66Link.state)
	{
		case RESET_STATE:
			BC66LINK_StatusInit();
			BC66PHY_PrepareRx();//receive interrupt
			BC66PHY_PowerUp();
			BC66PHY_Power_EnterPSM();/*turn of dc-dc converter*/
			BC66PHY_Reset();
			MGT_Delay(500);/*ignore startup message cos it might be in different baudrate*/
			//BC66PHY_TxRxJob(NULL, 0, NULL, 0, 0);/*to prevent task from sleep when we are moving to next case.*/
			sBC66Link.state= 0;
			break;

		case 0:
			BC66PHY_Job();/*just place this here to empty queue from POR rubbish*/
			if(9600== _baudrateToSet)
			{
				BC66PHY_TxRxJob("AT+IPR=9600\r\n", 1, rx_EchoOK, 2, 1);
			}
			else if(115200== _baudrateToSet)
			{
				BC66PHY_TxRxJob("AT+IPR=115200\r\n", 1, rx_EchoOK, 2, 1);
			}
			sBC66Link.state= 1;
			break;

		case 1:
			if(BC66PHY_STATUS_SUCCESS!= BC66PHY_GetJobStatus())
			{
				if(9600== LPUART1_GetBaudrate())
				{
					BC66PHY_InitBaudrate(115200);
				}
				else if(115200== LPUART1_GetBaudrate())
				{
					BC66PHY_InitBaudrate(9600);
				}
				sBC66Link.state= RESET_STATE;
			}
			else
			{
				if(_baudrateToSet!= LPUART1_GetBaudrate())
				{
					BC66PHY_InitBaudrate(_baudrateToSet);
				}
				MGT_Delay(300);/*need some delay for baud change i guess*/
				BC66PHY_TxRxJob("ATE0\r\n", 2, rx_EchoATE0, 5, 2);/*disable echo*/
				sBC66Link.state= 0xFF01;
			}
			break;

		case 0xFF01:
			BC66PHY_TxRxJob("AT+CMEE=2\r\n", 1, rx_OK, 5, 2);/*enable +CMEE URC and use numeric values*/
			sBC66Link.state= 2;
			break;

		case 2:
			BC66PHY_TxRxJob2("ATI\r\n", 4, rx_ATI, 5, 2, (char *)sBC66Link.BC66Info);/*Display Product Identification Information*/
			sBC66Link.state= 3;
			break;

		case 3:
			BC66PHY_TxRxJob("AT+CGSN=1\r\n", 1, rx_OK, 5, 2);/*get product serial number*/
			sBC66Link.state= 4;
			break;

		case 4:
			BC66PHY_TxRxJob("AT+CFUN=0,1\r\n", 1, rx_OK, 5, 2);/*set minimum functionality after subsequent reset*/
			BC66PHY_Power_EnterPSM();
			sBC66Link.state= 5;
			break;

		case 5:
			tfp_sprintf((char *)pucBuffer, "AT+QCGDEFCONT=\"IP\",\"%s\"\r\n", config.info.apn);/*set APN*/
			BC66PHY_TxRxJob(pucBuffer, 1, rx_OK, 5, 2);
			sBC66Link.state= 0xFF05;

		case 0xFF05:
			BC66PHY_TxRxJob("AT+QBANDSL=1,3,8,5,20\r\n", 1, rx_OK, 5, 2);/*Set B8,B5 and B20 as the preferred bands to be searched.*/
			//BC66PHY_TxRxJob("AT+QBANDSL=1,1,8\r\n", 1, rx_OK, 5, 2);/*Set B8bas the preferred band to be searched.*/
			sBC66Link.state= 6;
			break;

		case 6:
			BC66PHY_TxRxJob("AT+QRST=1\r\n", 1, rx_reset, 5, 2);/*reset*/
			sBC66Link.state= 7;
			break;

		case 7:
			BC66PHY_TxRxJob(NULL, 5, rx_OK, 3, 0);/*emulate delay after reset*/
			sBC66Link.state= 8;
			break;

		case 8:
			BC66PHY_Job();/*just place this here to empty queue from POR rubbish*/
			BC66PHY_TxRxJob("ATE0\r\n", 2, rx_EchoOK, 5, 2);/*disable echo*/
			sBC66Link.state= 0xFF08;
			break;

		case 0xFF08:
			BC66PHY_TxRxJob("AT+CMEE=2\r\n", 1, rx_OK, 5, 2);/*enable +CMEE URC and use numeric values*/
			sBC66Link.state= 9;
			break;

		case 9:
			BC66PHY_TxRxJob("AT+QLEDMODE=1\r\n", 1, rx_OK, 5, 2);/*Configure the Network LED Patterns*/
			sBC66Link.state= 10;
			break;

		case 10:
			BC66PHY_TxRxJob("AT+QNBIOTEVENT=1,1\r\n", 1, rx_OK, 5, 2);/*Enable the indication of PSM event*/
			sBC66Link.state= 11;
			break;

		case 11:
			BC66PHY_TxRxJob("AT+CGPADDR=1\r\n", 1, rx_OK, 5, 2);/*show pdp address*/
			sBC66Link.state= 12;
			break;

		case 12:
			BC66PHY_TxRxJob("AT+CEREG=5\r\n", 1, rx_OK, 5, 2);/*enable cereg urc*/
			sBC66Link.state= 13;
			break;

		case 13:
			BC66PHY_TxRxJob("AT+CSCON=1\r\n", 1, rx_OK, 5, 2);/*enable cereg urc*/
			sBC66Link.state= 14;
			break;

		case 14:
			if(0== config.nbiot.periodicTau)
			{
				/*invalid value, skip*/
				BC66PHY_TxRxJob(NULL, 0, NULL, 0, 0);/*to prevent task from sleep when we are moving to next case.*/
			}
			else
			{
				tfp_sprintf((char *)pucBuffer, "AT+CPSMS=1,,,\""BYTE_TO_BINARY_PATTERN"\",\""BYTE_TO_BINARY_PATTERN"\"\r\n",
						BYTE_TO_BINARY(BC66UTIL_SecondsToGPRSTimer3(config.nbiot.periodicTau)),
						BYTE_TO_BINARY(BC66UTIL_SecondsToGPRSTimer2(config.nbiot.activeTime)));

				BC66PHY_TxRxJob(pucBuffer, 1, rx_OK, 5, 2);
			}
			sBC66Link.state= 15;
			break;

		case 15:
			if((0== config.nbiot.pagingTime)|| (0== config.nbiot.edrx))
			{
				/*invalid value, skip*/
				BC66PHY_TxRxJob(NULL, 0, NULL, 0, 0);/*to prevent task from sleep when we are moving to next case.*/
			}
			else
			{
				tfp_sprintf((char *)pucBuffer, "AT+CEDRXS=1,5,\""NIBBLE_TO_BINARY_PATTERN"\",\""NIBBLE_TO_BINARY_PATTERN"\"\r\n",
						NIBBLE_TO_BINARY(BC66UTIL_MilisecondsToPagingTime(config.nbiot.pagingTime)),
						NIBBLE_TO_BINARY(BC66UTIL_MilisecondsToEDrx(config.nbiot.edrx)));

				BC66PHY_TxRxJob(pucBuffer, 1, rx_OK, 5, 2);
			}
			sBC66Link.state= 16;
			break;

		case 16:
			BC66PHY_TxRxJob("AT+CFUN=1\r\n", 1, rx_OK, 5, 2);
			BC66PHY_Power_ExitPSM();
			sBC66Link.state= 17;
			break;

		case 17:
			if((true== sBC66Link.status.cmeErrorReceived)&& (4== sBC66Link.status.cmeErrorType))/*cfun=1 cannot execute could be cos of sim card not available*/
			{
				/*disable nbiot*/
				BC66PHY_TxRxJob(NULL, 0, NULL, 0, 0);/*to prevent task from sleep when we are moving to next case.*/
				sBC66Link.state= DISABLE_NBIOT;
			}
			else
			{
				BC66PHY_TxRxJob(NULL, 5, rx_OK, 3, 0);/*emulate delay*///for CFUN to power up
				sBC66Link.state= 0xFF17;
			}
			break;

		case 0xFF17:
			BC66PHY_TxRxJob("AT+CPIN?\r\n", 1, rx_OK, 5, 2);/*this will give us extended error report*//*can only be called when cfun=1*/
			sBC66Link.state= 0xFF18;
			break;

		case 0xFF18:
			BC66PHY_TxRxJob("AT+CEER\r\n", 1, rx_OK, 5, 2);/*this will give us extended error report*//*can only be called when cfun=1*/
			sBC66Link.state= 18;
			break;

		case 18:
			BC66PHY_TxRxJob("AT+QCCID\r\n", 1, rx_OK, 10, 2);
			sBC66Link.state= 19;
			break;

		case 19:
			BC66PHY_TxRxJob2("AT+CIMI\r\n", 2, rx_CIMI, 5, 2, config.info.imsi);
			sBC66Link.state= 20;
			sBC66Link.enable= true;/*TODO: remove this*/
			break;

		case 20:/*here we check whether we need to enable radio or not. Previously we just need to populate until CCID.*/
//			if(true== sBC66Link.enable)
//			{
//				bDoBackoff= true;/*for every failed network attachement, we implement back-off before restarting Sara*/
//				sBC66Link.state= 21;
//				BC66PHY_TxRxJob(NULL, 0, NULL, 0, 0);/*to prevent task from sleep when we are moving to next case.*/
//			}
//			else
//			{
//				/*disable nbiot*/
//				bDoBackoff= false;/*no need to back off, cos we turn off not because of failed network search.*/
//				BC66PHY_TxRxJob(NULL, 0, NULL, 0, 0);/*to prevent task from sleep when we are moving to next case.*/
//				sBC66Link.state= DISABLE_NBIOT;
//			}
//			break;

		case 21:/*check signal strength*/
			sBC66Link.status.rssi = 99;
			BC66PHY_TxRxJob("AT+CSQ\r\n", 1, rx_OK, 5, 2);
			sBC66Link.status.csqAttemptCount++;
			sBC66Link.state= 22;
			break;

		case 22:/*wait for automatic network registration*/
			BC66PHY_TxRxJob(NULL, 5, rx_OK, config.nbiot.delayBetweenCSQ, 0);/*emulate delay*///TODO: determine delay
			sBC66Link.state= 23;
			break;

		case 23:/*delibrate if we're connected or not*/
			if(false== BC66LINK_NetworkIsRegistered())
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
			BC66PHY_TxRxJob(NULL, 0, NULL, 0, 0);/*to prevent task from sleep when we are moving to next case.*/
			break;

		case 30:/*config LwM2M*/
			tfp_sprintf((char *)pucBuffer, "AT"
					"+QLWCONFIG=0,\"%s\",\"%s\""/*server ip:port*/
					",\"GKM_TEST_urn:imei:867997030045602\",20,3"
					//",\"urn:imei:867997030045487\",\"30313233343536373839\" "
					"\r\n", sBC66Link.coapIP, sBC66Link.coapPort);
			BC66PHY_TxRxJob(pucBuffer, 1, rx_OK, 5, 2);
//			BC66PHY_TxRxJob("AT+QLWCONFIG=0"
//					",\"223.25.247.73\""
//					",5603"
//					",\"GKM_TEST_urn:imei:867997030045487\",900,3"
//					//",\"urn:imei:867997030045487\",\"30313233343536373839\" "
//					"\r\n", 1, rx_OK, 5, 2);
//			BC66PHY_TxRxJob("AT+QLWCONFIG=0"
//					",\"leshan.eclipseprojects.io\""
//					",5684"
//					",\"GKM_TEST_urn:imei:867997030045602\",900,0"
//					",\"GKM_TEST_urn:imei:867997030045602\",\"30313233343536373839\" "
//					"\r\n", 1, rx_OK, 5, 2);
//			BC66PHY_TxRxJob("AT+QLWCONFIG=1"
//					",\"leshan.eclipseprojects.io\""
//					",\"5783\""
//					",\"mud_urn:imei:867997030045602\",900,0"
//					",\"mud_urn:imei:867997030045602\",\"30313233343536373839\" "
//					"\r\n", 1, rx_OK, 5, 2);
			sBC66Link.state= 31;
			break;

		case 31:/*Execute register*/
			BC66PHY_TxRxJob("AT+QLWREG\r\n", 1, rx_OK, 5, 2);
			sBC66Link.state= 32;
			break;

		case 32:
//			BC66PHY_TxRxJob("AT+CEER\r\n", 1, rx_OK, 5, 2);/*this will give us extended error report*/
//			sBC66Link.state= 33;
//			break;

		case 33:
//			BC66PHY_TxRxJob("AT+QPING=1,\"8.8.8.8\"\r\n", 1, rx_OK, 5, 2);/*this will give us extended error report*/
//			sBC66Link.state= 34;
//			break;

		case 34:/*wait for automatic network registration*/
			BC66PHY_TxRxJob(NULL, 5, rx_OK, 8, 0);/*emulate delay*///TODO: determine delay
			sBC66Link.state= DISABLE_NBIOT;
			break;

		case 35:/*wait to Enter PSM*/
			BC66PHY_TxRxJob(NULL, 5, rx_OK, 60, 0);/*emulate delay*///TODO: determine delay
			sBC66Link.state= 36;
			DBG_Print(">>>>>Wait to Enter PSM: %d uA. \r\n",  (int32_t)BATTSENSOR_GetCurrent());
			//BC66PHY_SetRxTxPinOD(true, true);
			break;

		case 36:/*Exit PSM*/
			//BC66PHY_SetRxTxPinOD(false, false);
			BC66PHY_ExitPSM();
			sBC66Link.state= 37;
			DBG_Print(">>>>>Exiting PSM: %d uA. \r\n",  (int32_t)BATTSENSOR_GetCurrent());
			break;

		case 37:/*wait to Exit PSM*/
			BC66PHY_TxRxJob(NULL, 5, rx_OK, 60, 0);/*emulate delay*///TODO: determine delay
			sBC66Link.state= DISABLE_NBIOT;
			DBG_Print(">>>>>Wait to Exit PSM: %d uA. \r\n",  (int32_t)BATTSENSOR_GetCurrent());
			break;

		case DISABLE_NBIOT:
			//BC66LINK_Init();
			BC66PHY_SetRxTxPinOD(true, true);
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

uint8_t BC66LINK_SyncRssi(void)
{
	if(WAIT_FOR_REQUEST_STATE==	sBC66Link.state)
	{
		sBC66Link.status.rssiQueryReceived= true;
		sBC66Link.status.rssi= 99;
		if(true== BC66PHY_IsIdle())
		{
			BC66PHY_TxRxJob(NULL, 0, NULL, 0, 0);/*to prevent task from sleep.*/
		}
		return 0;
	}
	return 1;
}

uint8_t BC66LINK_GetRssi(void)
{
	return sBC66Link.status.rssi;
}

void BC66LINK_TurnOff(void)
{
	BC66PHY_PowerPin(0);
	BC66PHY_PowerBypassPin(1);
	BC66PHY_PowerSignalPin(0);
	BC66PHY_ResetPin(0);
}

void BC66LINK_TurnOn(void)
{
	BC66PHY_PowerPin(1);
	BC66PHY_PowerBypassPin(0);
	BC66PHY_PowerSignalPin(1);
	BC66PHY_ResetPin(1);
}

void BC66LINK_HardReset(void)
{
	BC66LINK_TurnOff();
	MGT_Delay(1000);
	BC66LINK_TurnOn();
	sBC66Link.status.resetPending= true;
}

uint8_t BC66LINK_TaskState(void)
{
	if(
		(true== BC66PHY_TaskState())
		//|| (0!= BC66_APP_GetTaskState())
	  )
	{
		return true;
	}

	return false;
}



