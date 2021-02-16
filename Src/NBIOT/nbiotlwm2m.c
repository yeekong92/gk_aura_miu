///*
// * nbiotlwm2m.c
// *
// *  Created on: 14 Feb 2021
// *      Author: muhammad.ahmad@georgekent.net
// */
//
//#include "common.h"
//#include "nbiotlwm2m.h"
//#include "bc66link.h"
//#include "bc66phy.h"
//#include "printf.h"
//
//static NBLWM2M_Transaction_t	*eTrxQueue[BC66LINK_CFG_MAX_TRX_QUEUE];
//static NBLWM2M_Transaction_t 	*eCurrentTrx= &eNoTrx;
//static uint8_t 					ucTrxQueueDepth= 0;
//static uint8_t 					ucTrxDequeueIndex= 0;
//
//static NBLWM2M_Job_t eJob= {NULL};
//static char pucBuffer[BC66LINK_CFG_BUF_SIZE];
//
//static void NBLWM2M_SetTimeout(uint16_t _seconds)
//{
//	if(0!= _seconds)
//	{
//		MGT_Sleep(BC66_Link_TaskId, _seconds* 1000);
//	}
//}
//
//static bool NBLWM2M_IsTimeout(void)
//{
//	return (true== MGT_IsAwake(BC66_Link_TaskId));
//}
//
//static uint8_t NBLWM2M_QueueDepth(void)
//{
//	return ucTrxQueueDepth;
//}
//
//static ErrorStatus NBLWM2M_Enqueue(NBIOT_TransactionTypeDef *_trx)
//{
//	if(BC66LINK_CFG_MAX_TRX_QUEUE!= ucTrxQueueDepth)
//	{
//		_trx->transactionInProgress= false;
//		_trx->transactionCompleted= false;
//		_trx->txSent= false;
//		_trx->rxReceived= false;
//		eTrxQueue[(ucTrxDequeueIndex+ ucTrxQueueDepth)% BC66LINK_CFG_MAX_TRX_QUEUE]= _trx;
//		ucTrxQueueDepth++;
//		return SUCCESS;
//	}
//
//	return ERROR;
//}
//
//static NBLWM2M_TransactionTypeDef *NBLWM2M_Dequeue(void)
//{
//	NBLWM2M_TransactionTypeDef *_trx= NULL;
//	if(0!= ucNbiotTrxQueueDepth)
//	{
//		_trx= eNbiotTrxQueue[ucNbiotTrxDequeueIndex];
//		ucNbiotTrxQueueDepth--;
//		ucNbiotTrxDequeueIndex= (ucNbiotTrxDequeueIndex+ 1)% NBIOT_MAX_TRX_QUEUE;
//	}
//	return _trx;
//}
//
//void NBLWM2M_Init(void)
//{
//	BC66LINK_Init();
//	eJob.state= 0;
//}
//
//void NBLWM2M_Task(void)
//{
//	if(false== BC66LINK_TransmissionIsReady())
//	{
//		/*TODO: intermittent network disruption handling required, for example device is de-attached halfway.*/
//		return;
//	}
//
//	switch(eJob.state)
//	{
//		case 0:/*config LwM2M*/
//			tfp_sprintf((char *)pucBuffer, "AT"
//					"+QLWCONFIG=0,\"%s\",\"%s\""/*server ip:port*/
//					",\"GKM_TEST_urn:imei:867997030045602\",20,3"
//					//",\"urn:imei:867997030045487\",\"30313233343536373839\" "
//					"\r\n", eJob.coapIP, eJob.coapPort);
//			BC66PHY_TxRxJob(pucBuffer, 1, rx_OK, 5, 2);
////			BC66PHY_TxRxJob("AT+QLWCONFIG=0"
////					",\"223.25.247.73\""
////					",5603"
////					",\"GKM_TEST_urn:imei:867997030045487\",900,3"
////					//",\"urn:imei:867997030045487\",\"30313233343536373839\" "
////					"\r\n", 1, rx_OK, 5, 2);
////			BC66PHY_TxRxJob("AT+QLWCONFIG=0"
////					",\"leshan.eclipseprojects.io\""
////					",5684"
////					",\"GKM_TEST_urn:imei:867997030045602\",900,0"
////					",\"GKM_TEST_urn:imei:867997030045602\",\"30313233343536373839\" "
////					"\r\n", 1, rx_OK, 5, 2);
////			BC66PHY_TxRxJob("AT+QLWCONFIG=1"
////					",\"leshan.eclipseprojects.io\""
////					",\"5783\""
////					",\"mud_urn:imei:867997030045602\",900,0"
////					",\"mud_urn:imei:867997030045602\",\"30313233343536373839\" "
////					"\r\n", 1, rx_OK, 5, 2);
//			eJob.state= 31;
//			break;
//
//		case 31:/*Execute register*/
//			BC66PHY_TxRxJob("AT+QLWREG\r\n", 1, rx_OK, 5, 2);
//			eJob.state= 32;
//			break;
//
//		case 32:
//
//		case 33:
//
//		case 34:
//
//		case 35:
//
//		case 36:
//
//		case DISABLE_NBIOT:
//			break;
//
//		case 0xFFFF:
//			break;
//
//		default:
//			MGT_FailureHandler();
//			break;
//	}
//}
//
//uint8_t NBLWM2M_TaskState(void)
//{
//	return BC66LINK_TaskState();
//}
