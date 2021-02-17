/*
 * nbiotlwm2m.c
 *
 *  Created on: 14 Feb 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#include "common.h"
#include "nbiotlwm2m.h"
#include "bc66link.h"
#include "bc66phy.h"
#include "printf.h"

void NBLWM2M_Init(void)
{
	BC66LINK_Init();
}

void NBLWM2M_Task(void)
{
	if(false== BC66LINK_TransmissionIsReady())
	{
		/*TODO: intermittent network disruption handling required, for example device is de-attached halfway.*/
		return;
	}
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
