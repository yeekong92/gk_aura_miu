/*
 * currentsensor.h
 *
 *  Created on: 19 Jan 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#ifndef SENSOR_BATTERYSENSOR_H_
#define SENSOR_BATTERYSENSOR_H_

#include "main.h"

typedef struct
{
	float VEmpty;
	float VRecovery;
	float RSense;
	uint16_t DesignCap;
	uint16_t ModelCfg;

	/*below are optional*/
//	uint16_t IChgTerm;
//	uint16_t FullSOCThr;
//	uint16_t OCVTable[16];
//	uint16_t XTable0[16];
//	uint16_t QRTable00[31];
//	uint16_t RComp0;
//	uint16_t TempCo;
}BATTSENSOR_settings_t;

void BATTSENSOR_M5_WriteParameters(void);
void BATTSENSOR_Init(void);
void BATTSENSOR_Task(void);
bool BATTSENSOR_KeepAwake(void);

#endif /* SENSOR_BATTERYSENSOR_H_ */
