/*
 * nbiot.h
 *
 *  Created on: 5 Feb 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#ifndef NBIOT_NBIOT_H_
#define NBIOT_NBIOT_H_

#include "main.h"

typedef enum
{
	APPLICATION_ModemMode= 0,/*normal application mode*/
	FW_UPDATE_ModemMode,/*when modem need to do firmware mode*/
	RF_SIGNALLING_ModemMode, /*RF singnalling compliancy test*/
}NBIOT_ModemMode_t;

void NBIOT_Init(void);
void NBIOT_Task(void);
uint8_t NBIOT_TaskState(void);

#endif /* NBIOT_NBIOT_H_ */
