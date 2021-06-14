/*
 * nbiotcoap.c
 *
 *  Created on: 14 Feb 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#include "common.h"
#include "gkcoap.h"
#include "bc66link.h"
#include "logger.h"
#include "printf.h"
#include "sensor.h"

__IO static BC66LINK_Transaction_t eBc66Trx= {
		.type= BC66LINK_TRANSACTION_TYPE_COAP,
		.timeout= 20000,
		.TransactionCompletedCb= NULL,
};
__IO static LOGGER_Transaction_t eLoggerTrx;
__IO static char pucBuffer[512];
__IO static GKCOAP_COAP_Request_t eRequest;

static bool bCoapCreateDone= false;
static uint8_t ucCoapCreateRetry= 0;

typedef struct
{
	uint8_t configOptionStatus;
	uint8_t sendStatus;/*0= success, 1= failed, 0xFF= pending*/
	uint8_t responseStatus;/*0= success, 1= failed, 0xFF= pending*/
	bool registered;
	bool registerError;
	bool reportingIsDue;
	bool fotaRequested;
	bool fotaOnGoing;
	uint16_t fotaCount;
}GKCOAP_t;

GKCOAP_t eNbCoap= {
		.registered= false,
		.registerError= false,
		.reportingIsDue= false,
		.fotaRequested= false,
		.fotaOnGoing= false,
		.fotaCount= 0,
};

static void GKCOAP_SetTimeout(uint32_t _miliseconds)
{
	if(0!= _miliseconds)
	{
		MGT_Sleep(Nbiot_GKCOAP_TaskId, _miliseconds);
	}
}

static bool GKCOAP_IsTimeout(void)
{
	return (true== MGT_IsAwake(Nbiot_GKCOAP_TaskId));
}

const char pcRegPayload[] = "35353535353535353032393030343932040000007FD891836FFAA7C0DD2AC36117E05A9D01E1AE76071E196BCE1D33"
						"95B390AA55E82A5A8D01B3995EF9F343655FF5E7B300F625AB87465C2FF6ACA42C7DE7EA2E05DFD4430"
						"A44137BA2FBA899310A723E51403D79F131CBC6BED2E67BD9C2FCD04953718CBCA2939F990BAC513779E461C6F556"
						"A23233671EDC3290A5B02C85490A6C52A2D13040ECCABA88FB97D53ADA5BA24BA9BE11F64C25F99792C2C71E5E96A"
						"8B845B6F82A15D4B02DDA43B1A26F0DFE9BBEE9DF2D320750439957D758651AE98601301ECC361BBCA29AE3B298C1CECA73653413F2646616D3E204D5C7";

uint16_t GKCOAP_PopulateRegisterPacket(uint8_t *_payloadBuf)
{
	uint32_t _payloadLen= strlen(pcRegPayload)/ 2;

	UTILI_HexStringToBytes(_payloadBuf, pcRegPayload, _payloadLen);

//	memcpy(_payloadBuf+ _payloadLen, config.info.hwVersion, 5);_payloadLen+= 5;
//	memcpy(_payloadBuf+ _payloadLen, (uint8_t *)&(config.info.fwVersion[1]), 5);/*remove v infront*/_payloadLen+= 5;
//
//	uint32_t _seconds;
//	if(true== config.nbiot.useStartTime)
//	{
//		_seconds= config.nbiot.idlePeriod* 60;
//	}
//	else
//	{
//		_seconds= LOGGER_TickInSeconds(METER_LOG_GetLogTickType(), config.nbiot.transmissionTickValue);
//	}
//	memcpy(_payloadBuf+ _payloadLen, &_seconds, 4);_payloadLen+= 4;
//
//	_seconds= LOGGER_TickInSeconds(METER_LOG_GetLogTickType(), METER_LOG_GetLogTickValue());
//	memcpy(_payloadBuf+ _payloadLen, &_seconds, 4);_payloadLen+= 4;
//	memcpy(_payloadBuf+ _payloadLen, &config.info.longitude, 4);_payloadLen+= 4;
//	memcpy(_payloadBuf+ _payloadLen, &config.info.latitude, 4);_payloadLen+= 4;
//	_payloadBuf[_payloadLen++]= config.info.meterModel= UTILI_GetMeterModel(config.misc.transmissionType, config.pulseCntr.literPerPulse, config.pulseCntr.mode, config.info.serialNo[5]);
//	memcpy(_payloadBuf+ _payloadLen, &config.info.initialMeterReading, 4);_payloadLen+= 4;
//	memcpy(_payloadBuf+ _payloadLen, &config.info.initialPulseReading, 4);_payloadLen+= 4;
//	memcpy(_payloadBuf+ _payloadLen, &config.info.imsi, 16);_payloadLen+= 16;
//	memcpy(_payloadBuf+ _payloadLen, &config.info.iccid, 20);_payloadLen+= 20;
//	_payloadBuf[_payloadLen++]= config.sensors.statusEnabledMask;
//	memcpy(_payloadBuf+ _payloadLen, &config.sensors.lowVBattThreshold, 4);_payloadLen+= 4;
//	float adjustedThreshold;/*adjust from l/s to l/h*/
//	adjustedThreshold= config.pulseCntr.pipe.burstThreshold* 3600;
//	memcpy(_payloadBuf+ _payloadLen, (uint8_t *)&(adjustedThreshold), 4);_payloadLen+= 4;/*adjust from l/hr to l/s*/
//	memcpy(_payloadBuf+ _payloadLen, (uint8_t *)&(config.pulseCntr.pipe.burstSamplingInterval), 4);_payloadLen+= 4;
//	memcpy(_payloadBuf+ _payloadLen, (uint8_t *)&(config.pulseCntr.pipe.noConsumpSamplingInterval), 4);_payloadLen+= 4;
//	adjustedThreshold= config.pulseCntr.pipe.leakageThreshold* 3600;
//	memcpy(_payloadBuf+ _payloadLen, (uint8_t *)&(adjustedThreshold), 4);_payloadLen+= 4;/*adjust from l/hr to l/s*/
//	memcpy(_payloadBuf+ _payloadLen, (uint8_t *)&(config.pulseCntr.pipe.leakageSamplingInterval), 4);_payloadLen+= 4;
//	memcpy(_payloadBuf+ _payloadLen, (uint8_t *)&(config.pulseCntr.pipe.backflowThreshold), 4);_payloadLen+= 4;
//	memcpy(_payloadBuf+ _payloadLen, &config.info.coapIP, 16);_payloadLen+= 16;
//	memcpy(_payloadBuf+ _payloadLen, &config.info.coapPort, 5);_payloadLen+= 5;
//	memcpy(_payloadBuf+ _payloadLen, &config.info.coapIP2, 16);_payloadLen+= 16;
//	memcpy(_payloadBuf+ _payloadLen, &config.info.coapPort2, 5);_payloadLen+= 5;
//	_payloadBuf[_payloadLen++]= config.nbiot.activeIPPortSet;
//	memcpy(_payloadBuf+ _payloadLen, (uint8_t *)&(config.info.apn), 33);_payloadLen+= 33;
//	memcpy(_payloadBuf+ _payloadLen, (uint8_t *)&(config.nbiot.periodicTau), 4);_payloadLen+= 4;
//	memcpy(_payloadBuf+ _payloadLen, (uint8_t *)&(config.nbiot.activeTime), 4);_payloadLen+= 4;
//	memcpy(_payloadBuf+ _payloadLen, (uint8_t *)&(config.nbiot.pagingTime), 4);_payloadLen+= 4;
//	memcpy(_payloadBuf+ _payloadLen, (uint8_t *)&(config.nbiot.edrx), 4);_payloadLen+= 4;
////	memcpy(_payloadBuf+ _payloadLen, (uint8_t *)&(nbiot.status.cereg.periodicTau), 4);_payloadLen+= 4;
////	memcpy(_payloadBuf+ _payloadLen, (uint8_t *)&(nbiot.status.cereg.activeTime), 4);_payloadLen+= 4;
////	memcpy(_payloadBuf+ _payloadLen, (uint8_t *)&(nbiot.status.eDrx.pagingTime), 4);_payloadLen+= 4;
////	memcpy(_payloadBuf+ _payloadLen, (uint8_t *)&(nbiot.status.eDrx.provided), 4);_payloadLen+= 4;
//	memcpy(_payloadBuf+ _payloadLen, (uint8_t *)&(config.nbiot.attachBackoffPeriod), 4);_payloadLen+= 4;
//
//	_payloadBuf[_payloadLen++]= 0x00;/*msg payload type: 0x00*/

	return _payloadLen;
}

void GKCOAP_Response(void *_param)
{
	BC66LINK_COAP_Response_t *_response= (BC66LINK_COAP_Response_t *)_param;

	eNbCoap.responseStatus= 0;
}

void GKCOAP_Request(void *_param)
{
	BC66LINK_COAP_Request_t *_request= (BC66LINK_COAP_Request_t *)_param;
}

void GKCOAP_Recovery(void *_param)
{
	BC66LINK_COAP_Recovery_t *_recovery= (BC66LINK_COAP_Recovery_t *)_param;

	DBG_Print("GKCOAP Recovery.\r\n");

	if(1== _recovery->state)/*fail, need to re-create using AT+QCOAPCREATE after failure*/
	{
		bCoapCreateDone= false;
		DBG_Print("GKCOAP Recovery triggered.\r\n");
	}
}

void GKCOAP_App_Register(void)
{
	static uint8_t _state= 0;

	switch(_state)
	{
		case 0:
			{
				eBc66Trx.coapType= BC66LINK_COAP_CONFIG_OPTION;
				eBc66Trx.coap.ConfigOption.optCount= 1;
				eBc66Trx.coap.ConfigOption.optName[0]= 11;/*Uri-Path*/
				eBc66Trx.coap.ConfigOption.optValue[0]= config.nbiot.gkcoap.serverURI;

				if(SUCCESS== BC66LINK_Enqueue(&eBc66Trx))
				{
					GKCOAP_SetTimeout(config.nbiot.gkcoap.transactionTimeoutMs);
					eNbCoap.configOptionStatus= 0xFF;/*pending*/
					_state= 1;
				}
			}
			break;
		case 1:
			{
				if(0== eNbCoap.configOptionStatus)
				{
					_state= 2;
				}
				else if((1== eNbCoap.configOptionStatus)|| (true== GKCOAP_IsTimeout()))
				{
					_state= 5;/*backoff*/
				}
			}
			break;
		case 2:
			{
				uint16_t _len= GKCOAP_PopulateRegisterPacket((uint8_t *)pucBuffer);
				eBc66Trx.coapType= BC66LINK_COAP_SEND;
				eBc66Trx.coap.Send.type= 0;/*CON*/
				eBc66Trx.coap.Send.methodRspcode= 2;/*POST*/
				eBc66Trx.coap.Send.ipAddr= config.nbiot.gkcoap.serverIP;
				eBc66Trx.coap.Send.port= config.nbiot.gkcoap.serverPort;
				eBc66Trx.coap.Send.length= _len;
				eBc66Trx.coap.Send.data= (char *)pucBuffer;

				if(SUCCESS== BC66LINK_Enqueue(&eBc66Trx))
				{
					GKCOAP_SetTimeout(config.nbiot.gkcoap.transactionTimeoutMs);
					eNbCoap.sendStatus= 0xFF;/*pending*/
					eNbCoap.responseStatus= 0xFF;/*pending*/
					_state= 3;
				}
			}
			break;
		case 3:
			if((0== eNbCoap.sendStatus)&& (0== eNbCoap.responseStatus))
			{
				_state= 4;
			}
			else if((1== eNbCoap.sendStatus)|| (1== eNbCoap.responseStatus)|| (true== GKCOAP_IsTimeout()))
			{
				_state= 5;/*backoff*/
				DBG_Print("GKCOAP Register Error.\r\n");
			}
			break;
		case 4:
			/*done*/
			//break;
		case 5:/*backoff*/
			GKCOAP_SetTimeout(45*1000);
			_state= 6;
			break;
		case 6:
			if(true== GKCOAP_IsTimeout())
			{
				_state= 0;/*retry*/
			}
			break;
		default:
			break;
	}
}

void GKCOAP_Init(void)
{
	BC66LINK_Init();
	BC66LINK_COAP_SetResponseCallback(GKCOAP_Response);
	BC66LINK_COAP_SetRequestCallback(GKCOAP_Request);
	BC66LINK_COAP_SetRecoveryCallback(GKCOAP_Recovery);/*this is important, we may need to re-create COAP after deep sleep*/
}

void GKCOAP_Task(void)
{
	static uint8_t _CoapCreateRetry= 0;
	BC66LINK_Task();

	if((true== eBc66Trx.transactionInQueue)|| (true== eBc66Trx.transactionInProgress))
	{
		return;
	}

	if(true== eBc66Trx.transactionCompleted)
	{
		eBc66Trx.transactionCompleted= false;
		switch(eBc66Trx.coapType)
		{
			case BC66LINK_COAP_CREATE:
				if(BC66LINK_TRANSACTION_STATUS_SUCCESS== eBc66Trx.status)
				{
					bCoapCreateDone= true;
					ucCoapCreateRetry= 0;
				}
				else
				{
					ucCoapCreateRetry++;
					if(3<= ucCoapCreateRetry)
					{
						DBG_Print("GKCOAP Create retry exceeded.\r\n");
						ucCoapCreateRetry= 0;
						/*TODO: request bc66 reboot*/
						BC66LINK_HardReset();
					}
				}
				break;

			case BC66LINK_COAP_CONFIG_OPTION:
				eNbCoap.configOptionStatus= (BC66LINK_TRANSACTION_STATUS_SUCCESS== eBc66Trx.status)? 0: 1;
				break;

			case BC66LINK_COAP_SEND:
				eNbCoap.sendStatus= (BC66LINK_TRANSACTION_STATUS_SUCCESS== eBc66Trx.status)? 0: 1;
				break;

			default:
				break;

		}
	}

	/*Check if we can already transmit or not.*/
	if(false== BC66LINK_TransmissionIsReady())
	{
		/*TODO: intermittent network disruption handling required, for example device is de-attached halfway.*/
		return;
	}

	if(false== bCoapCreateDone)
	{
		eBc66Trx.coapType= BC66LINK_COAP_CREATE;
		eBc66Trx.coap.Create.port= config.nbiot.gkcoap.localPort;
		eBc66Trx.coap.Create.mode= config.nbiot.gkcoap.mode;
		eBc66Trx.coap.Create.pskId= config.nbiot.gkcoap.pskId;
		eBc66Trx.coap.Create.psk= config.nbiot.gkcoap.psk;

		BC66LINK_Enqueue(&eBc66Trx);
	}
	else
	{
		static uint16_t _appState= 0;
		switch(_appState)
		{
			case 0:/*register*/
				GKCOAP_App_Register();
				break;
		}
	}
}

uint8_t GKCOAP_TaskState(void)
{
	return BC66LINK_TaskState();
}
