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

#define LWOBJ_CFG_MAX_RESOURCE_COUNT						LWM2M_CFG_MAX_RESOURCE_COUNT/*in bc66 datahsheet max resource is 14, but we need 15. just try and error*/
#define LWOBJ_CFG_SEW_READINGS_HISTORY_PAYLOAD_SIZE 		256
#define LWOBJ_CFG_SEW_READINGS_LATEST_PAYLOAD_SIZE 			256
#define LWOBJ_CFG_SEW_EVENT_LATEST_PAYLOAD_SIZE 			256
#define LWOBJ_CFG_LWOBJ_CBOR_BUFFER_SIZE					(96* 10)
#define LWOBJ_CFG_LWOBJ_RECORD_COUNT						8

typedef enum
{
	LWOBJ_RESOURCE_NAME_INTERVALPERIOD,
	LWOBJ_RESOURCE_NAME_INTERVALSTARTOFFSET,
	LWOBJ_RESOURCE_NAME_INTERVALUTCOFFSET,
	LWOBJ_RESOURCE_NAME_INTERVALCOLLECTIONSTARTTIME,
	LWOBJ_RESOURCE_NAME_OLDESTRECORDEDINTERVAL,
	LWOBJ_RESOURCE_NAME_LASTDELIVEREDINTERVAL,
	LWOBJ_RESOURCE_NAME_LATESTRECORDEDINTERVAL,
	LWOBJ_RESOURCE_NAME_INTERVALDELIVERYMIDNIGHTALIGNED,
	LWOBJ_RESOURCE_NAME_INTERVALHISTORICALREAD,
	LWOBJ_RESOURCE_NAME_INTERVALHISTORICALREADPAYLOAD,
	LWOBJ_RESOURCE_NAME_INTERVALCHANGECONFIGURATION,
	LWOBJ_RESOURCE_NAME_EVENTTYPE,
	LWOBJ_RESOURCE_NAME_ALARMREALTIME,
	LWOBJ_RESOURCE_NAME_ALARMSTATE,
	LWOBJ_RESOURCE_NAME_ALARMSETTHRESHOLD,
	LWOBJ_RESOURCE_NAME_ALARMSETOPERATOR,
	LWOBJ_RESOURCE_NAME_ALARMCLEARTHRESHOLD,
	LWOBJ_RESOURCE_NAME_ALARMCLEAROPERATOR,
	LWOBJ_RESOURCE_NAME_ALAMAMXIMUMEVENTCOUNT,
	LWOBJ_RESOURCE_NAME_ALARMMAXIMUMEVENTPERIOD,
	LWOBJ_RESOURCE_NAME_LATESTDELIVEREDEVENTITME,
	LWOBJ_RESOURCE_NAME_LATESTRECORDEDEVENTITME,
	LWOBJ_RESOURCE_NAME_ALARMCLEAR,
	LWOBJ_RESOURCE_NAME_ALARMAUTOCLEAR,
	LWOBJ_RESOURCE_NAME_EVENTCODE,
	LWOBJ_RESOURCE_NAME_LATESTPAYLOD,
	LWOBJ_RESOURCE_NAME_START,
	LWOBJ_RESOURCE_NAME_STOP,
	LWOBJ_RESOURCE_NAME_STATUS,
	LWOBJ_RESOURCE_NAME_LATESTPAYLOAD,
	LWOBJ_RESOURCE_NAME_SAMPLEFREQUENCY,
	LWOBJ_RESOURCE_NAME_MAX,
}LWOBJ_Resource_Name_t;

typedef enum
{
	LWOBJ_RESOURCE_OPERATION_READ,
	LWOBJ_RESOURCE_OPERATION_WRITE,
	LWOBJ_RESOURCE_OPERATION_READWRITE,
	LWOBJ_RESOURCE_OPERATION_EXECUTE,
}LWOBJ_Resource_Operation_t;

typedef enum
{
	LWOBJ_RESOURCE_TYPE_STRING= 1,
	LWOBJ_RESOURCE_TYPE_OPAQUE= 2,
	LWOBJ_RESOURCE_TYPE_INTEGER= 3,
	LWOBJ_RESOURCE_TYPE_FLOAT= 4,
	LWOBJ_RESOURCE_TYPE_BOOLEAN= 5,
	//LWOBJ_RESOURCE_TYPE_TIME= 6, /*Unix time, seconds since Unix Epoch, essentially an integer*/
	LWOBJ_RESOURCE_TYPE_OBJLINK= 7,
	LWOBJ_RESOURCE_TYPE_NONE= 8,
}LWOBJ_Resource_Type_t;

typedef union
{
	char *s;
	uint8_t *o;
	uint32_t i;
	float f;
	uint8_t b;
	const char *l;
	void (*e)(void *, ...);
}LWOBJ_Value_Type_t;

typedef struct
{
	uint16_t id;
	LWOBJ_Resource_Operation_t operation;
	LWOBJ_Resource_Type_t type;
}LWOBJ_Resource_Attr_t;

typedef struct
{
	//LWOBJ_Resource_Name_t name;
	LWOBJ_Resource_Attr_t attr;
	bool observe;
	bool notify;
	LWOBJ_Value_Type_t value;
	uint16_t valueLen;
	uint16_t valueMaxLen;
}LWOBJ_Resource_t;

typedef enum
{
//	LWOBJ_OBJ_NAME_INTERNALDATADELIVERY,/*removed because of unstandardized resource id*/
//	LWOBJ_OBJ_NAME_EVENTDATADELIVERY,/*removed because of unstandardized resource id*/
//	LWOBJ_OBJ_NAME_DELIVERYSCHEDULE,/*removed because of unstandardized resource id*/
//	LWOBJ_OBJ_NAME_LEAKAGEDETECTIONCONFIGURATION,/*removed because of unstandardized resource id*/
	LWOBJ_OBJ_NAME_WATERFLOWREADINGS,
//	LWOBJ_OBJ_NAME_DAILYMAXIMUMFLOWRATEREADINGS,
//	LWOBJ_OBJ_NAME_TEMPERATUREREADINGS,
//	LWOBJ_OBJ_NAME_PRESSUREREADINGS,
//	LWOBJ_OBJ_NAME_BATTERYLEVELREADINGS,
//	LWOBJ_OBJ_NAME_COMMUNICATIONSACTIVITYTIMEREADINGS,
//	LWOBJ_OBJ_NAME_WATERMETERCUSTOMERLEAKAGEALARM,
//	LWOBJ_OBJ_NAME_WATERMETERREVERSEFLOWALARM,
//	LWOBJ_OBJ_NAME_WATERMETEREMPTYPIPEALARM,
//	LWOBJ_OBJ_NAME_WATERMETERTAMPERALARM,
//	LWOBJ_OBJ_NAME_WATERMETERHIGHPRESSUREALARM,
//	LWOBJ_OBJ_NAME_WATERMETERLOWPRESSUREALARM,
	LWOBJ_OBJ_NAME_HIGHTEMPERATUREALARAM,
//	LWOBJ_OBJ_NAME_LOWTEMPERATUREALARM,
//	LWOBJ_OBJ_NAME_WATERNETWORKLEAKALARM,
//	LWOBJ_OBJ_NAME_LOWBATTERYALARM,
//	LWOBJ_OBJ_NAME_DAUGHTERBOARDFAILUREALARM,
//	LWOBJ_OBJ_NAME_DEVICEREBOOTEVENT,
//	LWOBJ_OBJ_NAME_TIMESYNCHRONISATIONEVENT,
//	LWOBJ_OBJ_NAME_VOLTAGELOGGING,
//	LWOBJ_OBJ_NAME_VOLTAGETRANSCIENT,
//	LWOBJ_OBJ_NAME_PRESSURETRANSCIENT,
//	LWOBJ_OBJ_NAME_GASREADINGS,
	LWOBJ_OBJ_NAME_PERIODIC_ACTIVITY_A,
//	LWOBJ_OBJ_NAME_PERIODIC_ACTIVITY_B,
	LWOBJ_OBJ_NAME_DATA_MONITORING_A,
//	LWOBJ_OBJ_NAME_DATA_MONITORING_B,
	LWOBJ_OBJ_NAME_MAX
}LWOBJ_Obj_Name_t;

typedef enum
{
	IPSO_ObjType,
	SEW_READING_ObjType,
	SEW_EVENT_ObjType,
	PERIODIC_ACTIVITY_ObjType,
	DATA_MONITORING_ObjType,
}LWOBJ_ObjType_t;

typedef struct
{
	LWOBJ_ObjType_t type;
	uint16_t id;
	float version;
	uint8_t resourceCount;
	LWOBJ_Resource_t resource[LWOBJ_CFG_MAX_RESOURCE_COUNT];/*for bc66 max 14 resources*/
}LWOBJ_Obj_Attr_t;

typedef struct
{
	uint32_t timestamp;
	uint32_t interval;
	float value;
}LWOBJ_Sew_Reading_Record_t;

typedef struct
{
	uint16_t type;
	uint32_t timestamp;
	bool state;
	float value;
}LWOBJ_Sew_Event_Record_t;

typedef struct
{
	//LWOBJ_Obj_Name_t name;/*we use this to map the object to its attribute and resources*/
	LWOBJ_ObjType_t type;
	uint16_t id;
	float version;
	uint8_t instance;/*for bc66 max 4 instances*/
	uint8_t resourceCount;
	LWOBJ_Resource_t resource[LWOBJ_CFG_MAX_RESOURCE_COUNT];/*for bc66 max 14 resources*/
	bool notify;/*this serves as global notify, meaning if this is set, all resource will be notified*/

	/*TODO: below fields are specifically for sewc reading object housekeeping. Do a union separation if needed*/
	uint8_t state;


	/*TODO: below fields are specifically for sewc alarm object housekeeping. Do a union separation if needed*/
	uint32_t eventCount;
	uint32_t maxEventTimestamp;

	struct{
		QUEUE_FIFO_t queue;
		union
		{
			LWOBJ_Sew_Reading_Record_t sewReadings[LWOBJ_CFG_LWOBJ_RECORD_COUNT];
			LWOBJ_Sew_Event_Record_t sewEvents[LWOBJ_CFG_LWOBJ_RECORD_COUNT];
		};
	}log;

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

//typedef struct
//{
//	struct
//	{
//		uint32_t timestamp;
//		uint32_t period;/*	1..864000*/
//		uint32_t startOffset;
//		uint32_t collectionStartTime;
//		uint32_t oldestRecorded;
//		uint32_t lastDelivered;
//		uint32_t latestRecorded;
//		bool deliveryMidnightaligned;
//		uint8_t *(*HistoricalRead)(void *, uint32_t, uint32_t);
//		uint8_t historicalReadPayload[LWOBJ_CFG_SEW_READINGS_HISTORY_PAYLOAD_SIZE];
//		void (*ChangeConfiguration)(void *, uint32_t, uint32_t, uint32_t);
//	}interval;
//	void (*Start)(void);
//	void (*Stop)(void);
//	uint8_t status;
//	uint8_t latestPayload[LWOBJ_CFG_SEW_READINGS_LATEST_PAYLOAD_SIZE];
//}LWOBJ_SEW_Reading_Obj_t;
//
//typedef struct
//{
//	uint8_t type;
//	struct
//	{
//		uint32_t timestamp;
//		uint8_t realtime;
//		uint8_t state;
//		float setThreshold;
//		uint32_t setOperator;
//		float clearThreshold;
//		uint8_t clearOperator;
//		uint32_t maxCount;
//		uint32_t maxPeriod;
//	}alarm;
//	uint32_t latestDelivered;
//	uint32_t latestRecorded;
//	void (*Clear)(void);
//	uint8_t autoClear;
//	uint8_t eventCode;
//	uint8_t latestPayload[LWOBJ_CFG_SEW_EVENT_LATEST_PAYLOAD_SIZE];
//}LWOBJ_SEW_Event_Obj_t;
//
//typedef struct
//{
//	LWOBJ_Type_t type;
//	union
//	{
//		LWOBJ_SEW_Reading_Obj_t sewcR;
//		LWOBJ_SEW_Event_Obj_t sewcE;
//	};
//}LWOBJ_Obj_t;
//
//enum
//{
//	LWOBJ_SEW_READING_OBJ_WATERFLOW= 0,
//	LWOBJ_SEW_READING_OBJ_DAILY_MAX_FLOW_RATE,
//	LWOBJ_SEW_READING_OBJ_TEMPERATURE,
//	LWOBJ_SEW_EVENT_CUSTOMER_LEAKAGE,
//	LWOBJ_SEW_EVENT_REVERSE_FLOW,
//	LWOBJ_SEW_EVENT_EMPTY_PIPE,
//	LWOBJ_MAX
//};

LWOBJ_Value_Type_t LWOBJ_ReadResource(LWOBJ_ObjType_t _objType, uint16_t _resourceId);
void LWOBJ_SEW_EVENT_Task(LWOBJ_Obj_t *pLwObj);
LWOBJ_Value_Type_t LWOBJ_ExecuteResource(LWOBJ_Obj_t *pLwObj, uint16_t _resourceId);

#endif /* NBIOT_LWM2M_LWOBJECT_H_ */
