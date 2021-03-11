/*
 * nbiotlwm2m.c
 *
 *  Created on: 14 Feb 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#include "common.h"
#include "ipsoobject.h"
#include "lwm2m.h"
#include "bc66link.h"
#include "logger.h"
#include "printf.h"
#include "sensor.h"

__IO static BC66LINK_Transaction_t eBc66Trx= {
		.type= BC66LINK_TRANSACTION_TYPE_LWM2M,
		.timeout= 20000,
		.TransactionCompletedCb= NULL,
};
__IO static LOGGER_Transaction_t eLoggerTrx;
__IO static char pucValueBuffer[512];
__IO static LWM2M_LWM2M_Request_t eRequest;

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

	for(int i= 0; i< IPSOOBJ_TYPE_MAX; i++)
	{
		if(eRequest.objectId== config.nbiot.lwm2m.obj[i].id)
		{
			if(-1== eRequest.resourceIds[eRequest.resourceIndex])/*read all resource*/
			{
				eRequest.resourceCount= 0;
				for(int j= 0; j< config.nbiot.lwm2m.obj[i].resourceCount; j++)
				{
					if((IPSOOBJ_RESOURCE_OPERATION_READ== config.nbiot.lwm2m.obj[i].resource[j].operation)|| (IPSOOBJ_RESOURCE_OPERATION_READWRITE== config.nbiot.lwm2m.obj[i].resource[j].operation))
					eRequest.resourceIds[eRequest.resourceCount++]= config.nbiot.lwm2m.obj[i].resource[j].id;
				}
				goto process_read_request_restart;
			}
			else
			{
				for(int j= 0; j< config.nbiot.lwm2m.obj[i].resourceCount; j++)
				{
					if(eRequest.resourceIds[eRequest.resourceIndex]== config.nbiot.lwm2m.obj[i].resource[j].id)
					{
						float _resource= IPSOOBJ_GetResource(config.nbiot.lwm2m.obj[i].resource[j].type);
						eBc66Trx.lwm2m.ReadResponse.valueType= config.nbiot.lwm2m.obj[i].resource[j].dataType;
						eBc66Trx.lwm2m.ReadResponse.result= BC66LINK_LWM2M_REQUEST_RESULT_CONTENT;

						switch(config.nbiot.lwm2m.obj[i].resource[j].dataType)
						{
							case IPSOOBJ_RESOURCE_DATATYPE_STRING:
								sprintf((char *)pucValueBuffer, "%s", config.nbiot.lwm2m.obj[i].resource[j].valueS);
								eBc66Trx.lwm2m.ReadResponse.len= strlen((char *) pucValueBuffer);
								break;
							case IPSOOBJ_RESOURCE_DATATYPE_OPAQUE:
								break;
							case IPSOOBJ_RESOURCE_DATATYPE_INTEGER:
							case IPSOOBJ_RESOURCE_DATATYPE_FLOAT:
							case IPSOOBJ_RESOURCE_DATATYPE_BOOLEAN:
								if(IPSOOBJ_RESOURCE_TYPE_NONE== config.nbiot.lwm2m.obj[i].resource[j].type)
								{
									_resource= config.nbiot.lwm2m.obj[i].resource[j].valueF;
								}
								sprintf((char *)pucValueBuffer, "%f", _resource);
								eBc66Trx.lwm2m.ReadResponse.len= strlen((char *) pucValueBuffer);
								break;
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
process_read_request_restart:
	eBc66Trx.lwm2m.ObserveResponse.messageId= eRequest.messageId;
	eBc66Trx.lwm2m.ObserveResponse.result= BC66LINK_LWM2M_REQUEST_RESULT_NOTFOUND;
	eBc66Trx.lwm2m.ObserveResponse.objectId= eRequest.objectId;
	eBc66Trx.lwm2m.ObserveResponse.instanceId= eRequest.instanceId;
	eBc66Trx.lwm2m.ObserveResponse.resourceId= eRequest.resourceIds[eRequest.resourceIndex];
	eBc66Trx.lwm2m.ReadResponse.valueType= BC66LINK_LWM2M_VALUE_TYPE_STRING;/*default for not found result*/
	sprintf((char *)pucValueBuffer, "0");/*default for not found result*/
	eBc66Trx.lwm2m.ReadResponse.len= 1;/*default for not found result*/
	eBc66Trx.lwm2m.ObserveResponse.value= (char *)pucValueBuffer;
	eBc66Trx.lwm2m.ObserveResponse.index= (eRequest.resourceCount- eRequest.resourceIndex)- 1;

	for(int i= 0; i< IPSOOBJ_TYPE_MAX; i++)
	{
		if(eRequest.objectId== config.nbiot.lwm2m.obj[i].id)
		{
			if(-1== eRequest.resourceIds[eRequest.resourceIndex])/*read all resource*/
			{
				eRequest.resourceCount= 0;
				for(int j= 0; j< config.nbiot.lwm2m.obj[i].resourceCount; j++)
				{
					if((IPSOOBJ_RESOURCE_OPERATION_READ== config.nbiot.lwm2m.obj[i].resource[j].operation)|| (IPSOOBJ_RESOURCE_OPERATION_READWRITE== config.nbiot.lwm2m.obj[i].resource[j].operation))
					eRequest.resourceIds[eRequest.resourceCount++]= config.nbiot.lwm2m.obj[i].resource[j].id;
				}
				goto process_read_request_restart;
			}
			else
			{
				for(int j= 0; j< config.nbiot.lwm2m.obj[i].resourceCount; j++)
				{
					if(eRequest.resourceIds[eRequest.resourceIndex]== config.nbiot.lwm2m.obj[i].resource[j].id)
					{
						float _resource= IPSOOBJ_GetResource(config.nbiot.lwm2m.obj[i].resource[j].type);
						eBc66Trx.lwm2m.ObserveResponse.valueType= config.nbiot.lwm2m.obj[i].resource[j].dataType;
						config.nbiot.lwm2m.obj[i].resource[j].observe= (0== eRequest.flag)? true: false;
						eBc66Trx.lwm2m.ObserveResponse.result= BC66LINK_LWM2M_REQUEST_RESULT_CONTENT;

						switch(config.nbiot.lwm2m.obj[i].resource[j].dataType)
						{
							case IPSOOBJ_RESOURCE_DATATYPE_STRING:
								sprintf((char *)pucValueBuffer, "%s", config.nbiot.lwm2m.obj[i].resource[j].valueS);
								eBc66Trx.lwm2m.ObserveResponse.len= strlen((char *) pucValueBuffer);
								break;
							case IPSOOBJ_RESOURCE_DATATYPE_OPAQUE:
								break;
							case IPSOOBJ_RESOURCE_DATATYPE_INTEGER:
							case IPSOOBJ_RESOURCE_DATATYPE_FLOAT:
							case IPSOOBJ_RESOURCE_DATATYPE_BOOLEAN:
								if(IPSOOBJ_RESOURCE_TYPE_NONE== config.nbiot.lwm2m.obj[i].resource[j].type)
								{
									_resource= config.nbiot.lwm2m.obj[i].resource[j].valueF;
								}
								if(true== config.nbiot.lwm2m.obj[i].resource[j].observe)
								{
									config.nbiot.lwm2m.obj[i].resource[j].valueF= _resource;/*we use this container for comparison of resource for observation*/
								}
								sprintf((char *)pucValueBuffer, "%f", _resource);
								eBc66Trx.lwm2m.ObserveResponse.len= strlen((char *) pucValueBuffer);
								break;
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

	for(int i= 0; i< IPSOOBJ_TYPE_MAX; i++)
	{
		if(eRequest.objectId== config.nbiot.lwm2m.obj[i].id)
		{
			for(int j= 0; j< config.nbiot.lwm2m.obj[i].resourceCount; j++)
			{
				if(eRequest.resourceIds[eRequest.resourceIndex]== config.nbiot.lwm2m.obj[i].resource[j].id)
				{
					config.nbiot.lwm2m.obj[i].resource[j].valueE();/*execute*/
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

	for(; _i< IPSOOBJ_TYPE_MAX; _i++)
	{
		for(; _j< config.nbiot.lwm2m.obj[_i].resourceCount; _j++)
		{
			if((true== config.nbiot.lwm2m.obj[_i].resource[_j].observe)&& (IPSOOBJ_RESOURCE_TYPE_NONE!= config.nbiot.lwm2m.obj[_i].resource[_j].type))
			{
				float _resource= IPSOOBJ_GetResource(config.nbiot.lwm2m.obj[_i].resource[_j].type);
				if(_resource!= config.nbiot.lwm2m.obj[_i].resource[_j].valueF)
				{
					printf("NOTIFY---->%f vs %f", _resource, config.nbiot.lwm2m.obj[_i].resource[_j].valueF);
					sprintf((char *)pucValueBuffer, "%f", _resource);
					eBc66Trx.lwm2mType= BC66LINK_LWM2M_NOTIFY;
					eBc66Trx.lwm2m.Notify.objectId= config.nbiot.lwm2m.obj[_i].id;
					eBc66Trx.lwm2m.Notify.instanceId= config.nbiot.lwm2m.obj[_i].instance;
					eBc66Trx.lwm2m.Notify.resourceId= config.nbiot.lwm2m.obj[_i].resource[_j].id;
					eBc66Trx.lwm2m.Notify.valueType= config.nbiot.lwm2m.obj[_i].resource[_j].dataType;
					eBc66Trx.lwm2m.Notify.len= strlen((char *) pucValueBuffer);
					eBc66Trx.lwm2m.Notify.value= (char *)pucValueBuffer;
					eBc66Trx.lwm2m.Notify.index= 0;
					eBc66Trx.lwm2m.Notify.ack= 1;
					eBc66Trx.lwm2m.Notify.raiFlag= 1;
					if(SUCCESS== BC66LINK_Enqueue(&eBc66Trx))
					{
						config.nbiot.lwm2m.obj[_i].resource[_j].valueF= _resource;
						_j++;
					}
					return;/*exit, we do one by one*/
				}
			}
		}
		_j= 0;
	}
	_i= 0;

	return;
}

void LWM2M_Init(void)
{
	BC66LINK_Init();
	BC66LINK_LWM2M_SetReadRequestCallback(LWM2M_ReadRequest);
	BC66LINK_LWM2M_SetObserveRequestCallback(LWM2M_ObserveRequest);
	BC66LINK_LWM2M_SetExecuteRequestCallback(LWM2M_ExecuteRequest);

	eBc66Trx.lwm2m.Register.enableBootstrap= config.nbiot.lwm2m.enableBootstrap;
	eBc66Trx.lwm2m.Register.serverIP= config.nbiot.lwm2m.serverIP;
	eBc66Trx.lwm2m.Register.port= config.nbiot.lwm2m.port;
	eBc66Trx.lwm2m.Register.endpointName= config.nbiot.lwm2m.endpointName;
	eBc66Trx.lwm2m.Register.lifetime= config.nbiot.lwm2m.lifetime;
	eBc66Trx.lwm2m.Register.securityMode= config.nbiot.lwm2m.securityMode;
	eBc66Trx.lwm2m.Register.pskId= config.nbiot.lwm2m.pskId;
	eBc66Trx.lwm2m.Register.psk= config.nbiot.lwm2m.psk;
}

void LWM2M_Task(void)
{
	static bool _isRegistered= false;
	static bool _isIpso= true;
	static uint8_t _ipsoObjAddedCount= 0;
	static uint8_t _lwObjAddedCount= 0;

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
			_isRegistered= true;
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
	if(false== _isRegistered)
	{
		eBc66Trx.lwm2mType= BC66LINK_LWM2M_REGISTER;
		BC66LINK_Enqueue(&eBc66Trx);
	}
	else if(IPSOOBJ_TYPE_MAX> _ipsoObjAddedCount)
	{
		eBc66Trx.lwm2mType= BC66LINK_LWM2M_ADD_OBJECT;
		eBc66Trx.lwm2m.AddObject.objectId= config.nbiot.lwm2m.obj[_ipsoObjAddedCount].id;
		eBc66Trx.lwm2m.AddObject.instanceId= config.nbiot.lwm2m.obj[_ipsoObjAddedCount].instance;
		eBc66Trx.lwm2m.AddObject.noOfResource= config.nbiot.lwm2m.obj[_ipsoObjAddedCount].resourceCount;
		for(int i= 0; i< config.nbiot.lwm2m.obj[_ipsoObjAddedCount].resourceCount; i++)
		{
			eBc66Trx.lwm2m.AddObject.resourceId[i]= config.nbiot.lwm2m.obj[_ipsoObjAddedCount].resource[i].id;
		}

		BC66LINK_Enqueue(&eBc66Trx);
	}
	else if(LWOBJ_OBJ_NAME_MAX> _lwObjAddedCount)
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
	else if(eRequest.resourceIndex!= eRequest.resourceCount)/*still have unfinished business, ignore*/
	{
		switch(eRequest.lwm2mType)
		{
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
	return BC66LINK_TaskState();
}
