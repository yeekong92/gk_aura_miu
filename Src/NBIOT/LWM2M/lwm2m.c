/*
 * nbiotlwm2m.c
 *
 *  Created on: 14 Feb 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#include "common.h"
#include "lwm2m.h"
#include "bc66link.h"
#include "logger.h"
#include "printf.h"
#include "sensor.h"
#include "periodicactivity.h"
#include "datamonitoring.h"

__IO static BC66LINK_Transaction_t eBc66Trx= {
		.type= BC66LINK_TRANSACTION_TYPE_LWM2M,
		.timeout= 20000,
		.TransactionCompletedCb= NULL,
};
__IO static LOGGER_Transaction_t eLoggerTrx;
__IO static char pucValueBuffer[512];
__IO static LWM2M_LWM2M_Request_t eRequest;

static bool bIsRegistered= false;

/*temp*/
bool LWM2M_IsRegistered(void)
{
	return bIsRegistered;
}

cbor_stream_t sCborStream;
uint8_t aCborBuffer[LWOBJ_CFG_LWOBJ_CBOR_BUFFER_SIZE];

void LWM2M_FillValues(LWOBJ_Obj_t *_lwObj, uint16_t _resourceNo, char *_buffer, uint16_t *_len)
{
	switch(_lwObj->resource[_resourceNo].attr.type)
	{
		case STRING_ResourceType:
			sprintf(_buffer, "%s", _lwObj->resource[_resourceNo].value.string);
			*_len= strlen(_buffer);
			break;
		case OPAQUE_ResourceType:
			switch(_lwObj->type)
			{
//				case SEW_EVENT_ObjType:
//				{
//					cbor_stream_t *cborstream= &sCborStream;
//					uint8_t *cborbuf= aCborBuffer;
//					uint16_t _size= LWOBJ_CFG_LWOBJ_CBOR_BUFFER_SIZE;
//
//					cborbuf[0]= 2;//First character of the payload buffer is a binary constant value of 2(Represents OMA-LwM2M CBOR format)
//					cborbuf++;
//					_size--;
//					cbor_init(&sCborStream, cborbuf, _size);
//					uint16_t _count= _lwObj->log.queue.elementCount;
//					int event_code = 1;
//					int event_type = 2;
//					if(1== _count)
//					{
//						LWOBJ_Sew_Event_Record_t *_record = (LWOBJ_Sew_Event_Record_t *) QUEUE_FIFO_Pop(&(_lwObj->log.queue));
//						/*single header*/
//						cbor_serialize_array(cborstream, 4);
//						cbor_serialize_int(cborstream, event_code);
//						cbor_serialize_int(cborstream, event_type);
//						cbor_serialize_int64_t(cborstream, _record->timestamp);
//						cbor_serialize_int(cborstream, _record->state);
//					}
//					else if(1< _count)
//					{
//						/*array header*/
//						  cbor_serialize_array(cborstream, 3);
//						  cbor_serialize_int(cborstream, event_code);
//						  cbor_serialize_int(cborstream, event_type);
//						  cbor_serialize_array(cborstream, _count);// Opening Definite Array of State Change Logs
//
//							for(int i= 0; i< _count; i++)
//							{
//								LWOBJ_Sew_Event_Record_t *_record = (LWOBJ_Sew_Event_Record_t *) QUEUE_FIFO_Pop(&(_lwObj->log.queue));
//								cbor_serialize_array(cborstream, 3);
//								cbor_serialize_int64_t(cborstream, _record->timestamp);
//								cbor_serialize_int(cborstream, _record->state);
//								cbor_serialize_int(cborstream, (uint16_t) _record->value);
//							}
//					}
//					UTILI_BytesToHexString(aCborBuffer, cborstream->pos+ 1/*we set offset zero to 0x02*/, _buffer);
//					*_len=  cborstream->pos+ 1;
//				}
//
//				break;
			default:
				sprintf(_buffer, "02",  _lwObj->resource[_resourceNo].value.opaque);
				*_len= strlen(_buffer)/ 2;
				break;
			}
			break;
		case BOOLEAN_ResourceType:
			sprintf(_buffer, "%d", _lwObj->resource[_resourceNo].value.boolean);
			*_len= strlen(_buffer);
			break;
		case INTEGER_ResourceType:
			sprintf(_buffer, "%d", _lwObj->resource[_resourceNo].value.integer);
			*_len= strlen(_buffer);
			break;
		case FLOAT_ResourceType:
			sprintf(_buffer, "%f", _lwObj->resource[_resourceNo].value.single);
			*_len= strlen(_buffer);
			break;
		case OBJLINK_ResourceType:
			break;
		case NONE_ResourceType:
			break;
	}
}

void LWM2M_WriteValues(LWOBJ_Obj_t *_lwObj, uint16_t _resourceNo, char *_value, uint16_t _valueLen)
{
	switch(_lwObj->resource[_resourceNo].attr.type)
	{
		case STRING_ResourceType:
			memcpy(_lwObj->resource[_resourceNo].value.string, _value, _valueLen);
			_lwObj->resource[_resourceNo].valueLen= _valueLen;
			break;
		case OPAQUE_ResourceType:
			memcpy(_lwObj->resource[_resourceNo].value.opaque, _value, _valueLen);
			_lwObj->resource[_resourceNo].valueLen= _valueLen;
			break;
		case BOOLEAN_ResourceType:
			_lwObj->resource[_resourceNo].value.boolean= (0== _value[0])?false: true;
			break;
		case INTEGER_ResourceType:
			_lwObj->resource[_resourceNo].value.integer= 0;
			for(int i= 0; i<_valueLen; i++)
			{
				_lwObj->resource[_resourceNo].value.integer|= (_value[((_valueLen- 1)- i)]<< (i* 8));
			}
			break;
		case FLOAT_ResourceType:
			{
				uint8_t _temp[8]= {0};
				double *_p= (double *)_temp;
				for(int i= 0; i<_valueLen; i++)
				{
					_temp[i]= _value[(_valueLen- 1)- i];
				}
				_lwObj->resource[_resourceNo].value.single= (float)(*_p);
			}
			break;
		case OBJLINK_ResourceType:
			break;
		case NONE_ResourceType:
			break;
	}
}

void LWM2M_WriteRequest(void *_param)
{
	if(eRequest.resourceIndex!= eRequest.resourceCount)/*still have unfinished business, ignore*/
	{
		return;
	}

	BC66LINK_LWM2M_Request_t *_request= (BC66LINK_LWM2M_Request_t *)_param;
	eRequest.lwm2mType= BC66LINK_LWM2M_WRITE_RESPONSE;
	eRequest.messageId= _request->messageId;
	eRequest.objectId= _request->objectId;
	eRequest.instanceId= _request->instanceId;
	eRequest.resourceIndex= 0;
	eRequest.resourceCount= 1;
	eRequest.resourceIds[eRequest.resourceIndex]= _request->resourceId;
	eRequest.valueType= _request->valueType;
	eRequest.len= _request->len;
	memcpy(eRequest.value, _request->value, _request->len);
	eRequest.index= _request->index;
}

void LWM2M_ReadRequest(void *_param)
{
	if(eRequest.resourceIndex!= eRequest.resourceCount)/*still have unfinished business, ignore*/
	{
		return;
	}

	BC66LINK_LWM2M_Request_t *_request= (BC66LINK_LWM2M_Request_t *)_param;
	eRequest.lwm2mType= BC66LINK_LWM2M_READ_RESPONSE;
	eRequest.messageId= _request->messageId;
	eRequest.objectId= _request->objectId;
	eRequest.instanceId= _request->instanceId;
	eRequest.resourceIndex= 0;
	eRequest.resourceCount= 1;
	eRequest.resourceIds[eRequest.resourceIndex]= _request->resourceId;
}

void LWM2M_ObserveRequest(void *_param)
{
	if(eRequest.resourceIndex!= eRequest.resourceCount)/*still have unfinished business, ignore*/
	{
		return;
	}

	BC66LINK_LWM2M_Request_t *_request= (BC66LINK_LWM2M_Request_t *)_param;
	eRequest.lwm2mType= BC66LINK_LWM2M_OBSERVE_RESPONSE;
	eRequest.messageId= _request->messageId;
	eRequest.objectId= _request->objectId;
	eRequest.instanceId= _request->instanceId;
	eRequest.resourceIndex= 0;
	eRequest.resourceCount= 1;
	eRequest.resourceIds[eRequest.resourceIndex]= _request->resourceId;
	eRequest.flag= _request->flag;
}

void LWM2M_ExecuteRequest(void *_param)
{
	if(eRequest.resourceIndex!= eRequest.resourceCount)/*still have unfinished business, ignore*/
	{
		return;
	}

	BC66LINK_LWM2M_Request_t *_request= (BC66LINK_LWM2M_Request_t *)_param;
	eRequest.lwm2mType= BC66LINK_LWM2M_EXECUTE_RESPONSE;
	eRequest.messageId= _request->messageId;
	eRequest.objectId= _request->objectId;
	eRequest.instanceId= _request->instanceId;
	eRequest.resourceIndex= 0;
	eRequest.resourceCount= 1;
	eRequest.resourceIds[eRequest.resourceIndex]= _request->resourceId;
}

void LWM2M_ProcessWriteRequest(void)
{
	eBc66Trx.lwm2m.WriteResponse.messageId= eRequest.messageId;
	eBc66Trx.lwm2m.WriteResponse.result= BC66LINK_LWM2M_REQUEST_RESULT_NOTFOUND;

	for(int i= 0; i< MAX_ObjName; i++)
	{
		if(eRequest.objectId== config.nbiot.lwm2m.lwObj[i].id)
		{
			for(int j= 0; j< config.nbiot.lwm2m.lwObj[i].resourceCount; j++)
			{
				if(eRequest.resourceIds[eRequest.resourceIndex]== config.nbiot.lwm2m.lwObj[i].resource[j].attr.id)
				{
					if((READWRITE_ResourceOperation!= config.nbiot.lwm2m.lwObj[i].resource[j].attr.operation)
							||((STRING_ResourceType== config.nbiot.lwm2m.lwObj[i].resource[j].attr.type)&& (eRequest.len> config.nbiot.lwm2m.lwObj[i].resource[j].valueMaxLen))
							||((OPAQUE_ResourceType== config.nbiot.lwm2m.lwObj[i].resource[j].attr.type)&& (eRequest.len> config.nbiot.lwm2m.lwObj[i].resource[j].valueMaxLen))
					  )
					{
						eBc66Trx.lwm2m.WriteResponse.result= BC66LINK_LWM2M_REQUEST_RESULT_BADREQUEST;
						break;
					}
					else
					{
						LWM2M_WriteValues(&config.nbiot.lwm2m.lwObj[i], j, (char *) eRequest.value, eRequest.len);
						eBc66Trx.lwm2m.ExecuteResponse.result= BC66LINK_LWM2M_REQUEST_RESULT_CHANGED;
						break;
					}
				}
			}

			break;
		}
	}

	eBc66Trx.lwm2mType= eRequest.lwm2mType;
	if(SUCCESS== BC66LINK_Enqueue(&eBc66Trx))
	{
		eRequest.resourceIndex++;
	}

}

void LWM2M_ProcessReadRequest(void)
{
process_read_request_restart:
	eBc66Trx.lwm2m.ReadResponse.messageId= eRequest.messageId;
	eBc66Trx.lwm2m.ReadResponse.result= BC66LINK_LWM2M_REQUEST_RESULT_NOTFOUND;
	eBc66Trx.lwm2m.ReadResponse.objectId= eRequest.objectId;
	eBc66Trx.lwm2m.ReadResponse.instanceId= eRequest.instanceId;
	eBc66Trx.lwm2m.ReadResponse.resourceId= eRequest.resourceIds[eRequest.resourceIndex];
	eBc66Trx.lwm2m.ReadResponse.valueType= BC66LINK_LWM2M_VALUE_TYPE_STRING;/*default for not found result*/
	sprintf((char *)pucValueBuffer, "0");/*default for not found result*/
	eBc66Trx.lwm2m.ReadResponse.len= 1;/*default for not found result*/
	eBc66Trx.lwm2m.ReadResponse.value= (char *)pucValueBuffer;
	eBc66Trx.lwm2m.ReadResponse.index= (eRequest.resourceCount- eRequest.resourceIndex)- 1;

	for(int i= 0; i< MAX_ObjName; i++)
	{
		if(eRequest.objectId== config.nbiot.lwm2m.lwObj[i].id)
		{
			if(-1== eRequest.resourceIds[eRequest.resourceIndex])/*read all resource*/
			{
				eRequest.resourceCount= 0;
				for(int j= 0; j< config.nbiot.lwm2m.lwObj[i].resourceCount; j++)
				{
					if((READ_ResourceOperation== config.nbiot.lwm2m.lwObj[i].resource[j].attr.operation)|| (READWRITE_ResourceOperation== config.nbiot.lwm2m.lwObj[i].resource[j].attr.operation))
					eRequest.resourceIds[eRequest.resourceCount++]= config.nbiot.lwm2m.lwObj[i].resource[j].attr.id;
				}
				goto process_read_request_restart;
			}
			else
			{
				for(int j= 0; j< config.nbiot.lwm2m.lwObj[i].resourceCount; j++)
				{
					if(eRequest.resourceIds[eRequest.resourceIndex]== config.nbiot.lwm2m.lwObj[i].resource[j].attr.id)
					{
						if((OBJLINK_ResourceType== config.nbiot.lwm2m.lwObj[i].resource[j].attr.type)
								|| (NONE_ResourceType== config.nbiot.lwm2m.lwObj[i].resource[j].attr.type))
						{
							eBc66Trx.lwm2m.ReadResponse.result= BC66LINK_LWM2M_REQUEST_RESULT_BADREQUEST;
							eBc66Trx.lwm2m.ReadResponse.len= 0;
						}
						else
						{
							eBc66Trx.lwm2m.ReadResponse.result= BC66LINK_LWM2M_REQUEST_RESULT_CONTENT;
							eBc66Trx.lwm2m.ReadResponse.valueType= (BC66LINK_LWM2M_Value_Type_t)config.nbiot.lwm2m.lwObj[i].resource[j].attr.type;
							LWM2M_FillValues(&config.nbiot.lwm2m.lwObj[i], j, (char *) pucValueBuffer, &(eBc66Trx.lwm2m.ReadResponse.len));
						}

						break;
					}
				}
			}

			break;
		}
	}

	eBc66Trx.lwm2mType= eRequest.lwm2mType;
	if(SUCCESS== BC66LINK_Enqueue(&eBc66Trx))
	{
		eRequest.resourceIndex++;
	}
}

void LWM2M_ProcessObserveRequest(void)
{
process_observe_request_restart:
	eBc66Trx.lwm2m.ObserveResponse.messageId= eRequest.messageId;
	eBc66Trx.lwm2m.ObserveResponse.result= BC66LINK_LWM2M_REQUEST_RESULT_NOTFOUND;
	eBc66Trx.lwm2m.ObserveResponse.objectId= eRequest.objectId;
	eBc66Trx.lwm2m.ObserveResponse.instanceId= eRequest.instanceId;
	eBc66Trx.lwm2m.ObserveResponse.resourceId= eRequest.resourceIds[eRequest.resourceIndex];
	eBc66Trx.lwm2m.ObserveResponse.valueType= BC66LINK_LWM2M_VALUE_TYPE_STRING;/*default for not found result*/
	sprintf((char *)pucValueBuffer, "0");/*default for not found result*/
	eBc66Trx.lwm2m.ObserveResponse.len= 1;/*default for not found result*/
	eBc66Trx.lwm2m.ObserveResponse.value= (char *)pucValueBuffer;
	eBc66Trx.lwm2m.ObserveResponse.index= (eRequest.resourceCount- eRequest.resourceIndex)- 1;

	for(int i= 0; i< MAX_ObjName; i++)
	{
		if(eRequest.objectId== config.nbiot.lwm2m.lwObj[i].id)
		{
			if(-1== eRequest.resourceIds[eRequest.resourceIndex])/*read all resource*/
			{
				eRequest.resourceCount= 0;
				for(int j= 0; j< config.nbiot.lwm2m.lwObj[i].resourceCount; j++)
				{
					if((READ_ResourceOperation== config.nbiot.lwm2m.lwObj[i].resource[j].attr.operation)|| (READWRITE_ResourceOperation== config.nbiot.lwm2m.lwObj[i].resource[j].attr.operation))
					eRequest.resourceIds[eRequest.resourceCount++]= config.nbiot.lwm2m.lwObj[i].resource[j].attr.id;
				}
				goto process_observe_request_restart;
			}
			else
			{
				for(int j= 0; j< config.nbiot.lwm2m.lwObj[i].resourceCount; j++)
				{
					if(eRequest.resourceIds[eRequest.resourceIndex]== config.nbiot.lwm2m.lwObj[i].resource[j].attr.id)
					{
						if((OBJLINK_ResourceType== config.nbiot.lwm2m.lwObj[i].resource[j].attr.type)
								|| (NONE_ResourceType== config.nbiot.lwm2m.lwObj[i].resource[j].attr.type))
						{
							eBc66Trx.lwm2m.ObserveResponse.result= BC66LINK_LWM2M_REQUEST_RESULT_BADREQUEST;
							eBc66Trx.lwm2m.ObserveResponse.len= 0;
						}
						else
						{
							eBc66Trx.lwm2m.ObserveResponse.result= BC66LINK_LWM2M_REQUEST_RESULT_CONTENT;
							eBc66Trx.lwm2m.ObserveResponse.valueType= (BC66LINK_LWM2M_Value_Type_t)config.nbiot.lwm2m.lwObj[i].resource[j].attr.type;
							config.nbiot.lwm2m.lwObj[i].resource[j].observe= (0== eRequest.flag)? true: false;
							LWM2M_FillValues(&config.nbiot.lwm2m.lwObj[i], j, (char *) pucValueBuffer, &(eBc66Trx.lwm2m.ObserveResponse.len));
						}

						break;
					}
				}
			}

			break;
		}
	}

	eBc66Trx.lwm2mType= eRequest.lwm2mType;
	if(SUCCESS== BC66LINK_Enqueue(&eBc66Trx))
	{
		eRequest.resourceIndex++;
	}
}

void LWM2M_ProcessExecuteRequest(void)
{
	eBc66Trx.lwm2m.ExecuteResponse.messageId= eRequest.messageId;
	eBc66Trx.lwm2m.ExecuteResponse.result= BC66LINK_LWM2M_REQUEST_RESULT_NOTFOUND;

	for(int i= 0; i< MAX_ObjName; i++)
	{
		if(eRequest.objectId== config.nbiot.lwm2m.lwObj[i].id)
		{
			for(int j= 0; j< config.nbiot.lwm2m.lwObj[i].resourceCount; j++)
			{
				if(eRequest.resourceIds[eRequest.resourceIndex]== config.nbiot.lwm2m.lwObj[i].resource[j].attr.id)
				{
					config.nbiot.lwm2m.lwObj[i].resource[j].value.execute(&(config.nbiot.lwm2m.lwObj[i]), config.nbiot.lwm2m.lwObj[i].resource[j].attr.id);/*execute*/
					eBc66Trx.lwm2m.ExecuteResponse.result= BC66LINK_LWM2M_REQUEST_RESULT_CHANGED;
					break;
				}
			}

			break;
		}
	}

	eBc66Trx.lwm2mType= eRequest.lwm2mType;
	if(SUCCESS== BC66LINK_Enqueue(&eBc66Trx))
	{
		eRequest.resourceIndex++;
	}
}

void LWM2M_ProcessNotify(void)
{
	static uint8_t _i= 0;
	static uint8_t _j= 0;

	for(; _i< MAX_ObjName; _i++)
	{
		for(; _j< config.nbiot.lwm2m.lwObj[_i].resourceCount; _j++)
		{
			if(true== config.nbiot.lwm2m.lwObj[_i].resource[_j].notify)
			{
				eBc66Trx.lwm2mType= BC66LINK_LWM2M_NOTIFY;
				eBc66Trx.lwm2m.Notify.objectId= config.nbiot.lwm2m.lwObj[_i].id;
				eBc66Trx.lwm2m.Notify.instanceId= config.nbiot.lwm2m.lwObj[_i].instance;
				eBc66Trx.lwm2m.Notify.resourceId= config.nbiot.lwm2m.lwObj[_i].resource[_j].attr.id;
				eBc66Trx.lwm2m.Notify.valueType= (BC66LINK_LWM2M_Value_Type_t)config.nbiot.lwm2m.lwObj[_i].resource[_j].attr.type;
				eBc66Trx.lwm2m.Notify.value= (char *)pucValueBuffer;
				eBc66Trx.lwm2m.Notify.index= 0;
				eBc66Trx.lwm2m.Notify.ack= 1;
				eBc66Trx.lwm2m.Notify.raiFlag= 1;


				if(eRequest.resourceIds[eRequest.resourceIndex]== config.nbiot.lwm2m.lwObj[_i].resource[_j].attr.id)
				{
					eBc66Trx.lwm2m.Notify.valueType= (BC66LINK_LWM2M_Value_Type_t)config.nbiot.lwm2m.lwObj[_i].resource[_j].attr.type;
					LWM2M_FillValues(&config.nbiot.lwm2m.lwObj[_i], _j, (char *) pucValueBuffer, &(eBc66Trx.lwm2m.Notify.len));
				}

				if(SUCCESS== BC66LINK_Enqueue(&eBc66Trx))
				{
					_j++;
				}
				return;/*exit, we do one by one*/
			}
		}
		_j= 0;
	}
	_i= 0;

	return;
}

void LWM2M_Init(void)
{
	LWOBJ_Init();

	BC66LINK_Init();
	BC66LINK_LWM2M_SetWriteRequestCallback(LWM2M_WriteRequest);
	BC66LINK_LWM2M_SetReadRequestCallback(LWM2M_ReadRequest);
	BC66LINK_LWM2M_SetObserveRequestCallback(LWM2M_ObserveRequest);
	BC66LINK_LWM2M_SetExecuteRequestCallback(LWM2M_ExecuteRequest);
}

void LWM2M_Task(void)
{
	static bool _isIpso= true;
	static uint8_t _ipsoObjAddedCount= 0;
	static uint8_t _lwObjAddedCount= 0;

	LWOBJ_Task();

	BC66LINK_Task();

	if((true== eBc66Trx.transactionInQueue)|| (true== eBc66Trx.transactionInProgress))
	{
		return;
	}

	if(true== eBc66Trx.transactionCompleted)
	{
		eBc66Trx.transactionCompleted= false;
		if((BC66LINK_LWM2M_REGISTER== eBc66Trx.lwm2mType)&& (BC66LINK_TRANSACTION_STATUS_SUCCESS== eBc66Trx.status))
		{
			bIsRegistered= true;
		}
		else if((BC66LINK_LWM2M_ADD_OBJECT== eBc66Trx.lwm2mType)&& (BC66LINK_TRANSACTION_STATUS_SUCCESS== eBc66Trx.status))
		{
			if(_isIpso) _ipsoObjAddedCount++;
			else _lwObjAddedCount++;
		}
	}

	/*Check if we can already transmit or not.*/
	if(false== BC66LINK_TransmissionIsReady())
	{
		/*TODO: intermittent network disruption handling required, for example device is de-attached halfway.*/
		return;
	}

	/*Check if Start Time adherence is required.*/

	/*Check if we need to first Register.*/
	if(MAX_ObjName> _lwObjAddedCount)
	{
		_isIpso= false;
		eBc66Trx.lwm2mType= BC66LINK_LWM2M_ADD_OBJECT;
		eBc66Trx.lwm2m.AddObject.objectId= config.nbiot.lwm2m.lwObj[_lwObjAddedCount].id;
		eBc66Trx.lwm2m.AddObject.instanceId= config.nbiot.lwm2m.lwObj[_lwObjAddedCount].instance;
		eBc66Trx.lwm2m.AddObject.noOfResource= config.nbiot.lwm2m.lwObj[_lwObjAddedCount].resourceCount;
		for(int i= 0; i< config.nbiot.lwm2m.lwObj[_lwObjAddedCount].resourceCount; i++)
		{
			eBc66Trx.lwm2m.AddObject.resourceId[i]= config.nbiot.lwm2m.lwObj[_lwObjAddedCount].resource[i].attr.id;
		}

		BC66LINK_Enqueue(&eBc66Trx);
	}
	else if(false== bIsRegistered)
	{
		eBc66Trx.lwm2mType= BC66LINK_LWM2M_REGISTER;
		eBc66Trx.lwm2m.Register.enableBootstrap= config.nbiot.lwm2m.enableBootstrap;
		eBc66Trx.lwm2m.Register.serverIP= config.nbiot.lwm2m.serverIP;
		eBc66Trx.lwm2m.Register.serverPort= config.nbiot.lwm2m.serverPort;
		eBc66Trx.lwm2m.Register.endpointName= config.nbiot.lwm2m.endpointName;
		eBc66Trx.lwm2m.Register.lifetime= config.nbiot.lwm2m.lifetime;
		eBc66Trx.lwm2m.Register.securityMode= config.nbiot.lwm2m.securityMode;
		eBc66Trx.lwm2m.Register.pskId= config.nbiot.lwm2m.pskId;
		eBc66Trx.lwm2m.Register.psk= config.nbiot.lwm2m.psk;

		BC66LINK_Enqueue(&eBc66Trx);
	}
	else if(eRequest.resourceIndex!= eRequest.resourceCount)/*still have unfinished business, ignore*/
	{
		switch(eRequest.lwm2mType)
		{
			case BC66LINK_LWM2M_WRITE_RESPONSE:
				LWM2M_ProcessWriteRequest();
				break;
			case BC66LINK_LWM2M_READ_RESPONSE:
				LWM2M_ProcessReadRequest();
				break;
			case BC66LINK_LWM2M_EXECUTE_RESPONSE:
				LWM2M_ProcessExecuteRequest();
				break;
			case BC66LINK_LWM2M_OBSERVE_RESPONSE:
				LWM2M_ProcessObserveRequest();
				break;
			default:
				break;
		}
	}
	else
	{
		LWM2M_ProcessNotify();
	}


	/*Check if we need to response to object query*/

	/*Check if we need to update the object.*/

}

uint8_t LWM2M_TaskState(void)
{
	return (BC66LINK_TaskState()| LWOBJ_TaskState());
}
