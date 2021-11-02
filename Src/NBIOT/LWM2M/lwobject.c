/*
 * sewcobject.c
 *
 *  Created on: 9 Mar 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#include "common.h"
#include "lwobject.h"
#include "sensor.h"

__IO uint32_t vDummy= 0;

const LWOBJ_Resource_Attr_t LWOBJResourceAttr[LWOBJ_RESOURCE_NAME_MAX]= {
		{6000, LWOBJ_RESOURCE_OPERATION_READ, LWOBJ_RESOURCE_TYPE_INTEGER},
		{6001, LWOBJ_RESOURCE_OPERATION_READ, LWOBJ_RESOURCE_TYPE_INTEGER},
		{6002, LWOBJ_RESOURCE_OPERATION_READ, LWOBJ_RESOURCE_TYPE_STRING},
		{6003, LWOBJ_RESOURCE_OPERATION_READ, LWOBJ_RESOURCE_TYPE_INTEGER},
		{6004, LWOBJ_RESOURCE_OPERATION_READ, LWOBJ_RESOURCE_TYPE_INTEGER},
		{6005, LWOBJ_RESOURCE_OPERATION_READWRITE, LWOBJ_RESOURCE_TYPE_INTEGER},
		{6006, LWOBJ_RESOURCE_OPERATION_READ, LWOBJ_RESOURCE_TYPE_INTEGER},
		{6007, LWOBJ_RESOURCE_OPERATION_READWRITE, LWOBJ_RESOURCE_TYPE_BOOLEAN},
		{6008, LWOBJ_RESOURCE_OPERATION_EXECUTE, LWOBJ_RESOURCE_TYPE_NONE},
		{6009, LWOBJ_RESOURCE_OPERATION_READ, LWOBJ_RESOURCE_TYPE_OPAQUE},
		{6010, LWOBJ_RESOURCE_OPERATION_EXECUTE, LWOBJ_RESOURCE_TYPE_NONE},
		{6011, LWOBJ_RESOURCE_OPERATION_READWRITE, LWOBJ_RESOURCE_TYPE_INTEGER},
		{6012, LWOBJ_RESOURCE_OPERATION_READWRITE, LWOBJ_RESOURCE_TYPE_BOOLEAN},
		{6013, LWOBJ_RESOURCE_OPERATION_READ, LWOBJ_RESOURCE_TYPE_BOOLEAN},
		{6014, LWOBJ_RESOURCE_OPERATION_READWRITE, LWOBJ_RESOURCE_TYPE_FLOAT},
		{6015, LWOBJ_RESOURCE_OPERATION_READWRITE, LWOBJ_RESOURCE_TYPE_INTEGER},
		{6016, LWOBJ_RESOURCE_OPERATION_READWRITE, LWOBJ_RESOURCE_TYPE_FLOAT},
		{6017, LWOBJ_RESOURCE_OPERATION_READWRITE, LWOBJ_RESOURCE_TYPE_INTEGER},
		{6018, LWOBJ_RESOURCE_OPERATION_READWRITE, LWOBJ_RESOURCE_TYPE_INTEGER},
		{6019, LWOBJ_RESOURCE_OPERATION_READWRITE, LWOBJ_RESOURCE_TYPE_INTEGER},
		{6020, LWOBJ_RESOURCE_OPERATION_READWRITE, LWOBJ_RESOURCE_TYPE_INTEGER},
		{6021, LWOBJ_RESOURCE_OPERATION_READ, LWOBJ_RESOURCE_TYPE_INTEGER},
		{6022, LWOBJ_RESOURCE_OPERATION_EXECUTE, LWOBJ_RESOURCE_TYPE_NONE},
		{6023, LWOBJ_RESOURCE_OPERATION_READWRITE, LWOBJ_RESOURCE_TYPE_BOOLEAN},
		{6024, LWOBJ_RESOURCE_OPERATION_READ, LWOBJ_RESOURCE_TYPE_INTEGER},
		{6025, LWOBJ_RESOURCE_OPERATION_READ, LWOBJ_RESOURCE_TYPE_OPAQUE},
		{6026, LWOBJ_RESOURCE_OPERATION_EXECUTE, LWOBJ_RESOURCE_TYPE_NONE},
		{6027, LWOBJ_RESOURCE_OPERATION_EXECUTE, LWOBJ_RESOURCE_TYPE_NONE},
		{6028, LWOBJ_RESOURCE_OPERATION_READ, LWOBJ_RESOURCE_TYPE_INTEGER},
		{6029, LWOBJ_RESOURCE_OPERATION_READ, LWOBJ_RESOURCE_TYPE_OPAQUE},
		{6040, LWOBJ_RESOURCE_OPERATION_READWRITE, LWOBJ_RESOURCE_TYPE_FLOAT}
};

const LWOBJ_Obj_Attr_t LWOBJObjAttr[LWOBJ_OBJ_NAME_MAX]= {
		{
				SEW_READING_ObjType, 10266, 1.0, 14, /*there are 15 resource for this objects but bc66 can only support 14, thus we remove optional resource 6002(UTC offset)*/
				{
						{LWOBJ_RESOURCE_NAME_INTERVALPERIOD, false, .value.e= NULL},
						{LWOBJ_RESOURCE_NAME_INTERVALSTARTOFFSET, false, .value.e= NULL},
						//{LWOBJ_RESOURCE_NAME_INTERVALUTCOFFSET, false, .value.e= NULL},
						{LWOBJ_RESOURCE_NAME_INTERVALCOLLECTIONSTARTTIME, false, .value.e= NULL},
						{LWOBJ_RESOURCE_NAME_OLDESTRECORDEDINTERVAL, false, .value.e= NULL},
						{LWOBJ_RESOURCE_NAME_LASTDELIVEREDINTERVAL, false, .value.e= NULL},
						{LWOBJ_RESOURCE_NAME_LATESTRECORDEDINTERVAL, false, .value.e= NULL},
						{LWOBJ_RESOURCE_NAME_INTERVALDELIVERYMIDNIGHTALIGNED, false, .value.e= NULL},
						{LWOBJ_RESOURCE_NAME_INTERVALHISTORICALREAD, false, .value.e= NULL},
						{LWOBJ_RESOURCE_NAME_INTERVALHISTORICALREADPAYLOAD, false, .value.e= NULL},
						{LWOBJ_RESOURCE_NAME_INTERVALCHANGECONFIGURATION, false, .value.e= NULL},
						{LWOBJ_RESOURCE_NAME_START, false, .value.e= NULL},
						{LWOBJ_RESOURCE_NAME_STOP, false, .value.e= NULL},
						{LWOBJ_RESOURCE_NAME_STATUS, false, .value.e= NULL},
						{LWOBJ_RESOURCE_NAME_LATESTPAYLOAD, false, .value.e= NULL},
				}
		},
		{
				SEW_READING_ObjType, 10267, 1.0, 14, /*there are 15 resource for this objects but bc66 can only support 14, thus we remove optional resource 6002(UTC offset)*/
				{
						{LWOBJ_RESOURCE_NAME_INTERVALPERIOD, false, .value.e= NULL},
						{LWOBJ_RESOURCE_NAME_INTERVALSTARTOFFSET, false, .value.e= NULL},
						//{LWOBJ_RESOURCE_NAME_INTERVALUTCOFFSET, false, .value.e= NULL},
						{LWOBJ_RESOURCE_NAME_INTERVALCOLLECTIONSTARTTIME, false, .value.e= NULL},
						{LWOBJ_RESOURCE_NAME_OLDESTRECORDEDINTERVAL, false, .value.e= NULL},
						{LWOBJ_RESOURCE_NAME_LASTDELIVEREDINTERVAL, false, .value.e= NULL},
						{LWOBJ_RESOURCE_NAME_LATESTRECORDEDINTERVAL, false, .value.e= NULL},
						{LWOBJ_RESOURCE_NAME_INTERVALDELIVERYMIDNIGHTALIGNED, false, .value.e= NULL},
						{LWOBJ_RESOURCE_NAME_INTERVALHISTORICALREAD, false, .value.e= NULL},
						{LWOBJ_RESOURCE_NAME_INTERVALHISTORICALREADPAYLOAD, false, .value.e= NULL},
						{LWOBJ_RESOURCE_NAME_INTERVALCHANGECONFIGURATION, false, .value.e= NULL},
						{LWOBJ_RESOURCE_NAME_START, false, .value.e= NULL},
						{LWOBJ_RESOURCE_NAME_STOP, false, .value.e= NULL},
						{LWOBJ_RESOURCE_NAME_STATUS, false, .value.e= NULL},
						{LWOBJ_RESOURCE_NAME_LATESTPAYLOAD, false, .value.e= NULL},
				}
		},
		{
				SEW_READING_ObjType, 10268, 1.0, 14, /*there are 15 resource for this objects but bc66 can only support 14, thus we remove optional resource 6002(UTC offset)*/
				{
						{LWOBJ_RESOURCE_NAME_INTERVALPERIOD, false, .value.e= NULL},
						{LWOBJ_RESOURCE_NAME_INTERVALSTARTOFFSET, false, .value.e= NULL},
						//{LWOBJ_RESOURCE_NAME_INTERVALUTCOFFSET, false, .value.e= NULL},
						{LWOBJ_RESOURCE_NAME_INTERVALCOLLECTIONSTARTTIME, false, .value.e= NULL},
						{LWOBJ_RESOURCE_NAME_OLDESTRECORDEDINTERVAL, false, .value.e= NULL},
						{LWOBJ_RESOURCE_NAME_LASTDELIVEREDINTERVAL, false, .value.e= NULL},
						{LWOBJ_RESOURCE_NAME_LATESTRECORDEDINTERVAL, false, .value.e= NULL},
						{LWOBJ_RESOURCE_NAME_INTERVALDELIVERYMIDNIGHTALIGNED, false, .value.e= NULL},
						{LWOBJ_RESOURCE_NAME_INTERVALHISTORICALREAD, false, .value.e= NULL},
						{LWOBJ_RESOURCE_NAME_INTERVALHISTORICALREADPAYLOAD, false, .value.e= NULL},
						{LWOBJ_RESOURCE_NAME_INTERVALCHANGECONFIGURATION, false, .value.e= NULL},
						{LWOBJ_RESOURCE_NAME_START, false, .value.e= NULL},
						{LWOBJ_RESOURCE_NAME_STOP, false, .value.e= NULL},
						{LWOBJ_RESOURCE_NAME_STATUS, false, .value.e= NULL},
						{LWOBJ_RESOURCE_NAME_LATESTPAYLOAD, false, .value.e= NULL},
				}
		}
};

uint16_t LWOBJ_Obj_GetId(LWOBJ_Obj_Name_t _objName)
{

}

LWOBJ_Value_Type_t LWOBJ_ReadResource(LWOBJ_ObjType_t _objType, uint16_t _resourceId)
{
	switch(_objType)
	{
		case IPSO_ObjType:
			switch(_resourceId)
			{
			}
			break;

		case SEW_READING_ObjType:
			switch(_resourceId)
			{
			}
			break;

		case SEW_EVENT_ObjType:
			switch(_resourceId)
			{
				case 6011:

					break;
				case 6012:
					break;
				case 6013:
					break;
				case 6014:
					break;
				case 6015:
					break;
				case 6016:
					break;
				case 6017:
					break;
				case 6018:
					break;
				case 6019:
					break;
				case 6020:
					break;
				case 6021:
					break;
				case 6022:
					break;
				case 6023:
					break;
				case 6024:
					break;
				case 6025:
					break;
			}
			break;
	}
}

float LWOBJ_SEW_GetPhysicalResourceValue(uint16_t _lwObjId)
{
	float _value= -1;
	switch(_lwObjId)
	{
		case 10266:
			_value= PULSER_Value_Get()/ 1.0;/*convert to float*/
			break;
		case 10278:
			_value= SENSOR_GetValue(INTERNAL_MAXTEMPERATURE_Sensor);
			break;
		default:
			break;
	}
	return _value;
}

void *LWOBJ_GetResourceValueReference(LWOBJ_Obj_t *pLwObj, uint16_t _resourceId)
{
	for(int i= 0; i< pLwObj->resourceCount; i++)
	{
		if(_resourceId== pLwObj->resource[i].attr.id)
		{
			switch(pLwObj->resource[i].attr.type)
			{
				case LWOBJ_RESOURCE_TYPE_STRING:
					return &(pLwObj->resource[i].value.s);

				case LWOBJ_RESOURCE_TYPE_OPAQUE:
					return &(pLwObj->resource[i].value.o);

				case LWOBJ_RESOURCE_TYPE_BOOLEAN:
					return &(pLwObj->resource[i].value.b);

				case LWOBJ_RESOURCE_TYPE_INTEGER:
					return &(pLwObj->resource[i].value.i);

				case LWOBJ_RESOURCE_TYPE_FLOAT:
					return &(pLwObj->resource[i].value.f);

				case LWOBJ_RESOURCE_TYPE_OBJLINK:
					return &(pLwObj->resource[i].value.l);

				case LWOBJ_RESOURCE_TYPE_NONE:
					return &(pLwObj->resource[i].value.e);
			}
		}
	}

	vDummy= 0;
	return (void *)&vDummy;
}

LWOBJ_Resource_t eDummyResource;

LWOBJ_Resource_t *LWOBJ_GetResource(LWOBJ_Obj_t *pLwObj, uint16_t _resourceId)
{
	for(int i= 0; i< pLwObj->resourceCount; i++)
	{
		if(_resourceId== pLwObj->resource[i].attr.id)
		{
			return &(pLwObj->resource[i]);
		}
	}

	return &eDummyResource;
}

void *LWOBJ_GetResourc(LWOBJ_Obj_t *pLwObj, uint16_t _resourceId)
{
	for(int i= 0; i< pLwObj->resourceCount; i++)
	{
		if(_resourceId== pLwObj->resource[i].attr.id)
		{
			switch(pLwObj->resource[i].attr.type)
			{
				case LWOBJ_RESOURCE_TYPE_STRING:
					return &(pLwObj->resource[i].value.s);

				case LWOBJ_RESOURCE_TYPE_OPAQUE:
					return &(pLwObj->resource[i].value.o);

				case LWOBJ_RESOURCE_TYPE_BOOLEAN:
					return &(pLwObj->resource[i].value.b);

				case LWOBJ_RESOURCE_TYPE_INTEGER:
					return &(pLwObj->resource[i].value.i);

				case LWOBJ_RESOURCE_TYPE_FLOAT:
					return &(pLwObj->resource[i].value.f);

				case LWOBJ_RESOURCE_TYPE_OBJLINK:
					return &(pLwObj->resource[i].value.l);

				case LWOBJ_RESOURCE_TYPE_NONE:
					return &(pLwObj->resource[i].value.e);
			}
		}
	}

	vDummy= 0;
	return (void *)&vDummy;
}

void LWOBJ_IPSO_Task(LWOBJ_Obj_t *pLwObj)
{

}

void LWOBJ_SEW_READING_Task(LWOBJ_Obj_t *pLwObj)
{
	float _physicalResource= LWOBJ_SEW_GetPhysicalResourceValue(pLwObj->id);
	uint32_t *_period= (uint32_t *)LWOBJ_GetResourceValueReference(pLwObj, 6000);
	uint32_t *_startOffset= (uint32_t *)LWOBJ_GetResourceValueReference(pLwObj, 6001);
	uint8_t **_utcOffset= (uint8_t *)LWOBJ_GetResourceValueReference(pLwObj, 6002);
	uint32_t _collectionStartTime= (uint32_t *)LWOBJ_GetResourceValueReference(pLwObj, 6003);
	uint32_t _oldestRecorded= (uint32_t *)LWOBJ_GetResourceValueReference(pLwObj, 6004);
	uint32_t _lastDelivered= (uint32_t *)LWOBJ_GetResourceValueReference(pLwObj, 6005);
	uint32_t _latestRecorded= (uint32_t *)LWOBJ_GetResourceValueReference(pLwObj, 6006);
	bool _midnightAligned= (bool *)LWOBJ_GetResourceValueReference(pLwObj, 6007);
	///interval historical read 6008 (exe)
	///interval historical read payload 6009 (opaque)
	///interval change configuration 6010 (exe)
	///start 6026 (exe)
	///stop 6027 (exe)
	uint32_t *_status= (uint32_t *)LWOBJ_GetResourceValueReference(pLwObj, 6028);/*logstatus: 0b1 running, 0b0 stopped, 0b10 contain valid data, 0b00 no valid data, 0b100 error during data collection, 0b000 no error.*/
	///latest payload 6029 (opaque)

	switch(pLwObj->state)
	{
		case 0:/*not enabled*/
			break;
		case 1:
			pLwObj->state= 2;
			*_status= 0b1;/*running*/
		case 2:/*enabled but waiting to start*/
			if(UTILI_secondsSinceMidnight()== *_startOffset)
			{
				pLwObj->state= 3;
			}
			else
			{
				break;
			}
		case 3:/*started*/
			*_status|= 0b10;/*contains valid data*/
			break;
		default:
			break;
	}
}

void LWOBJ_SEW_EVENT_Task(LWOBJ_Obj_t *pLwObj)
{
	float _physicalResource= LWOBJ_SEW_GetPhysicalResourceValue(pLwObj->id);
	uint32_t *_type= (uint32_t *)LWOBJ_GetResourceValueReference(pLwObj, 6011);
	uint8_t *_realtime= (uint8_t *)LWOBJ_GetResourceValueReference(pLwObj, 6012);
	uint8_t *_state= (uint8_t *)LWOBJ_GetResourceValueReference(pLwObj, 6013);
	bool _stateIsObserved= LWOBJ_GetResource(pLwObj, 6013)->observe;
	bool *_stateNotify= &(LWOBJ_GetResource(pLwObj, 6013)->notify);
	float *_setThreshold= (float *)LWOBJ_GetResourceValueReference(pLwObj, 6014);
	uint32_t *_setOperator= (uint32_t *)LWOBJ_GetResourceValueReference(pLwObj, 6015);
	float *_clearThreshold= (float *)LWOBJ_GetResourceValueReference(pLwObj, 6016);
	uint32_t *_clearOperator= (uint32_t *)LWOBJ_GetResourceValueReference(pLwObj, 6017);
	uint32_t *_maxCount= (uint32_t *)LWOBJ_GetResourceValueReference(pLwObj, 6018);
	uint32_t *_maxPeriod= (uint32_t *)LWOBJ_GetResourceValueReference(pLwObj, 6019);
	uint32_t *_latestDelivered= (uint32_t *)LWOBJ_GetResourceValueReference(pLwObj, 6020);
	uint32_t *_latestRecorded= (uint32_t *)LWOBJ_GetResourceValueReference(pLwObj, 6021);
	bool _latestRecordedIsObserved= LWOBJ_GetResource(pLwObj, 6021)->observe;
	//void (*Clear)(void)= (float *)LWOBJ_GetResourceValueReference(pLwObj, 6022);
	uint8_t *_autoClear= (uint8_t *)LWOBJ_GetResourceValueReference(pLwObj, 6023);
	uint8_t *_eventCode= (uint8_t *)LWOBJ_GetResourceValueReference(pLwObj, 6024);
	bool _eventCodeIsObserved= LWOBJ_GetResource(pLwObj, 6024)->observe;
	//uint8_t latestPayload[LWOBJ_CFG_SEW_EVENT_LATEST_PAYLOAD_SIZE]= (float *)LWOBJ_GetResourceValueReference(pLwObj, 6014);
	uint8_t _prevState= *_state;
	uint8_t _currState= *_state;

	if((0== *_setOperator)&& (_physicalResource> *_setThreshold))
	{
		_currState= 1;
	}
	else if((1== *_setOperator)&& (_physicalResource< *_setThreshold))
	{
		_currState= 1;
	}

	if((0== *_clearOperator)&& (_physicalResource>= *_clearThreshold))
	{
		_currState= 0;
	}
	else if((1== *_clearOperator)&& (_physicalResource<= *_clearThreshold))
	{
		_currState= 0;
	}

	if(_currState!= _prevState)
	{
		/*reset event count when "max event allowed in a period" timer elapsed*/
		if((time(NULL)- pLwObj->maxEventTimestamp)> *_maxPeriod)
		{
			pLwObj->maxEventTimestamp= time(NULL);
			pLwObj->eventCount= 0;
		}
		else if(0== *_maxCount)
		{
			pLwObj->eventCount= 0;
		}

		if((0== *_maxCount)
			||((0!= *_maxCount)&& (pLwObj->eventCount< *_maxCount))
		)
		{
			(pLwObj->eventCount)++;
			*_state= _currState;
			*_latestRecorded= time(NULL);

			if(true== _stateIsObserved)
			{
				*_stateNotify= true;
			}

			if(1== *_realtime)
			{
				pLwObj->notify= true;/*global object notify*/
			}

			/*append log*/
			LWOBJ_Sew_Event_Record_t _record = {2, time(NULL), _currState, _physicalResource};
			QUEUE_FIFO_Push(&(pLwObj->log.queue), (void *)&_record);
		}
	}
}

void LWOBJ_PeriodicActivity_Task(LWOBJ_Obj_t *pLwObj)
{
	float _physicalResource= LWOBJ_SEW_GetPhysicalResourceValue(pLwObj->id);
	uint32_t *_period= (uint32_t *)LWOBJ_GetResourceValueReference(pLwObj, 6000);
	uint32_t *_startOffset= (uint32_t *)LWOBJ_GetResourceValueReference(pLwObj, 6001);
	uint8_t **_utcOffset= (uint8_t *)LWOBJ_GetResourceValueReference(pLwObj, 6002);
	uint32_t _collectionStartTime= (uint32_t *)LWOBJ_GetResourceValueReference(pLwObj, 6003);
	uint32_t _oldestRecorded= (uint32_t *)LWOBJ_GetResourceValueReference(pLwObj, 6004);
	uint32_t _lastDelivered= (uint32_t *)LWOBJ_GetResourceValueReference(pLwObj, 6005);
	uint32_t _latestRecorded= (uint32_t *)LWOBJ_GetResourceValueReference(pLwObj, 6006);
	bool _midnightAligned= (bool *)LWOBJ_GetResourceValueReference(pLwObj, 6007);
	///interval historical read 6008 (exe)
	///interval historical read payload 6009 (opaque)
	///interval change configuration 6010 (exe)
	///start 6026 (exe)
	///stop 6027 (exe)
	uint32_t *_status= (uint32_t *)LWOBJ_GetResourceValueReference(pLwObj, 6028);/*logstatus: 0b1 running, 0b0 stopped, 0b10 contain valid data, 0b00 no valid data, 0b100 error during data collection, 0b000 no error.*/
	///latest payload 6029 (opaque)

	switch(pLwObj->state)
	{
		case 0:/*not enabled*/
			break;
		case 1:
			pLwObj->state= 2;
			*_status= 0b1;/*running*/
		case 2:/*enabled but waiting to start*/
			if(UTILI_secondsSinceMidnight()== *_startOffset)
			{
				pLwObj->state= 3;
			}
			else
			{
				break;
			}
		case 3:/*started*/
			*_status|= 0b10;/*contains valid data*/
			break;
		default:
			break;
	}
}

void LWOBJ_DataMonitoring_Task(LWOBJ_Obj_t *pLwObj)
{
}

LWOBJ_Value_Type_t LWOBJ_ExecuteResource(LWOBJ_Obj_t *pLwObj, uint16_t _resourceId)
{
	switch(pLwObj->type)
	{
		case IPSO_ObjType:
			switch(_resourceId)
			{
			}
			break;

		case SEW_READING_ObjType:
			switch(_resourceId)
			{
			}
			break;

		case SEW_EVENT_ObjType:
			switch(_resourceId)
			{
				case 6022:
				{
					uint8_t *_state= (uint8_t *)LWOBJ_GetResourceValueReference(pLwObj, 6013);
					*_state= 0;/*clear alarm state*/
					break;
				}
			}
			break;

			case PERIODIC_ACTIVITY_ObjType:
			{

			}
			break;

			case DATA_MONITORING_ObjType:
			{

			}
			break;
	}
}

void LWOBJ_Init(void)
{
	for(int i= 0; i< LWOBJ_OBJ_NAME_MAX; i++)
	{
		switch(config.nbiot.lwm2m.lwObj[i].type)
		{
			case IPSO_ObjType:
				break;

			case SEW_READING_ObjType:
				{
					QUEUE_FIFO_Init(&(config.nbiot.lwm2m.lwObj[i].log.queue), (uint8_t *)(config.nbiot.lwm2m.lwObj[i].log.sewReadings),
							sizeof(LWOBJ_Sew_Reading_Record_t), LWOBJ_CFG_LWOBJ_RECORD_COUNT);
				}
				break;

			case SEW_EVENT_ObjType:
				{
					QUEUE_FIFO_Init(&(config.nbiot.lwm2m.lwObj[i].log.queue), (uint8_t *)(config.nbiot.lwm2m.lwObj[i].log.sewEvents),
							sizeof(LWOBJ_Sew_Event_Record_t), LWOBJ_CFG_LWOBJ_RECORD_COUNT);
				}
				break;

			case PERIODIC_ACTIVITY_ObjType:
				{
					PRACT_Init(&(config.nbiot.lwm2m.lwObj[i]));
				}
				break;

			case DATA_MONITORING_ObjType:
				{
					DTMON_Init(&(config.nbiot.lwm2m.lwObj[i]));
				}
				break;

		}
	}
}

void LWOBJ_Task(void)
{
	for(int i= 0; i< LWOBJ_OBJ_NAME_MAX; i++)
	{
		switch(config.nbiot.lwm2m.lwObj[i].type)
		{
			case IPSO_ObjType:
				break;

			case SEW_READING_ObjType:
				LWOBJ_SEW_READING_Task(&(config.nbiot.lwm2m.lwObj[i]));
				break;

			case SEW_EVENT_ObjType:
				LWOBJ_SEW_EVENT_Task(&(config.nbiot.lwm2m.lwObj[i]));
				break;

			case PERIODIC_ACTIVITY_ObjType:
				{
					PRACT_Task(&(config.nbiot.lwm2m.lwObj[i]));
				}
				break;

			case DATA_MONITORING_ObjType:
				{
					DTMON_Task(&(config.nbiot.lwm2m.lwObj[i]));
				}
				break;

		}
	}
}

uint8_t LWOBJ_TaskState(void)
{

}





