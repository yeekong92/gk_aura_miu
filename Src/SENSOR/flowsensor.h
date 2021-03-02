/*
 * flowsensor.h
 *
 *  Created on: 8 Feb 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#ifndef SENSOR_FLOWSENSOR_H_
#define SENSOR_FLOWSENSOR_H_

#include "main.h"

typedef enum
{
	FLOWSENSOR_FLOWRATE,
	FLOWSENSOR_FLOWRATEMIN,
	FLOWSENSOR_FLOWRATEMAX,
	FLOWSENSOR_FLOWRATESLOW,
	FLOWSENSOR_BACKFLOW,
	FLOWSENSOR_BACKFLOWMAX,
}FLOWSENSOR_t;

typedef struct
{
	bool enabled;
	uint32_t samplingPeriod;
	float flowrate;
	float flowrateMin;
	float flowrateMax;
	float flowrateSlow;
	float backflow;
	float backflowMax;
	uint32_t samplingTimeMultiplier;
	int32_t previousPulse;
	uint32_t previousBackflow;
}FLOWSENSOR_Task_t;

float FLOWSENSOR_Get(FLOWSENSOR_t _type);
void FLOWSENSOR_Init(void);
void FLOWSENSOR_Task(void);
uint8_t FLOWSENSOR_TaskState(void);

#endif /* SENSOR_FLOWSENSOR_H_ */
