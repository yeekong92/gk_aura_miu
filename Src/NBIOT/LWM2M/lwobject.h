/*
 * lwobject.h
 *
 *  Created on: 9 Mar 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#ifndef NBIOT_LWM2M_LWOBJECT_H_
#define NBIOT_LWM2M_LWOBJECT_H_

#include "main.h"
#include "queue.h"
#include "lwm2m.h"
#include "cbor.h"
#include "periodicactivity.h"
#include "datamonitoring.h"

#define LWOBJ_CFG_MAX_OBJECT_COUNT							LWM2M_CFG_MAX_OBJECT_COUNT/*15, bc66 limitation.*/
#define LWOBJ_CFG_MAX_INSTANCE_COUNT						LWM2M_CFG_MAX_INSTANCE_COUNT/*4, bc66 limitation.*/
#define LWOBJ_CFG_MAX_RESOURCE_COUNT						LWM2M_CFG_MAX_RESOURCE_COUNT/*14, bc66 limitation.*/
#define LWOBJ_CFG_SEW_READINGS_HISTORY_PAYLOAD_SIZE 		256
#define LWOBJ_CFG_SEW_READINGS_LATEST_PAYLOAD_SIZE 			256
#define LWOBJ_CFG_SEW_EVENT_LATEST_PAYLOAD_SIZE 			256
#define LWOBJ_CFG_LWOBJ_CBOR_BUFFER_SIZE					(96* 10)
#define LWOBJ_CFG_LWOBJ_RECORD_COUNT						8

typedef enum
{
	READ_ResourceOperation,
	WRITE_ResourceOperation,
	READWRITE_ResourceOperation,
	EXECUTE_ResourceOperation,
}LWOBJ_ResourceOperation_t;

typedef enum
{
	STRING_ResourceType= 1,
	OPAQUE_ResourceType= 2,
	INTEGER_ResourceType= 3,
	FLOAT_ResourceType= 4,
	BOOLEAN_ResourceType= 5,
	//TIME_ResourceType= 6, /*Unix time, seconds since Unix Epoch, essentially an integer*/
	OBJLINK_ResourceType= 7,
	NONE_ResourceType= 8,
}LWOBJ_ResourceType_t;

typedef union
{
	char *string;
	uint8_t *opaque;
	uint32_t integer;
	float single;
	uint8_t boolean;
	char *objlink;/*object link*/
	void (*execute)(void *, ...);
}LWOBJ_ValueType_t;

typedef struct
{
	uint16_t id;
	LWOBJ_ResourceOperation_t operation;
	LWOBJ_ResourceType_t type;
}LWOBJ_ResourceAttr_t;

typedef struct
{
	LWOBJ_ResourceAttr_t attr;
	bool observe;
	bool notify;
	LWOBJ_ValueType_t value;
	uint16_t valueLen;
	uint16_t valueMaxLen;
}LWOBJ_Resource_t;

typedef enum
{
	PRACT_METER_READING_ObjName,
//	PRACT_BATTERY_LEVEL_ObjName,
//	PRACT_NETWORK_STATUS_ObjName,
//	PRACT_RESERVE_ObjName,
//	DTMON_TAMPER_ObjName,
//	DTMON_BATTERY_CAPACITY_ObjName,
//	DTMON_LOW_FLOW_ObjName,
	DTMON_REVERSE_FLOW_ObjName,
	MAX_ObjName,
}LWOBJ_ObjName_t;

typedef enum
{
	PRACT_ObjType,/*Periodic Activity*/
	DTMON_ObjType,/*Data Monitoring*/
}LWOBJ_ObjType_t;

typedef struct
{
	LWOBJ_ObjType_t type;
	uint16_t id;
	float version;
	uint8_t resourceCount;
	LWOBJ_Resource_t resource[LWOBJ_CFG_MAX_RESOURCE_COUNT];/*for bc66 max 14 resources*/
}LWOBJ_ObjAttr_t;

typedef struct
{
	LWOBJ_ObjType_t type;
	uint16_t id;
	float version;
	uint8_t instance;
	uint8_t resourceCount;
	LWOBJ_Resource_t resource[LWOBJ_CFG_MAX_RESOURCE_COUNT];
	bool notify;/*this serves as global notify, meaning if this is set, all resource will be notified*/

	union
	{
		PRACT_Rte_t prAct;
		DTMON_Rte_t dtMon;
	}rte;

	union
	{
		PRACT_PlaceHolder_t prAct;
		DTMON_PlaceHolder_t dtMon;
	}placeHolder;

}LWOBJ_Obj_t;

LWOBJ_ValueType_t LWOBJ_ReadResource(LWOBJ_ObjType_t _objType, uint16_t _resourceId);
void LWOBJ_SEW_EVENT_Task(LWOBJ_Obj_t *pLwObj);
LWOBJ_ValueType_t LWOBJ_ExecuteResource(LWOBJ_Obj_t *pLwObj, uint16_t _resourceId);

#endif /* NBIOT_LWM2M_LWOBJECT_H_ */
