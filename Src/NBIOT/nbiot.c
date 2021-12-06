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
				BC66LINK_Reset();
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
				_tlv->rv[_tlv->rl++]= BC66LINK_SIMIsPresent();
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
					BC66LINK_TestMode(_tlv->v[1], (uint32_t)((uint32_t *)&_tlv->v[2]), _tlv->v[6]);
				}
			}
			break;

		case SET_MODEM_OPR_PARAMS_NbiotTLVTag:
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
