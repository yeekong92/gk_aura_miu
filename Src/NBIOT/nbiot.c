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
			}
			break;

		case SET_CONFIG_NbiotTLVTag:
			{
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
				_tlv->rv[_tlv->rl++]= BC66LINK_NetworkIsRegistered();
				_tlv->rv[_tlv->rl++]= BC66LINK_NetworkIsDenied();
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
						_obj= &config.nbiot.lwm2m.lwObj[_tlv->v[1]];
						_tlv->rv[_tlv->rl++]= _obj->type;
						_tlv->rl+= UTILI_Array_Copy16(_tlv->rv+ _tlv->rl, _obj->id);
						_tlv->rl+= UTILI_Array_Copy32(_tlv->rv+ _tlv->rl, _obj->version);
						_tlv->rl+= _obj->instance;
						_tlv->rl+= _obj->resourceCount;
						for(int i= 0; i<= _obj->resourceCount; i++)
						{
							_tlv->rl+= UTILI_Array_Copy16(_tlv->rv+ _tlv->rl, _obj->resource[i].attr.id);
							_tlv->rl+= _obj->resource[i].attr.operation;
							_tlv->rl+= _obj->resource[i].attr.type;
							_tlv->rl+= _obj->resource[i].observe;
							_tlv->rl+= _obj->resource[i].notify;
							_tlv->rl+= _obj->resource[i].written;
							_tlv->rl+= UTILI_Array_Copy16(_tlv->rv+ _tlv->rl, _obj->resource[i].valueLen);
							_tlv->rl+= UTILI_Array_Copy16(_tlv->rv+ _tlv->rl, _obj->resource[i].valueMaxLen);
							if(STRING_ResourceType== _obj->resource[i].attr.type)
							{
								_tlv->rl+= UTILI_Array_CopyString(_tlv->rv+ _tlv->rl, _obj->resource[i].value.string);
							}
							else
							{
								_tlv->rl+= UTILI_Array_Copy(_tlv->rv+ _tlv->rl, _obj->resource[i].value.opaque, sizeof(LWOBJ_ValueType_t));
							}
						}
						break;
					default:
						_tlv->rv[0]= ERROR;
						return;
				}
			}
			break;

		case LWM2M_SET_CONFIG_NbiotTLVTag:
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
