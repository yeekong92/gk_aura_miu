/*
 * nbiot.c
 *
 *  Created on: 5 Feb 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#include "common.h"
#include "nbiot.h"
#include "lwm2m.h"
#include "gkcoap.h"

void NBIOT_TLVRequest(TLV_t *_tlv)
{
	_tlv->rv[0]= SUCCESS;
	_tlv->rl= 1;

	switch(_tlv->t)
	{
		case GET_INFO_NbiotTLVTag:
			{
				uint8_t _len= 0;
				char *_string;
				_tlv->rv[_tlv->rl++]= _tlv->v[0];
				switch(_tlv->v[0])
				{
					case 0:
						_string= (char*)sBC66Link.BC66Version;
						break;
					case 1:
						_string= config.nbiot.imei;
						break;
					case 2:
						_string= config.nbiot.imsi;
						break;
					case 3:
						_string= config.nbiot.iccid;
						break;
					case 4:
						_string= config.nbiot.pdpAddress;
						break;
					default:
						_tlv->rv[0]= ERROR;
						return;
				}
				_len= strlen(_string);
				memcpy(_tlv->rv+ _tlv->rl, _string, _len);
				_tlv->rl+= _len;
				_tlv->rv[_tlv->rl++]= '\0';
			}
			break;

		case GET_CONFIG_NbiotTLVTag:
			{
				_tlv->rv[_tlv->rl++]= _tlv->v[0];
				switch(_tlv->v[0])
				{
					case 0:
						_tlv->rl+= UTILI_Array_Copy32(_tlv->rv+ _tlv->rl, config.nbiot.activeTime);
						_tlv->rl+= UTILI_Array_Copy32(_tlv->rv+ _tlv->rl, config.nbiot.periodicTau);
						_tlv->rl+= UTILI_Array_Copy32(_tlv->rv+ _tlv->rl, config.nbiot.edrx);
						_tlv->rl+= UTILI_Array_Copy32(_tlv->rv+ _tlv->rl, config.nbiot.pagingTime);
						_tlv->rl+= UTILI_Array_Copy16(_tlv->rv+ _tlv->rl, config.nbiot.delayBetweenCSQ_s);
						_tlv->rl+= UTILI_Array_Copy16(_tlv->rv+ _tlv->rl, config.nbiot.maximumCSQRetry);
						_tlv->rl+= UTILI_Array_Copy32(_tlv->rv+ _tlv->rl, config.nbiot.restartDelay_ms);
						_tlv->rl+= UTILI_Array_Copy16(_tlv->rv+ _tlv->rl, config.nbiot.maxUnknwonFailureAllowed);
						break;
					case 1:
						_tlv->rl+= UTILI_Array_Copy32(_tlv->rv+ _tlv->rl, config.nbiot.rteActiveTime);
						_tlv->rl+= UTILI_Array_Copy32(_tlv->rv+ _tlv->rl, config.nbiot.rtePeriodicTau);
						_tlv->rl+= UTILI_Array_Copy32(_tlv->rv+ _tlv->rl, config.nbiot.rteEdrx);
						_tlv->rl+= UTILI_Array_Copy32(_tlv->rv+ _tlv->rl, config.nbiot.rtePagingTime);
						break;
					case 2:
						_tlv->rl+= UTILI_Array_Copy32(_tlv->rv+ _tlv->rl, config.nbiot.rteTransmitAttemptedCount);
						_tlv->rl+= UTILI_Array_Copy32(_tlv->rv+ _tlv->rl, config.nbiot.rteTransmitFailedCount);
						_tlv->rl+= UTILI_Array_Copy32(_tlv->rv+ _tlv->rl, config.nbiot.rteAttachCount);
						_tlv->rl+= UTILI_Array_Copy32(_tlv->rv+ _tlv->rl, config.nbiot.rteDisattachCount);
						_tlv->rl+= UTILI_Array_Copy32(_tlv->rv+ _tlv->rl, config.nbiot.rteSimNotDetectedCount);
						break;
					default:
						_tlv->rv[0]= ERROR;
						return;
				}
			}
			break;

		case SET_CONFIG_NbiotTLVTag:
			{
				uint16_t _index= 1;
				_tlv->rv[_tlv->rl]= _tlv->v[0];
				switch(_tlv->v[0])
				{
					case 0:
						_index+= UTILI_Array_Copy32_Ptr(&(config.nbiot.activeTime), _tlv->v+ _index);
						_index+= UTILI_Array_Copy32_Ptr(&(config.nbiot.periodicTau), _tlv->v+ _index);
						_index+= UTILI_Array_Copy32_Ptr(&(config.nbiot.edrx), _tlv->v+ _index);
						_index+= UTILI_Array_Copy32_Ptr(&(config.nbiot.pagingTime), _tlv->v+ _index);
						_index+= UTILI_Array_Copy16_Ptr(&(config.nbiot.delayBetweenCSQ_s), _tlv->v+ _index);
						_index+= UTILI_Array_Copy16_Ptr(&(config.nbiot.maximumCSQRetry), _tlv->v+ _index);
						_index+= UTILI_Array_Copy32_Ptr(&(config.nbiot.restartDelay_ms), _tlv->v+ _index);
						_index+= UTILI_Array_Copy16_Ptr(&(config.nbiot.maxUnknwonFailureAllowed), _tlv->v+ _index);
						break;
					case 1:
						_index+= UTILI_Array_Copy32_Ptr(&(config.nbiot.rteActiveTime), _tlv->v+ _index);
						_index+= UTILI_Array_Copy32_Ptr(&(config.nbiot.rtePeriodicTau), _tlv->v+ _index);
						_index+= UTILI_Array_Copy32_Ptr(&(config.nbiot.rteEdrx), _tlv->v+ _index);
						_index+= UTILI_Array_Copy32_Ptr(&(config.nbiot.rtePagingTime), _tlv->v+ _index);
						break;
					case 2:
						_index+= UTILI_Array_Copy32_Ptr(&(config.nbiot.rteTransmitAttemptedCount), _tlv->v+ _index);
						_index+= UTILI_Array_Copy32_Ptr(&(config.nbiot.rteTransmitFailedCount), _tlv->v+ _index);
						_index+= UTILI_Array_Copy32_Ptr(&(config.nbiot.rteAttachCount), _tlv->v+ _index);
						_index+= UTILI_Array_Copy32_Ptr(&(config.nbiot.rteDisattachCount), _tlv->v+ _index);
						_index+= UTILI_Array_Copy32_Ptr(&(config.nbiot.rteSimNotDetectedCount), _tlv->v+ _index);
						break;
					default:
						_tlv->rv[0]= ERROR;
						return;
				}
			}
			break;

		case RESET_MODEM_NbiotTLVTag:
			{
				BC66LINK_ResetModem();
			}
			break;

		case GET_NETWORK_INFO_NbiotTLVTag:
			{
				_tlv->rv[_tlv->rl++]= config.nbiot.modemMode;
				_tlv->rv[_tlv->rl++]= sBC66Link.state;
				_tlv->rv[_tlv->rl++]= BC66LINK_SIMIsPresent();
				_tlv->rv[_tlv->rl++]= BC66LINK_NetworkIsAvailable();
				_tlv->rv[_tlv->rl++]= BC66LINK_RegistrationStatus();
				_tlv->rv[_tlv->rl++]= BC66LINK_NetworkDeniedCount();
				_tlv->rv[_tlv->rl++]= BC66LINK_TransmissionIsReady();
				_tlv->rv[_tlv->rl++]= sBC66Link.status.isConnected;
				_tlv->rv[_tlv->rl++]= sBC66Link.status.inPSM;
				_tlv->rv[_tlv->rl++]= (GKCOAP_Register_Completed()|| LWM2M_IsRegistered())? true: false;
			}
			break;

		case SET_MODEM_MODE_NbiotTLVTag:
			{
				BC66LINK_TestMode(false, 0, 0);/*exit RF signalling mode*/
				config.nbiot.modemMode= (NBIOT_ModemMode_t)_tlv->v[0];
				if(RF_SIGNALLING_ModemMode== config.nbiot.modemMode)
				{
					BC66LINK_TestMode(_tlv->v[1],  MAKELONG(_tlv->v[5], _tlv->v[4], _tlv->v[3], _tlv->v[2]), _tlv->v[6]);
				}
				BC66LINK_Reset();/*compulsory reset*/
			}
			break;

		case SET_MODEM_OPR_PARAMS_NbiotTLVTag:
			break;

		case LWM2M_GET_CONFIG_NbiotTLVTag:
			{
				LWOBJ_Obj_t *_obj;
				LWOBJ_Resource_t *_rsc;
				_tlv->rv[_tlv->rl++]= _tlv->v[0];
				switch(_tlv->v[0])
				{
					case 0:
						_tlv->rv[_tlv->rl++]= config.nbiot.lwm2m.enabled;
						_tlv->rv[_tlv->rl++]= config.nbiot.lwm2m.enableBootstrap;
						_tlv->rl+= UTILI_Array_CopyString(_tlv->rv+ _tlv->rl, config.nbiot.lwm2m.serverIP);
						_tlv->rl+= UTILI_Array_Copy16(_tlv->rv+ _tlv->rl, config.nbiot.lwm2m.serverPort);
						_tlv->rl+= UTILI_Array_CopyString(_tlv->rv+ _tlv->rl, config.nbiot.lwm2m.endpointName);
						_tlv->rl+= UTILI_Array_Copy16(_tlv->rv+ _tlv->rl, config.nbiot.lwm2m.lifetime);
						_tlv->rv[_tlv->rl++]= config.nbiot.lwm2m.securityMode;
						_tlv->rl+= UTILI_Array_CopyString(_tlv->rv+ _tlv->rl, config.nbiot.lwm2m.pskId);
						_tlv->rl+= UTILI_Array_CopyString(_tlv->rv+ _tlv->rl, config.nbiot.lwm2m.psk);
						_tlv->rv[_tlv->rl++]= MAX_ObjName;
						break;
					case 1:
						_obj= &(config.nbiot.lwm2m.lwObj[_tlv->v[1]]);
						_tlv->rv[_tlv->rl++]= _tlv->v[1];
						_tlv->rv[_tlv->rl++]= _obj->type;
						_tlv->rl+= UTILI_Array_Copy16(_tlv->rv+ _tlv->rl, _obj->id);
						_tlv->rl+= UTILI_Array_Copy32(_tlv->rv+ _tlv->rl, _obj->version);
						_tlv->rv[_tlv->rl++]= _obj->instance;
						_tlv->rv[_tlv->rl++]= _obj->resourceCount;
						break;
					case 2:
						_obj= &(config.nbiot.lwm2m.lwObj[_tlv->v[1]]);
						_rsc= &(_obj->resource[_tlv->v[2]]);
						_tlv->rv[_tlv->rl++]= _tlv->v[1];
						_tlv->rv[_tlv->rl++]= _tlv->v[2];
						_tlv->rl+= UTILI_Array_Copy16(_tlv->rv+ _tlv->rl, _rsc->attr.id);
						_tlv->rv[_tlv->rl++]= _rsc->attr.operation;
						_tlv->rv[_tlv->rl++]= _rsc->attr.type;
						_tlv->rv[_tlv->rl++]= _rsc->observe;
						_tlv->rv[_tlv->rl++]= _rsc->notify;
						_tlv->rv[_tlv->rl++]= _rsc->written;
						_tlv->rl+= UTILI_Array_Copy16(_tlv->rv+ _tlv->rl, _rsc->valueLen);
						_tlv->rl+= UTILI_Array_Copy16(_tlv->rv+ _tlv->rl, _rsc->valueMaxLen);
						_tlv->rl+= UTILI_Array_Copy(_tlv->rv+ _tlv->rl, (uint8_t*)&(_rsc->value), sizeof(LWOBJ_ValueType_t));
						break;
					case 3:
						_obj= &(config.nbiot.lwm2m.lwObj[_tlv->v[1]]);
						_rsc= &(_obj->resource[_tlv->v[2]]);
						uint16_t _offset= MAKEWORD(_tlv->v[4], _tlv->v[3]);
						uint16_t _length= MAKEWORD(_tlv->v[6], _tlv->v[5]);
						_tlv->rv[_tlv->rl++]= _tlv->v[1];
						_tlv->rv[_tlv->rl++]= _tlv->v[2];
						_tlv->rl+= UTILI_Array_Copy16(_tlv->rv+ _tlv->rl, _offset);
						_tlv->rl+= UTILI_Array_Copy16(_tlv->rv+ _tlv->rl, _length);
						if((STRING_ResourceType== _rsc->attr.type)|| (OPAQUE_ResourceType== _rsc->attr.type))
						{
							_tlv->rl+= UTILI_Array_Copy(_tlv->rv+ _tlv->rl, (_rsc->value.opaque)+ _offset, _length);
						}
						break;
					default:
						_tlv->rv[0]= ERROR;
						return;
				}
			}
			break;

		case LWM2M_SET_CONFIG_NbiotTLVTag:
			{
				LWOBJ_Obj_t *_obj;
				LWOBJ_Resource_t *_rsc;
				uint16_t _index= 1;
				_tlv->rv[_tlv->rl]= _tlv->v[0];
				switch(_tlv->v[0])
				{
					case 0:
						config.nbiot.lwm2m.enabled= _tlv->v[_index++];
						config.nbiot.lwm2m.enableBootstrap= _tlv->v[_index++];
						_index+= UTILI_Array_CopyString(config.nbiot.lwm2m.serverIP, _tlv->v+ _index);
						_index+= UTILI_Array_Copy16_Ptr(&(config.nbiot.lwm2m.serverPort), _tlv->v+ _index);
						_index+= UTILI_Array_CopyString(config.nbiot.lwm2m.endpointName, _tlv->v+ _index);
						_index+= UTILI_Array_Copy16_Ptr(&(config.nbiot.lwm2m.lifetime), _tlv->v+ _index);
						config.nbiot.lwm2m.securityMode= _tlv->v[_index++];
						_index+= UTILI_Array_CopyString(config.nbiot.lwm2m.pskId, _tlv->v+ _index);
						_index+= UTILI_Array_CopyString(config.nbiot.lwm2m.psk, _tlv->v+ _index);
						break;
					case 1:
						_obj= &(config.nbiot.lwm2m.lwObj[_tlv->v[_index++]]);
						_tlv->rv[_tlv->rl++]= _tlv->v[1];
						_obj->type= _tlv->v[_index++];
						_index+= UTILI_Array_Copy16_Ptr(&(_obj->id), _tlv->v+ _index);
						_index+= UTILI_Array_Copy32_Ptr(&(_obj->version), _tlv->v+ _index);
						_obj->instance= _tlv->v[_index++];
						_obj->resourceCount= _tlv->v[_index++];
						break;
					case 2:
						_obj= &(config.nbiot.lwm2m.lwObj[_tlv->v[_index++]]);
						_rsc= &(_obj->resource[_tlv->v[_index++]]);
						_tlv->rv[_tlv->rl++]= _tlv->v[1];
						_tlv->rv[_tlv->rl++]= _tlv->v[2];
						_index+= UTILI_Array_Copy16_Ptr(&(_rsc->attr.id), _tlv->v+ _index);
						_rsc->attr.operation= _tlv->v[_index++];
						_rsc->attr.type= _tlv->v[_index++];
						_rsc->observe= _tlv->v[_index++];
						_rsc->notify= _tlv->v[_index++];
						_rsc->written= _tlv->v[_index++];
						_index+= UTILI_Array_Copy16_Ptr(&(_rsc->valueLen), _tlv->v+ _index);
						_index+= UTILI_Array_Copy16_Ptr(&(_rsc->valueMaxLen), _tlv->v+ _index);
						if((STRING_ResourceType!= _rsc->attr.type)&& (OPAQUE_ResourceType!= _rsc->attr.type))
						{
							_index+= UTILI_Array_Copy((uint8_t*)&(_rsc->value), _tlv->v+ _index, sizeof(LWOBJ_ValueType_t));
						}
						break;
					case 3:
						_obj= &(config.nbiot.lwm2m.lwObj[_tlv->v[1]]);
						_rsc= &(_obj->resource[_tlv->v[2]]);
						uint16_t _offset= MAKEWORD(_tlv->v[4], _tlv->v[3]);
						uint16_t _length= MAKEWORD(_tlv->v[6], _tlv->v[5]);
						_tlv->rv[_tlv->rl++]= _tlv->v[1];
						_tlv->rv[_tlv->rl++]= _tlv->v[2];
						if((STRING_ResourceType== _rsc->attr.type)|| (OPAQUE_ResourceType== _rsc->attr.type))
						{
							_index+= UTILI_Array_Copy((_rsc->value.opaque)+ _offset, _tlv->v+ _index, _length);
							if((_rsc->valueLen)< (_offset + _length))
							{
								_rsc->valueLen=  (_offset + _length);
							}
						}
						break;
					default:
						_tlv->rv[0]= ERROR;
						return;
				}
			}
			break;

		case LWM2M_REQUEST_NbiotTLVTag:
			{
				_tlv->rv[_tlv->rl++]= _tlv->v[0];
				switch(_tlv->v[0])
				{
					case 0:
						LWM2M_RequestRegister();
						break;
					case 1:
						break;
					default:
						_tlv->rv[0]= ERROR;
						return;
				}
			}
			break;

		default:
			_tlv->rv[0]= ERROR;
			break;
	}
}

void NBIOT_Init(void)
{
	if(true== config.nbiot.lwm2m.enabled)
	{
		LWM2M_Init();
	}

	if(true== config.nbiot.gkcoap.enabled)
	{
		GKCOAP_Init();
	}
}

void NBIOT_Task(void)
{
	if(true== config.nbiot.lwm2m.enabled)
	{
		LWM2M_Task();
	}

	if(true== config.nbiot.gkcoap.enabled)
	{
		GKCOAP_Task();
	}
}

uint8_t NBIOT_TaskState(void)
{
	return (LWM2M_TaskState()| GKCOAP_TaskState());
}
