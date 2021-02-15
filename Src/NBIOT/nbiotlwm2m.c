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

typedef struct
{
	bool enable;
	uint16_t state;
	char* coapIP;
	char* coapPort;
}NBLWM2M_Job_t;

static NBLWM2M_Job_t eJob;
static char pucBuffer[BC66LINK_CFG_BUF_SIZE];

void NBLWM2M_Init(void)
{
	BC66LINK_Init();
}

void NBLWM2M_LowLevelTask(void)
{
	switch(eJob.state)
	{
		case 30:/*config LwM2M*/
			tfp_sprintf((char *)pucBuffer, "AT"
					"+QLWCONFIG=0,\"%s\",\"%s\""/*server ip:port*/
					",\"GKM_TEST_urn:imei:867997030045602\",20,3"
					//",\"urn:imei:867997030045487\",\"30313233343536373839\" "
					"\r\n", eJob.coapIP, eJob.coapPort);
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
			eJob.state= 31;
			break;

		case 31:/*Execute register*/
			BC66PHY_TxRxJob("AT+QLWREG\r\n", 1, rx_OK, 5, 2);
			eJob.state= 32;
			break;

		case 32:

		case 33:

		case 34:

		case 35:

		case 36:

		case DISABLE_NBIOT:
			break;

		case 0xFFFF:
			break;

		default:
			MGT_FailureHandler();
			break;
	}
}

void NBLWM2M_Task(void)
{

}

uint8_t NBLWM2M_TaskState(void)
{
	return BC66LINK_TaskState();
}
