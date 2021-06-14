/*
 * gkcoappacket.c
 *
 *  Created on: 14 Jun 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#include "common.h"
#include "gkcoappacket.h"



const char pcRegPayload[] = "35353535353535353032393030343932040000007FD891836FFAA7C0DD2AC36117E05A9D01E1AE76071E196BCE1D33"
						"95B390AA55E82A5A8D01B3995EF9F343655FF5E7B300F625AB87465C2FF6ACA42C7DE7EA2E05DFD4430"
						"A44137BA2FBA899310A723E51403D79F131CBC6BED2E67BD9C2FCD04953718CBCA2939F990BAC513779E461C6F556"
						"A23233671EDC3290A5B02C85490A6C52A2D13040ECCABA88FB97D53ADA5BA24BA9BE11F64C25F99792C2C71E5E96A"
						"8B845B6F82A15D4B02DDA43B1A26F0DFE9BBEE9DF2D320750439957D758651AE98601301ECC361BBCA29AE3B298C1CECA73653413F2646616D3E204D5C7";

uint16_t GKCOAPPKT_PopulateRegisterPacket(uint8_t *_payloadBuf)
{
	//uint32_t _payloadLen= strlen(pcRegPayload)/ 2;
	//UTILI_HexStringToBytes(_payloadBuf, pcRegPayload, _payloadLen);

	uint32_t _payloadLen= 0;

	memcpy(_payloadBuf+ _payloadLen, config.info.hwVersion, 5);_payloadLen+= 5;
	memcpy(_payloadBuf+ _payloadLen, (uint8_t *)&(config.info.fwVersion[1]), 5);/*remove v infront*/_payloadLen+= 5;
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
	_payloadBuf[_payloadLen++]= 0x00;/*msg payload type: 0x00*/

	return _payloadLen;
}
