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
	BC66LINK_Init();
}

void NBIOT_Task(coid)
{

}

uint8_t NBIOT_TaskState(void)
{

}
