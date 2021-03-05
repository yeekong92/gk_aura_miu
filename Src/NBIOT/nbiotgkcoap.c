/*
 * nbiotcoap.c
 *
 *  Created on: 14 Feb 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#include "common.h"
#include "nbiotgkcoap.h"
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

typedef struct
{
	bool registered;
	bool reportingIsDue;
	bool fotaRequested;
	bool fotaOnGoing;
	uint16_t fotaCount;
}GKCOAP_t;

GKCOAP_t eNbCoap= {
		.registered= false,
		.reportingIsDue= false,
		.fotaRequested= false,
		.fotaOnGoing= false,
		.fotaCount= 0,
};

uint16_t GKCOAP_PopulateRegisterPacket(uint8_t *_payloadBuf)
{
	uint32_t _payloadLen= 0;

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

void GKCOAP_Init(void)
{
	BC66LINK_Init();
}

void GKCOAP_Task(void)
{
	BC66LINK_Task();

	if((true== eBc66Trx.transactionInQueue)|| (true== eBc66Trx.transactionInProgress))
	{
		return;
	}

	if(true== eBc66Trx.transactionCompleted)
	{
		eBc66Trx.transactionCompleted= false;
	}

	/*Check if we can already transmit or not.*/
	if(false== BC66LINK_TransmissionIsReady())
	{
		/*TODO: intermittent network disruption handling required, for example device is de-attached halfway.*/
		return;
	}

	if(false== eNbCoap.registered)
	{
		uint16_t _len= GKCOAP_PopulateRegisterPacket((uint8_t *)pucBuffer);

	}
}

uint8_t GKCOAP_TaskState(void)
{
	return BC66LINK_TaskState();
}
