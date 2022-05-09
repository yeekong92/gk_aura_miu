/*
 * nbiot_define.h
 *
 *  Created on: 9 May 2022
 *      Author: muhammad.ahmad@georgekent.net
 */

#ifndef NBIOT_NBIOT_DEFINE_H_
#define NBIOT_NBIOT_DEFINE_H_

typedef struct
{
	uint32_t noOfTransmission;
	uint32_t noOfFailedTransmission;
	uint32_t noOfAttach;
	uint32_t noOfDisattach;
	uint32_t noOfSimError;
	uint32_t aveLatency_ms;
	uint32_t minLatency_ms;
	uint32_t maxLatency_ms;
	int16_t aveRsrp;
	int16_t minRsrp;
	int16_t maxRsrp;
	int16_t aveRssi;
	int16_t minRssi;
	int16_t maxRssi;
	int16_t aveSinr;
	int16_t minSinr;
	int16_t maxSinr;
	int16_t aveRsrq;
	int16_t minRsrq;
	int16_t maxRsrq;
}NBIOT_Stats_t;

#endif /* NBIOT_NBIOT_DEFINE_H_ */
