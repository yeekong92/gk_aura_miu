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

typedef enum
{
	NONE_NbiotTLVTag= 0,
	GET_OPR_INFO_NbiotTLVTag,
	GET_RADIO_INFO_NbiotTLVTag,
	SET_MODEM_MODE_NbiotTLVTag,
	REBOOT_MODEM_NbiotTLVTag,
	MODEM_PIN_NbiotTLVTag,
	MAX_NbiotTLVTag,
}NBIOT_NbiotTLVTag_t;

ErrorStatus NBIOT_TLVRequest(TLV_t *_tlv);
void NBIOT_Init(void);
void NBIOT_Task(void);
uint8_t NBIOT_TaskState(void);

#endif /* NBIOT_NBIOT_H_ */
