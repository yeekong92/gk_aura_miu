/*
 * nbiotlwm2m.h
 *
 *  Created on: 14 Feb 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#ifndef NBIOT_NBIOTLWM2M_H_
#define NBIOT_NBIOTLWM2M_H_

#include "main.h"
#include "bc66link.h"

#define LWM2M_CFG_MAX_OBJECT_COUNT		15/*bc66 limitation.*/
#define LWM2M_CFG_MAX_INSTANCE_COUNT	4 /*bc66 limitation.*/
#define LWM2M_CFG_MAX_RESOURCE_COUNT	14/*bc66 limitation.*/
#define LWM2M_CFG_MAX_REQUEST_VALUE_LEN	BC66LINK_CFG_LWM2M_RESPONSE_MAX_LEN

typedef struct
{
	BC66LINK_Lwm2m_t lwm2mType;
	uint32_t messageId;
	uint32_t objectId;
	uint32_t instanceId;
	uint8_t resourceIndex;
	uint8_t resourceCount;
	uint32_t resourceIds[LWM2M_CFG_MAX_RESOURCE_COUNT];
	uint32_t valueType;
	uint32_t len;
	uint8_t value[LWM2M_CFG_MAX_REQUEST_VALUE_LEN];
	uint32_t index;
	uint8_t flag;
}LWM2M_LWM2M_Request_t;

bool LWM2M_IsRegistered(void);
void LWM2M_RequestRegister(void);
void LWM2M_Init(void);
void LWM2M_Task(void);
uint8_t LWM2M_TaskState(void);

#endif /* NBIOT_NBIOTLWM2M_H_ */
