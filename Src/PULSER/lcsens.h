/*
 * lcsens.h
 *
 *  Created on: 22 Feb 2022
 *      Author: muhammad.ahmad@georgekent.net
 */

#ifndef PULSER_LCSENS_H_
#define PULSER_LCSENS_H_

#include "main.h"

#define LCSENS_CFG_SENSOR_COUNT 				3
#define LCSENS_CFG_MAX_DAC_STEP					12
#define LCSENS_CFG_LPTIM1_AUTORELOAD_VALUE		0xFFFF
#define LCSENS_CFG_LPTIM2_AUTORELOAD_VALUE		0xFFFF

typedef struct
{
	uint8_t DACLevel[LCSENS_CFG_MAX_DAC_STEP];
	uint8_t captureDelay;
	uint8_t minCount;
	uint8_t maxCount;
	uint8_t detectPercentage;
	uint8_t detectThreshold;
}LCSENS_Sensor_t;

typedef struct
{
	int32_t count;/*lptim value*/
	uint8_t  currBitmap;
	uint8_t  prevBitmap;
	uint8_t	 transitionTable[8];
	uint8_t  initialTransitionVal;
	uint8_t  currTransitionVal;
	uint8_t  prevTransitionVal;
	uint32_t fwdTransitionCnt;
	uint32_t bwdTransitionCnt;
	uint32_t fwdRevolutionCnt;
	uint32_t bwdRevolutionCnt;
	LCSENS_Sensor_t sensor[LCSENS_CFG_SENSOR_COUNT];
}LCSENS_t;


#endif /* PULSER_LCCSENS_H_ */
