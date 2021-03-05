/*
 * nbiot.c
 *
 *  Created on: 5 Feb 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#include "common.h"
#include "nbiot.h"
#include "bc66link.h"

void NBIOT_Init(void)
{
	if(true== config.nbiot.lwm2m.enabled)
	{
		NBLWM2M_Init();
	}

	if(true== config.nbiot.gkcoap.enabled)
	{
		GKCOAP_Init();
	}
}

void NBIOT_Task(coid)
{
	if(true== config.nbiot.lwm2m.enabled)
	{
		NBLWM2M_Task();
	}

	if(true== config.nbiot.gkcoap.enabled)
	{
		GKCOAP_Task();
	}
}

uint8_t NBIOT_TaskState(void)
{
	return (NBLWM2M_TaskState()| GKCOAP_TaskState());
}
