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
#include "softwaremgt.h"

static LWM2M_t *pConfig;
__IO static BC66LINK_Transaction_t eBc66Trx= {
		.type= BC66LINK_TRANSACTION_TYPE_LWM2M,
		.timeout_ms= 40000,
		.TransactionCompletedCb= NULL,
};
__IO static LOGGER_Transaction_t eLoggerTrx;
__IO static char pucValueBuffer[LWM2M_CFG_MAX_REQUEST_VALUE_LEN];
__IO static LWM2M_LWM2M_Request_t eRequest;

static bool bIsConfigured= false;
static bool bIsRegistered= false;
static bool bRegisterIsRequested= true;

static void LWM2M_SetTimeout_s(uint32_t _seconds)
{
	if(0!= _seconds)
	{
		SYS_Sleep(NBIOT_LWM2M_TaskId, _seconds* 1000);
	}
}

static bool LWM2M_IsTimeout(void)
{
	return (true== SYS_IsAwake(NBIOT_LWM2M_TaskId));
}

void LWM2M_Recovery(void *_param)
{
	BC66LINK_LWM2M_Recovery_t *_recovery= (BC66LINK_LWM2M_Recovery_t *)_param;

	DBG_Print("LWM2M Recovery.\r\n");

	if(1== _recovery->state)/*fail, need to re-register*/
	{
		LWM2M_RequestRegister();
		DBG_Print("LWM2M Recovery triggered.\r\n");
	}
}

bool LWM2M_IsRegistered(void)
{
	return bIsRegistered;
}

void LWM2M_RequestRegister(void)
{
	bRegisterIsRequested= true;
}

LWOBJ_Resource_t *LWM2M_GetResource(LWOBJ_Obj_t *_lwObj, uint16_t _resourceNo)
{
	switch(_lwObj->type)
	{
		case SWMGT_ObjType:
			return &(pConfig->swmgt.resource[_resourceNo]);
		case PRACT_ObjType:
			return &(pConfig->pract.resource[_lwObj->instance][_resourceNo]);
		case DTMON_ObjType:
			return &(pConfig->dtmon.resource[_lwObj->instance][_resourceNo]);
		default:
			return NULL;
	}
}

void LWM2M_WriteValues(LWOBJ_Obj_t *_lwObj, uint16_t _resourceNo, LWOBJ_ResourceType_t _valueType, char *_value, uint16_t _valueLen)
{
	 _lwObj->written= true;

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
			if(OPAQUE_ResourceType== _valueType)
			{
				_lwObj->resource[_resourceNo].value.boolean= (0== _value[0])?false: true;
			}
			else
			{
				_lwObj->resource[_resourceNo].value.boolean= (0== atoi(_value))? false: true;
			}
			break;
		case INTEGER_ResourceType:
			if(OPAQUE_ResourceType== _valueType)
			{
				_lwObj->resource[_resourceNo].value.integer= 0;
				for(int i= 0; i<_valueLen; i++)
				{
					_lwObj->resource[_resourceNo].value.integer|= (_value[((_valueLen- 1)- i)]<< (i* 8));
				}
			}
			else
			{
				_lwObj->resource[_resourceNo].value.integer= atoi(_value);
			}
			break;
		case FLOAT_ResourceType:
			if(OPAQUE_ResourceType== _valueType)
			{
				uint8_t _temp[8]= {0};
				double *_p= (double *)_temp;
				for(int i= 0; i<_valueLen; i++)
				{
					_temp[i]= _value[(_valueLen- 1)- i];
				}
				_lwObj->resource[_resourceNo].value.single= (float)(*_p);
			}
			else
			{
				_lwObj->resource[_resourceNo].value.single= atof(_value);
			}
			break;
		case OBJLINK_ResourceType:
		case NONE_ResourceType:
			 _lwObj->written= false;
			break;
	}
}

void LWM2M_FillValues(LWOBJ_Obj_t *_lwObj, uint16_t _resourceNo, char *_buffer, uint16_t *_len)
{
	*_len= 0;
	switch(_lwObj->resource[_resourceNo].attr.type)
	{
		case STRING_ResourceType:
			sprintf(_buffer, "%s", _lwObj->resource[_resourceNo].value.string);
			*_len= strlen(_buffer);

			if(0== (*_len))/*cannot send 0 len babi tol*/
			{
				(*_len)= 1;
				_buffer[0]= '0';
				_buffer[1]= '\0';
			}
			break;

		case OPAQUE_ResourceType:
			switch(_lwObj->type)
			{
				case PRACT_ObjType:
					switch(_resourceNo)
					{
						case RECORD_PractResource:
						{
							char *_pBuf= _buffer;
							cbor_stream_t _cborstream;
							uint16_t _index= _lwObj->resource[RECORD_READ_PractResource].value.integer;
							uint16_t _count= _lwObj->resource[RECORD_HEAD_PractResource].value.integer- _index;

							switch(_lwObj->instance)
							{
								case GET_READING_PractInstance:
									{

										uint8_t _cborbuf[PRACT_CFG_0_RECORD_CBOR_BYTE_LEN];
										while((_count* PRACT_CFG_0_RECORD_CBOR_BYTE_LEN)> (LWM2M_CFG_MAX_REQUEST_VALUE_LEN/ 2/*div by to since need to convert to hexstring*/))
										{
											_count--;
										}

										*_len= 0;
										for(int i= 0; i< _count; i++)
										{
											PRACT_GetReadingRecord_t _record[1];
											LOGGER_ReadSync(&(_lwObj->rte.prAct->log), _index+ i, 1, _record);

											cbor_init(&_cborstream, _cborbuf, PRACT_CFG_0_RECORD_CBOR_BYTE_LEN+ 1);/*+1, might be  a bug on cbor lib*/
											cbor_serialize_array(&_cborstream, 5);
											cbor_serialize_int(&_cborstream, _record->index);
											cbor_serialize_int(&_cborstream, _record->timestamp);
											cbor_serialize_float(&_cborstream, _record->meterReading);
											cbor_serialize_int(&_cborstream, (uint32_t)(_record->temperature));
											cbor_serialize_int(&_cborstream, (uint32_t)(_record->alarmStatus));

											UTILI_BytesToHexString(_cborbuf, _cborstream.pos, _pBuf);
											_pBuf+= (_cborstream.pos* 2);
											*_len+= _cborstream.pos;
										}
										_lwObj->rte.prAct->recordDispatched= _count;
									}
									break;

								case GET_STATUS_PractInstance:
									{
										uint8_t _cborbuf[PRACT_CFG_1_RECORD_CBOR_BYTE_LEN];
										while((_count* PRACT_CFG_1_RECORD_CBOR_BYTE_LEN)> (LWM2M_CFG_MAX_REQUEST_VALUE_LEN/ 2/*div by two since need to convert to hexstring*/))
										{
											_count--;
										}

										*_len= 0;
										for(int i= 0; i< _count; i++)
										{
											PRACT_GetStatusRecord_t _record[1];
											uint8_t _recordHeaderSize= sizeof(uint32_t)+ sizeof(uint32_t);
											LOGGER_ReadSync(&(_lwObj->rte.prAct->log), _index+ i, 1, _record);

											cbor_init(&_cborstream, _cborbuf, PRACT_CFG_1_RECORD_CBOR_BYTE_LEN+ 1);/*+1, might be  a bug on cbor lib*/
											cbor_serialize_array(&_cborstream, 3);
											cbor_serialize_int(&_cborstream, _record->index);
											cbor_serialize_int(&_cborstream, _record->timestamp);
											cbor_serialize_byte_stringl(&_cborstream, ((const char *)_record)+ _recordHeaderSize, sizeof(PRACT_GetStatusRecord_t)- _recordHeaderSize);

											UTILI_BytesToHexString(_cborbuf, _cborstream.pos, _pBuf);
											_pBuf+= (_cborstream.pos* 2);
											*_len+= _cborstream.pos;
										}
										_lwObj->rte.prAct->recordDispatched= _count;
									}
									break;

								case QUERY_PractInstance:
									{
										uint8_t _cborbuf[PRACT_CFG_2_RECORD_CBOR_BYTE_LEN];
										while((_count* PRACT_CFG_2_RECORD_CBOR_BYTE_LEN)> (LWM2M_CFG_MAX_REQUEST_VALUE_LEN/ 2/*div by two since need to convert to hexstring*/))
										{
											_count--;
										}

										*_len= 0;
										for(int i= 0; i< _count; i++)
										{
											PRACT_QueryRecord_t _record[1];
											uint8_t _recordHeaderSize= sizeof(uint32_t)+ sizeof(uint32_t);
											LOGGER_ReadSync(&(_lwObj->rte.prAct->log), _index+ i, 1, _record);

											cbor_init(&_cborstream, _cborbuf, PRACT_CFG_2_RECORD_CBOR_BYTE_LEN+ 1);/*+1, might be  a bug on cbor lib*/
											cbor_serialize_array(&_cborstream, 3);
											cbor_serialize_int(&_cborstream, _record->index);
											cbor_serialize_int(&_cborstream, _record->timestamp);
											cbor_serialize_byte_stringl(&_cborstream, ((const char *)_record)+ _recordHeaderSize, sizeof(PRACT_QueryRecord_t)- _recordHeaderSize);

											UTILI_BytesToHexString(_cborbuf, _cborstream.pos, _pBuf);
											_pBuf+= (_cborstream.pos* 2);
											*_len+= _cborstream.pos;
										}
										_lwObj->rte.prAct->recordDispatched= _count;
									}
									break;

								default:
									break;
							}
						}
						break;
					}
					break;

				case DTMON_ObjType:
					switch(_resourceNo)
					{
						case DATA_DtmonResource:
						case REFERENCE_A_DtmonResource:
						case REFERENCE_B_DtmonResource:
						case REFERENCE_C_DtmonResource:
							UTILI_BytesToHexString(_lwObj->resource[_resourceNo].value.opaque, _lwObj->resource[_resourceNo].valueLen, _buffer);
							*_len=  _lwObj->resource[_resourceNo].valueLen;
							break;

						case RESULTS_DtmonResource:
						{
							char *_pBuf= _buffer;
							cbor_stream_t _cborstream;
							uint8_t _cborbuf[DTMON_CFG_RESULTS_CBOR_BYTE_LEN];
							uint16_t _count= _lwObj->rte.dtMon->log.elementCount;
							while((_count* DTMON_CFG_RESULTS_CBOR_BYTE_LEN)> (LWM2M_CFG_MAX_REQUEST_VALUE_LEN/ 2/*div by 2 since need to convert to hexstring*/))
							{
								_count--;
							}

							*_len= 0;
							for(int i= 0; i< _count; i++)
							{
								DTMON_Result_t _result[1];
								LOGGER_ReadSync(&(_lwObj->rte.dtMon->log), i, 1, _result);

								cbor_init(&_cborstream, _cborbuf, DTMON_CFG_RESULTS_CBOR_BYTE_LEN+ 1);/*+1, might be  a bug on cbor lib*/
								cbor_serialize_array(&_cborstream, 2);
								cbor_serialize_int(&_cborstream, _result->index);
								cbor_serialize_int(&_cborstream, _result->timestamp);
								cbor_serialize_int(&_cborstream, _result->value);

								UTILI_BytesToHexString(_cborbuf, _cborstream.pos, _pBuf);
								_pBuf+= (_cborstream.pos* 2);
								*_len+= _cborstream.pos;
							}
							break;
						}
					}
					break;

				default:
					break;
			}

			if(0== (*_len))/*cannot send 0 len babi tol*/
			{
				(*_len)= 1;
				_buffer[0]= _buffer[1]= '0';
				_buffer[2]= '\0';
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
		if((eRequest.objectId== pConfig->lwObj[i].id)&& (eRequest.instanceId== pConfig->lwObj[i].instance))
		{
			for(int j= 0; j< pConfig->lwObj[i].resourceCount; j++)
			{
				if(eRequest.resourceIds[eRequest.resourceIndex]== pConfig->lwObj[i].resource[j].attr.id)
				{
					if(((READWRITE_ResourceOperation!= pConfig->lwObj[i].resource[j].attr.operation)&& (WRITE_ResourceOperation!= pConfig->lwObj[i].resource[j].attr.operation))
							|| ((STRING_ResourceType== pConfig->lwObj[i].resource[j].attr.type)&& (eRequest.len> pConfig->lwObj[i].resource[j].valueMaxLen))
							|| ((OPAQUE_ResourceType== pConfig->lwObj[i].resource[j].attr.type)&& (eRequest.len> pConfig->lwObj[i].resource[j].valueMaxLen))
							|| ((eRequest.valueType!= pConfig->lwObj[i].resource[j].attr.type)&& (eRequest.valueType!= OPAQUE_ResourceType))
					)
					{
						eBc66Trx.lwm2m.WriteResponse.result= BC66LINK_LWM2M_REQUEST_RESULT_BADREQUEST;
						break;
					}
					else
					{
						LWM2M_WriteValues(&pConfig->lwObj[i], j, eRequest.valueType, (char *) eRequest.value, eRequest.len);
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

	LWOBJ_WakeupTask();/*wakeup to process newly written data*/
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
		if((eRequest.objectId== pConfig->lwObj[i].id)&& (eRequest.instanceId== pConfig->lwObj[i].instance))
		{
			if(-1== eRequest.resourceIds[eRequest.resourceIndex])/*read all resource*/
			{
				eRequest.resourceCount= 0;
				for(int j= 0; j< pConfig->lwObj[i].resourceCount; j++)
				{
					if((READ_ResourceOperation== pConfig->lwObj[i].resource[j].attr.operation)|| (READWRITE_ResourceOperation== pConfig->lwObj[i].resource[j].attr.operation))
					eRequest.resourceIds[eRequest.resourceCount++]= pConfig->lwObj[i].resource[j].attr.id;
				}
				goto process_read_request_restart;
			}
			else
			{
				for(int j= 0; j< pConfig->lwObj[i].resourceCount; j++)
				{
					if(eRequest.resourceIds[eRequest.resourceIndex]== pConfig->lwObj[i].resource[j].attr.id)
					{
						if((OBJLINK_ResourceType== pConfig->lwObj[i].resource[j].attr.type)
								|| (NONE_ResourceType== pConfig->lwObj[i].resource[j].attr.type))
						{
							eBc66Trx.lwm2m.ReadResponse.result= BC66LINK_LWM2M_REQUEST_RESULT_BADREQUEST;
							eBc66Trx.lwm2m.ReadResponse.len= 0;
						}
						else
						{
							eBc66Trx.lwm2m.ReadResponse.result= BC66LINK_LWM2M_REQUEST_RESULT_CONTENT;
							eBc66Trx.lwm2m.ReadResponse.valueType= (BC66LINK_LWM2M_Value_Type_t)pConfig->lwObj[i].resource[j].attr.type;
							LWM2M_FillValues(&pConfig->lwObj[i], j, (char *) pucValueBuffer, &(eBc66Trx.lwm2m.ReadResponse.len));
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
		if((eRequest.objectId== pConfig->lwObj[i].id)&& (eRequest.instanceId== pConfig->lwObj[i].instance))
		{
			if(-1== eRequest.resourceIds[eRequest.resourceIndex])/*read all resource*/
			{
				eRequest.resourceCount= 0;
				for(int j= 0; j< pConfig->lwObj[i].resourceCount; j++)
				{
					if((READ_ResourceOperation== pConfig->lwObj[i].resource[j].attr.operation)|| (READWRITE_ResourceOperation== pConfig->lwObj[i].resource[j].attr.operation))
					eRequest.resourceIds[eRequest.resourceCount++]= pConfig->lwObj[i].resource[j].attr.id;
				}
				goto process_observe_request_restart;
			}
			else
			{
				for(int j= 0; j< pConfig->lwObj[i].resourceCount; j++)
				{
					if(eRequest.resourceIds[eRequest.resourceIndex]== pConfig->lwObj[i].resource[j].attr.id)
					{
						if((OBJLINK_ResourceType== pConfig->lwObj[i].resource[j].attr.type)
								|| (NONE_ResourceType== pConfig->lwObj[i].resource[j].attr.type))
						{
							eBc66Trx.lwm2m.ObserveResponse.result= BC66LINK_LWM2M_REQUEST_RESULT_BADREQUEST;
							eBc66Trx.lwm2m.ObserveResponse.len= 0;
						}
						else
						{
							eBc66Trx.lwm2m.ObserveResponse.result= BC66LINK_LWM2M_REQUEST_RESULT_CONTENT;
							eBc66Trx.lwm2m.ObserveResponse.valueType= (BC66LINK_LWM2M_Value_Type_t)pConfig->lwObj[i].resource[j].attr.type;
							pConfig->lwObj[i].resource[j].observe= (0== eRequest.flag)? true: false;
							LWM2M_FillValues(&pConfig->lwObj[i], j, (char *) pucValueBuffer, &(eBc66Trx.lwm2m.ObserveResponse.len));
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
		if((eRequest.objectId== pConfig->lwObj[i].id)&& (eRequest.instanceId== pConfig->lwObj[i].instance))
		{
			for(int j= 0; j< pConfig->lwObj[i].resourceCount; j++)
			{
				if(eRequest.resourceIds[eRequest.resourceIndex]== pConfig->lwObj[i].resource[j].attr.id)
				{
					pConfig->lwObj[i].resource[j].value.execute(&(pConfig->lwObj[i]), pConfig->lwObj[i].resource[j].attr.id);/*execute*/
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
		for(; _j< pConfig->lwObj[_i].resourceCount; _j++)
		{
			if(true== pConfig->lwObj[_i].resource[_j].notify)
			{
				if((true== pConfig->reregisterAfterPSM)&& (true== BC66LINK_IsInPSM())&& (false== bRegisterIsRequested))/*for some server, connection is lost after PSM (perhaps due to diff port when reconnect)*/
				{
					bRegisterIsRequested= true;
					break;
				}

				pConfig->lwObj[_i].resource[_j].notify= false;

				eBc66Trx.lwm2mType= BC66LINK_LWM2M_NOTIFY;
				eBc66Trx.lwm2m.Notify.objectId= pConfig->lwObj[_i].id;
				eBc66Trx.lwm2m.Notify.instanceId= pConfig->lwObj[_i].instance;
				eBc66Trx.lwm2m.Notify.resourceId= pConfig->lwObj[_i].resource[_j].attr.id;
				eBc66Trx.lwm2m.Notify.valueType= (BC66LINK_LWM2M_Value_Type_t)pConfig->lwObj[_i].resource[_j].attr.type;
				eBc66Trx.lwm2m.Notify.value= (char *)pucValueBuffer;
				eBc66Trx.lwm2m.Notify.index= 0;/*TODO: utilise this rather than sending separate packets*/
				eBc66Trx.lwm2m.Notify.ack= pConfig->notifyACK;
				eBc66Trx.lwm2m.Notify.raiFlag= pConfig->notifyRAI;
				eBc66Trx.lwm2m.Notify.objectIndex= _i;
				eBc66Trx.lwm2m.Notify.resourceIndex= _j;

				LWM2M_FillValues(&pConfig->lwObj[_i], _j, (char *) pucValueBuffer, &(eBc66Trx.lwm2m.Notify.len));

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

void LWM2M_ClearObserve(void)
{
	for(int i= 0; i< MAX_ObjName; i++)
	{
		for(int j= 0; j< pConfig->lwObj[i].resourceCount; j++)
		{
			pConfig->lwObj[i].resource[j].observe= false;
			pConfig->lwObj[i].resource[j].notify= false;
		}
	}

	return;
}

void LWM2M_NotifyCallbacks(bool _isSuccessful, uint8_t _ackStatus, LWOBJ_Obj_t *_lwObj, uint16_t _resourceNo)
{
	switch(_lwObj->type)
	{
		case PRACT_ObjType:
			switch(_resourceNo)
			{
				case RECORD_PractResource:
					if(true== _isSuccessful)
					{
						/*increment Read index*/
						_lwObj->resource[RECORD_READ_PractResource].value.integer+= _lwObj->rte.prAct->recordDispatched;
						_lwObj->rte.prAct->recordDispatched= 0;
						if(true== _lwObj->resource[RECORD_READ_PractResource].observe)
						{
							_lwObj->resource[RECORD_READ_PractResource].notify= true;
						}

						/*check if we still need to notify(we might truncate previously because of buffer size)*/
						if(_lwObj->resource[RECORD_READ_PractResource].value.integer< _lwObj->resource[RECORD_HEAD_PractResource].value.integer)
						{
							if(true== _lwObj->resource[RECORD_PractResource].observe)
							{
								_lwObj->resource[RECORD_PractResource].notify= true;
							}
						}
					}
					break;
			}
			break;

		case DTMON_ObjType:
			switch(_resourceNo)
			{
				case DATA_DtmonResource:
				case REFERENCE_A_DtmonResource:
				case REFERENCE_B_DtmonResource:
				case REFERENCE_C_DtmonResource:
				case RESULTS_DtmonResource:
					break;
			}
			break;

		default:
			break;
	}

	if(9== _ackStatus)
	{
		/*we need to reset observe flag*/
		_lwObj->resource[_resourceNo].observe= false;
	}
}

void LWM2M_Init(LWM2M_t *_config)
{
	pConfig= _config;

	LWOBJ_Init();

	BC66LINK_Init();
	BC66LINK_LWM2M_SetWriteRequestCallback(LWM2M_WriteRequest);
	BC66LINK_LWM2M_SetReadRequestCallback(LWM2M_ReadRequest);
	BC66LINK_LWM2M_SetObserveRequestCallback(LWM2M_ObserveRequest);
	BC66LINK_LWM2M_SetExecuteRequestCallback(LWM2M_ExecuteRequest);
	BC66LINK_LWM2M_SetRecoveryCallback(LWM2M_Recovery);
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

		if((BC66LINK_LWM2M_CONFIGURE== eBc66Trx.lwm2mType)&& (BC66LINK_TRANSACTION_STATUS_SUCCESS== eBc66Trx.status))
		{
			bIsConfigured= true;
		}
		else if((BC66LINK_LWM2M_ADD_OBJECT== eBc66Trx.lwm2mType)&& (BC66LINK_TRANSACTION_STATUS_SUCCESS== eBc66Trx.status))
		{
			if(_isIpso) _ipsoObjAddedCount++;
			else _lwObjAddedCount++;
		}
		else if(BC66LINK_LWM2M_REGISTER== eBc66Trx.lwm2mType)
		{
			if(BC66LINK_TRANSACTION_STATUS_SUCCESS== eBc66Trx.status)
			{
				bIsRegistered= true;
				if(true== bRegisterIsRequested)
				{
					bRegisterIsRequested= false;
				}
			}
			else
			{
				/*Register failed, backoff mechanism*/
				bRegisterIsRequested= false;
			}
		}
		else if((BC66LINK_LWM2M_DEREGISTER== eBc66Trx.lwm2mType)&& (BC66LINK_TRANSACTION_STATUS_SUCCESS== eBc66Trx.status))
		{
			bIsRegistered= false;
		}
		else if(BC66LINK_LWM2M_NOTIFY== eBc66Trx.lwm2mType)
		{
			LWM2M_NotifyCallbacks((BC66LINK_TRANSACTION_STATUS_SUCCESS== eBc66Trx.status)? true: false, eBc66Trx.lwm2m.Notify.ackStatus,
					&(pConfig->lwObj[eBc66Trx.lwm2m.Notify.objectIndex]),
					eBc66Trx.lwm2m.Notify.resourceIndex);
		}
	}

	/*Check if we can already transmit or not.*/
	if(false== BC66LINK_TransmissionIsReady())
	{
		/*TODO: intermittent network disruption handling required, for example device is de-attached halfway.*/
		return;
	}

	if(false== bIsRegistered)
	{
		if(true== LWM2M_IsTimeout())/*Check if Start Time adherence is required.*/
		{
			bRegisterIsRequested= true;
			LWM2M_SetTimeout_s(pConfig->registerBackoff_s);
		}
	}

	/*Check if we need to first Register.*/
	if(MAX_ObjName> _lwObjAddedCount)
	{
		_isIpso= false;
		eBc66Trx.lwm2mType= BC66LINK_LWM2M_ADD_OBJECT;
		eBc66Trx.lwm2m.AddObject.objectId= pConfig->lwObj[_lwObjAddedCount].id;
		eBc66Trx.lwm2m.AddObject.instanceId= pConfig->lwObj[_lwObjAddedCount].instance;
		eBc66Trx.lwm2m.AddObject.noOfResource= pConfig->lwObj[_lwObjAddedCount].resourceCount;
		for(int i= 0; i< pConfig->lwObj[_lwObjAddedCount].resourceCount; i++)
		{
			eBc66Trx.lwm2m.AddObject.resourceId[i]= pConfig->lwObj[_lwObjAddedCount].resource[i].attr.id;
		}

		BC66LINK_Enqueue(&eBc66Trx);
	}
	else if(false== bIsConfigured)
	{
		eBc66Trx.lwm2mType= BC66LINK_LWM2M_CONFIGURE;
		eBc66Trx.lwm2m.Configure.enableBootstrap= pConfig->enableBootstrap;
		eBc66Trx.lwm2m.Configure.serverIP= pConfig->serverIP;
		eBc66Trx.lwm2m.Configure.serverPort= pConfig->serverPort;
		eBc66Trx.lwm2m.Configure.endpointName= pConfig->endpointName;
		eBc66Trx.lwm2m.Configure.lifetime= pConfig->lifetime_s;
		eBc66Trx.lwm2m.Configure.securityMode= pConfig->securityMode;
		eBc66Trx.lwm2m.Configure.pskId= pConfig->pskId;
		eBc66Trx.lwm2m.Configure.psk= pConfig->psk;

		BC66LINK_Enqueue(&eBc66Trx);
	}
	else if(true== bRegisterIsRequested)
	{
		if((false== bIsRegistered)|| (false== BC66LINK_LWM2MIsRegistered()))/*haven't register*/
		{
			LWM2M_ClearObserve();/*observe/notify are not supposed to run on new registration*/
			eBc66Trx.lwm2mType= BC66LINK_LWM2M_REGISTER;

			BC66LINK_Enqueue(&eBc66Trx);
		}
		else/*have registered, user request re-register*/
		{
			eBc66Trx.lwm2mType= BC66LINK_LWM2M_DEREGISTER;

			BC66LINK_Enqueue(&eBc66Trx);
		}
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
