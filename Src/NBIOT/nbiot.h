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
	RF_SIGNALLING_ModemMode, /*RF signalling compliancy test*/
	EMULATION_ModemMode, /*LPUART connect to PC emulator*/
}NBIOT_ModemMode_t;

typedef enum
{
	NONE_NbiotTLVTag= 0,
	GET_INFO_NbiotTLVTag,
	GET_CONFIG_NbiotTLVTag,
	SET_CONFIG_NbiotTLVTag,
	GET_NETWORK_INFO_NbiotTLVTag,
	RESET_MODEM_NbiotTLVTag,
	SET_MODEM_MODE_NbiotTLVTag,
	SET_MODEM_OPR_PARAMS_NbiotTLVTag,
	LWM2M_GET_CONFIG_NbiotTLVTag,
	LWM2M_SET_CONFIG_NbiotTLVTag,
	LWM2M_REQUEST_NbiotTLVTag,
	MAX_NbiotTLVTag,
}NBIOT_NbiotTLVTag_t;

typedef enum
{
	MODEM_VERSION_NbiotInfo= 0,
	IMEI_NbiotInfo,
	IMSI_NbiotInfo,
	ICCID_NbiotInfo,
	PDP_ADDRESS_NbiotInfo,
	MAX_NbiotInfo,
}NBIOT_NbiotInfo_t;

void NBIOT_TLVRequest(TLV_t *_tlv);
void NBIOT_Init(void);
void NBIOT_Task(void);
uint8_t NBIOT_TaskState(void);

#endif /* NBIOT_NBIOT_H_ */
