/*
 * nbiotlwm2m.c
 *
 *  Created on: 14 Feb 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#include "common.h"
#include "nbiotlwm2m.h"
#include "bc66link.h"
#include "logger.h"

BC66LINK_Transaction_t eBc66Trx= {
		.type= BC66LINK_TRANSACTION_TYPE_LWM2M,
		.timeout= 20000,
		.TransactionCompletedCb= NULL,
};
LOGGER_Transaction_t eLoggerTrx;

void NBLWM2M_Init(void)
{
	BC66LINK_Init();

	eBc66Trx.lwm2m.Register.enableBootstrap= config.nbiot.lwm2m.enableBootstrap;
	eBc66Trx.lwm2m.Register.serverIP= config.nbiot.lwm2m.serverIP;
	eBc66Trx.lwm2m.Register.port= config.nbiot.lwm2m.port;
	eBc66Trx.lwm2m.Register.endpointName= config.nbiot.lwm2m.endpointName;
	eBc66Trx.lwm2m.Register.lifetime= config.nbiot.lwm2m.lifetime;
	eBc66Trx.lwm2m.Register.securityMode= config.nbiot.lwm2m.securityMode;
	eBc66Trx.lwm2m.Register.pskId= config.nbiot.lwm2m.pskId;
	eBc66Trx.lwm2m.Register.psk= config.nbiot.lwm2m.psk;
}

void NBLWM2M_Task(void)
{
	static bool _isRegistered= false;
	static bool _objectAdded= false;

	BC66LINK_Task();

	if((true== eBc66Trx.transactionInQueue)|| (true== eBc66Trx.transactionInProgress))
	{
		return;
	}

	if(true== eBc66Trx.transactionCompleted)
	{
		eBc66Trx.transactionCompleted= false;
		if((BC66LINK_LWM2M_REGISTER== eBc66Trx.lwm2mType)&& (BC66LINK_TRANSACTION_STATUS_SUCCESS== eBc66Trx.status))
		{
			_isRegistered= true;
		}
		else if((BC66LINK_LWM2M_ADD_OBJECT== eBc66Trx.lwm2mType)&& (BC66LINK_TRANSACTION_STATUS_SUCCESS== eBc66Trx.status))
		{
			_objectAdded= true;
		}
	}

	/*Check if we can already transmit or not.*/
	if(false== BC66LINK_TransmissionIsReady())
	{
		/*TODO: intermittent network disruption handling required, for example device is de-attached halfway.*/
		return;
	}

	/*Check if Start Time adherence is required.*/

	/*Check if we need to first Register.*/
	if(false== _isRegistered)
	{
		eBc66Trx.lwm2mType= BC66LINK_LWM2M_REGISTER;
		BC66LINK_Enqueue(&eBc66Trx);
	}
	else if(false== _objectAdded)
	{
		eBc66Trx.lwm2mType= BC66LINK_LWM2M_ADD_OBJECT;
//		eBc66Trx.lwm2m.AddObject.objectId= 10266;
//		eBc66Trx.lwm2m.AddObject.instanceId= 0;
//		eBc66Trx.lwm2m.AddObject.noOfResource= 6;
//		eBc66Trx.lwm2m.AddObject.resourceId[0]= 6000;
//		eBc66Trx.lwm2m.AddObject.resourceId[1]= 6003;
//		eBc66Trx.lwm2m.AddObject.resourceId[2]= 6004;
//		eBc66Trx.lwm2m.AddObject.resourceId[3]= 6006;
//		eBc66Trx.lwm2m.AddObject.resourceId[4]= 6007;
//		eBc66Trx.lwm2m.AddObject.resourceId[5]= 6029;
		eBc66Trx.lwm2m.AddObject.objectId= 3303;
		eBc66Trx.lwm2m.AddObject.instanceId= 0;
		eBc66Trx.lwm2m.AddObject.noOfResource= 3;
		eBc66Trx.lwm2m.AddObject.resourceId[0]= 5601;
		eBc66Trx.lwm2m.AddObject.resourceId[1]= 5602;
		eBc66Trx.lwm2m.AddObject.resourceId[2]= 5603;
		BC66LINK_Enqueue(&eBc66Trx);
	}


	/*Check if we need to response to object query*/

	/*Check if we need to update the object.*/

}

uint8_t NBLWM2M_TaskState(void)
{
	return BC66LINK_TaskState();
}








//		case 30:/*config LwM2M*/
//			tfp_sprintf((char *)pucBuffer, "AT"
//					"+QLWCONFIG=0,\"%s\",\"%s\""/*server ip:port*/
//					",\"GKM_TEST_urn:imei:867997030045602\",20,3"
//					//",\"urn:imei:867997030045487\",\"30313233343536373839\" "
//					"\r\n", sBC66Link.coapIP, sBC66Link.coapPort);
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
//			sBC66Link.state= 31;
//			break;
//
//		case 31:/*Execute register*/
//			BC66PHY_TxRxJob("AT+QLWREG\r\n", 1, rx_OK, 5, 2);
//			sBC66Link.state= 32;
//			break;
//
//		case 32:
////			BC66PHY_TxRxJob("AT+CEER\r\n", 1, rx_OK, 5, 2);/*this will give us extended error report*/
////			sBC66Link.state= 33;
////			break;
//
//		case 33:
////			BC66PHY_TxRxJob("AT+QPING=1,\"8.8.8.8\"\r\n", 1, rx_OK, 5, 2);/*this will give us extended error report*/
////			sBC66Link.state= 34;
////			break;
//
//		case 34:/*wait for automatic network registration*/
//			BC66PHY_TxRxJob(NULL, 5, rx_OK, 8, 0);/*emulate delay*///TODO: determine delay
//			sBC66Link.state= BC66LINK_STATE_DISABLE;
//			break;
//
//		case 35:/*wait to Enter PSM*/
//			BC66PHY_TxRxJob(NULL, 5, rx_OK, 60, 0);/*emulate delay*///TODO: determine delay
//			sBC66Link.state= 36;
//			DBG_Print(">>>>>Wait to Enter PSM: %d uA. \r\n",  (int32_t)BATTSENSOR_GetCurrent());
//			//BC66PHY_SetRxTxPinOD(true, true);
//			break;
//
//		case 36:/*Exit PSM*/
//			//BC66PHY_SetRxTxPinOD(false, false);
//			BC66PHY_ExitPSM();
//			sBC66Link.state= 37;
//			DBG_Print(">>>>>Exiting PSM: %d uA. \r\n",  (int32_t)BATTSENSOR_GetCurrent());
//			break;
//
//		case 37:/*wait to Exit PSM*/
//			BC66PHY_TxRxJob(NULL, 5, rx_OK, 60, 0);/*emulate delay*///TODO: determine delay
//			sBC66Link.state= BC66LINK_STATE_DISABLE;
//			DBG_Print(">>>>>Wait to Exit PSM: %d uA. \r\n",  (int32_t)BATTSENSOR_GetCurrent());
//			break;
//
//		case BC66LINK_STATE_DISABLE:
//			//BC66LINK_Init();
//			BC66PHY_SetRxTxPinOD(true, true);
//			sBC66Link.state= 0xFFFF;
//			DBG_Print(">>>>>Nbiot Disabled: %d uA. \r\n",  (int32_t)BATTSENSOR_GetCurrent());
//			break;
