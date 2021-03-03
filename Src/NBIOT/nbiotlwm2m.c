/*
 * nbiotlwm2m.c
 *
 *  Created on: 14 Feb 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#include "common.h"
#include "nbiotlwm2m.h"
#include "nbiotlwm2mobject.h"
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
__IO static NBLWM2M_LWM2M_Request_t eReadRequest;

void NBLWM2M_ReadRequest(void *_param)
{
	if(eReadRequest.resourceIndex!= eReadRequest.resourceCount)/*still have unfinished business, ignore*/
	{
		return;
	}

	BC66LINK_LWM2M_Request_t *_request= (BC66LINK_LWM2M_Request_t *)_param;
	eReadRequest.lwm2mType= BC66LINK_LWM2M_READ_RESPONSE;
	eReadRequest.messageId= _request->messageId;
	eReadRequest.objectId= _request->objectId;
	eReadRequest.instanceId= _request->instanceId;
	eReadRequest.resourceIndex= 0;
	eReadRequest.resourceCount= 1;
	eReadRequest.resourceIds[eReadRequest.resourceIndex]= _request->resourceId;
}

void NBLWM2M_ObserveRequest(void *_param)
{
	if(eReadRequest.resourceIndex!= eReadRequest.resourceCount)/*still have unfinished business, ignore*/
	{
		return;
	}

	BC66LINK_LWM2M_Request_t *_request= (BC66LINK_LWM2M_Request_t *)_param;
	if(BC66LINK_LWM2M_OBSERVE_OBSERVE== _request->flag)
	{
		eReadRequest.lwm2mType= BC66LINK_LWM2M_OBSERVE_RESPONSE;
		eReadRequest.messageId= _request->messageId;
		eReadRequest.objectId= _request->objectId;
		eReadRequest.instanceId= _request->instanceId;
		eReadRequest.resourceIndex= 0;
		eReadRequest.resourceCount= 1;
		eReadRequest.resourceIds[eReadRequest.resourceIndex]= _request->resourceId;
	}
}

void NBLWM2M_ProcessReadRequest(void)
{
process_read_request_restart:
	eBc66Trx.lwm2m.ReadResponse.messageId= eReadRequest.messageId;
	eBc66Trx.lwm2m.ReadResponse.result= BC66LINK_LWM2M_REQUEST_RESULT_CONTENT;
	eBc66Trx.lwm2m.ReadResponse.objectId= eReadRequest.objectId;
	eBc66Trx.lwm2m.ReadResponse.instanceId= eReadRequest.instanceId;
	eBc66Trx.lwm2m.ReadResponse.resourceId= eReadRequest.resourceIds[eReadRequest.resourceIndex];
	eBc66Trx.lwm2m.ReadResponse.value= (char *)pucValueBuffer;
	eBc66Trx.lwm2m.ReadResponse.index= (eReadRequest.resourceCount- eReadRequest.resourceIndex)- 1;

	for(int i= 0; i< NBLWOBJ_TYPE_MAX; i++)
	{
		if(eReadRequest.objectId== config.nbiot.lwm2m.obj[i].id)
		{
			if(-1== eReadRequest.resourceIds[eReadRequest.resourceIndex])/*read all resource*/
			{
				eReadRequest.resourceCount= 0;
				for(int j= 0; j< config.nbiot.lwm2m.obj[i].resourceCount; j++)
				{
					if((NBLWOBJ_RESOURCE_OPERATION_READ== config.nbiot.lwm2m.obj[i].resource[j].operation)|| (NBLWOBJ_RESOURCE_OPERATION_READWRITE== config.nbiot.lwm2m.obj[i].resource[j].operation))
					eReadRequest.resourceIds[eReadRequest.resourceCount++]= config.nbiot.lwm2m.obj[i].resource[j].id;
				}
				goto process_read_request_restart;
			}
			else
			{
				for(int j= 0; j< config.nbiot.lwm2m.obj[i].resourceCount; j++)
				{
					if(eReadRequest.resourceIds[eReadRequest.resourceIndex]== config.nbiot.lwm2m.obj[i].resource[j].id)
					{
						switch(config.nbiot.lwm2m.obj[i].resource[j].dataType)
						{
							case NBLWOBJ_RESOURCE_DATATYPE_STRING:
								tfp_sprintf((char *)pucValueBuffer, "%s", config.nbiot.lwm2m.obj[i].resource[j].valueS);
								eBc66Trx.lwm2m.ReadResponse.valueType= BC66LINK_LWM2M_VALUE_TYPE_STRING;
								eBc66Trx.lwm2m.ReadResponse.len= strlen((char *) pucValueBuffer);
								break;
							case NBLWOBJ_RESOURCE_DATATYPE_OPAQUE:
								break;
							case NBLWOBJ_RESOURCE_DATATYPE_INTEGER:
								tfp_sprintf((char *)pucValueBuffer, "%d", (int32_t)NBLWOBJ_GetResource(config.nbiot.lwm2m.obj[i].resource[j].type));
								eBc66Trx.lwm2m.ReadResponse.valueType= BC66LINK_LWM2M_VALUE_TYPE_INTEGER;
								eBc66Trx.lwm2m.ReadResponse.len= strlen((char *) pucValueBuffer);
								break;
							case NBLWOBJ_RESOURCE_DATATYPE_FLOAT:
								tfp_sprintf((char *)pucValueBuffer, "%d", (int32_t)NBLWOBJ_GetResource(config.nbiot.lwm2m.obj[i].resource[j].type));
								eBc66Trx.lwm2m.ReadResponse.valueType= BC66LINK_LWM2M_VALUE_TYPE_FLOAT;
								eBc66Trx.lwm2m.ReadResponse.len= strlen((char *) pucValueBuffer);
								break;
							case NBLWOBJ_RESOURCE_DATATYPE_BOOLEAN:
								tfp_sprintf((char *)pucValueBuffer, "%d", (int32_t)NBLWOBJ_GetResource(config.nbiot.lwm2m.obj[i].resource[j].type));
								eBc66Trx.lwm2m.ReadResponse.valueType= BC66LINK_LWM2M_VALUE_TYPE_BOOLEAN;
								eBc66Trx.lwm2m.ReadResponse.len= strlen((char *) pucValueBuffer);
								break;
							case NBLWOBJ_RESOURCE_DATATYPE_EXECUTABLE:
								break;
						}

						break;
					}
				}
			}

			break;
		}
	}
//	switch(eReadRequest.objectId)
//	{
//		case 3303:
//			switch(eReadRequest.resourceIds[eReadRequest.resourceIndex])
//			{
//				case -1:
//					eReadRequest.resourceCount= 0;
//					eReadRequest.resourceIds[eReadRequest.resourceCount++]= 5700;
//					eReadRequest.resourceIds[eReadRequest.resourceCount++]= 5601;
//					eReadRequest.resourceIds[eReadRequest.resourceCount++]= 5602;
//					eReadRequest.resourceIds[eReadRequest.resourceCount++]= 5603;
//					goto process_read_request_restart;
//
//				case 5700:
//					tfp_sprintf((char *)pucValueBuffer, "%d", (int32_t)SENSOR_GetValue(SENSOR_INTERNAL_TEMPERATURE));
//					eBc66Trx.lwm2m.ReadResponse.valueType= BC66LINK_LWM2M_VALUE_TYPE_FLOAT;
//					eBc66Trx.lwm2m.ReadResponse.len= strlen((char *) pucValueBuffer);
//					break;
//
//				case 5601:
//					tfp_sprintf((char *)pucValueBuffer, "%d", (int32_t)SENSOR_GetValue(SENSOR_INTERNAL_MINTEMPERATURE));
//					eBc66Trx.lwm2m.ReadResponse.valueType= BC66LINK_LWM2M_VALUE_TYPE_FLOAT;
//					eBc66Trx.lwm2m.ReadResponse.len= strlen((char *) pucValueBuffer);
//					break;
//
//				case 5602:
//					tfp_sprintf((char *)pucValueBuffer, "%d", (int32_t)SENSOR_GetValue(SENSOR_INTERNAL_MAXTEMPERATURE));
//					eBc66Trx.lwm2m.ReadResponse.valueType= BC66LINK_LWM2M_VALUE_TYPE_FLOAT;
//					eBc66Trx.lwm2m.ReadResponse.len= strlen((char *) pucValueBuffer);
//					break;
//
//				default:
//					eBc66Trx.lwm2m.ReadResponse.result= BC66LINK_LWM2M_REQUEST_RESULT_BADREQUEST;
//					break;
//			}
//			break;
//
//		case 10266:
//			switch(eReadRequest.resourceIds[eReadRequest.resourceIndex])
//			{
//				default:
//					eBc66Trx.lwm2m.ReadResponse.result= BC66LINK_LWM2M_REQUEST_RESULT_BADREQUEST;
//					break;
//			}
//			break;
//
//		default:
//			eBc66Trx.lwm2m.ReadResponse.result= BC66LINK_LWM2M_REQUEST_RESULT_BADREQUEST;
//			break;
//	}

	eBc66Trx.lwm2mType= eReadRequest.lwm2mType;
	if(SUCCESS== BC66LINK_Enqueue(&eBc66Trx))
	{
		eReadRequest.resourceIndex++;
	}
}

void NBLWM2M_Init(void)
{
	BC66LINK_Init();
	BC66LINK_LWM2M_SetReadRequestCallback(NBLWM2M_ReadRequest);
	BC66LINK_LWM2M_SetObserveRequestCallback(NBLWM2M_ObserveRequest);

	eBc66Trx.lwm2m.Register.enableBootstrap= config.nbiot.lwm2m.enableBootstrap;
	eBc66Trx.lwm2m.Register.serverIP= config.nbiot.lwm2m.serverIP;
	eBc66Trx.lwm2m.Register.port= config.nbiot.lwm2m.port;
	eBc66Trx.lwm2m.Register.endpointName= config.nbiot.lwm2m.endpointName;
	eBc66Trx.lwm2m.Register.lifetime= config.nbiot.lwm2m.lifetime;
	eBc66Trx.lwm2m.Register.securityMode= config.nbiot.lwm2m.securityMode;
	eBc66Trx.lwm2m.Register.pskId= config.nbiot.lwm2m.pskId;
	eBc66Trx.lwm2m.Register.psk= config.nbiot.lwm2m.psk;
}

void NBLWM2M_Task(void)
{
	static bool _isRegistered= false;
	static bool _objectAddedCount= 0;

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
			_objectAddedCount++;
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
	else if(NBLWOBJ_TYPE_MAX> _objectAddedCount)
	{
		eBc66Trx.lwm2mType= BC66LINK_LWM2M_ADD_OBJECT;
		eBc66Trx.lwm2m.AddObject.objectId= config.nbiot.lwm2m.obj[_objectAddedCount].id;
		eBc66Trx.lwm2m.AddObject.instanceId= config.nbiot.lwm2m.obj[_objectAddedCount].instance;
		eBc66Trx.lwm2m.AddObject.noOfResource= config.nbiot.lwm2m.obj[_objectAddedCount].resourceCount;
		for(int i= 0; i< config.nbiot.lwm2m.obj[_objectAddedCount].resourceCount; i++)
		{
			eBc66Trx.lwm2m.AddObject.resourceId[i]= config.nbiot.lwm2m.obj[_objectAddedCount].resource[i].id;
		}

		BC66LINK_Enqueue(&eBc66Trx);
	}
	else if(eReadRequest.resourceIndex!= eReadRequest.resourceCount)/*still have unfinished business, ignore*/
	{
		NBLWM2M_ProcessReadRequest();
	}


	/*Check if we need to response to object query*/

	/*Check if we need to update the object.*/

}

uint8_t NBLWM2M_TaskState(void)
{
	return BC66LINK_TaskState();
}
