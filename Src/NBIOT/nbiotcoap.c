/*
 * nbiotcoap.c
 *
 *  Created on: 14 Feb 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#include "common.h"
#include "nbiotcoap.h"
#include "bc66link.h"
#include "logger.h"
#include "printf.h"
#include "sensor.h"

__IO static BC66LINK_Transaction_t eBc66Trx= {
		.type= BC66LINK_TRANSACTION_TYPE_COAP,
		.timeout= 20000,
		.TransactionCompletedCb= NULL,
};
__IO static LOGGER_Transaction_t eLoggerTrx;
__IO static char pucValueBuffer[512];

void NBCOAP_Init(void)
{
	BC66LINK_Init();
}

void NBCOAP_Task(void)
{
	BC66LINK_Task();
}

uint8_t NBCOAP_TaskState(void)
{
	return BC66LINK_TaskState();
}
