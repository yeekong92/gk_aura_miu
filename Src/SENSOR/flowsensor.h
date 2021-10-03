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
	FLOWRATE_FlowStats,
	FLOWRATEMIN_FlowStats,
	FLOWRATEMAX_FlowStats,
	FLOWRATESLOW_FlowStats,
	BACKFLOW_FlowStats,
	BACKFLOWMAX_FlowStats,
}FLOWSENSOR_FlowStats_t;

typedef struct
{
	bool enabled;
	uint32_t samplingPeriod_ms;
	float flowrate;
	float flowrateMin;
	float flowrateMax;
	float flowrateSlow;
	float backflow;
	float backflowMax;
	uint32_t samplingTimeMultiplier;
	int32_t previousPulse;
	uint32_t previousBackflow;
	uint32_t totalBackflowPulse;
	uint32_t backflowThreshold;
	int32_t previousValue;
	int32_t previousBackflowMarker;
	uint32_t backflowValueMarker;
	uint32_t currentBackflowValue;
	PULSECNTR_CounterDirection_t previousDirection;
	uint8_t backflowMaskBit;
	bool backflowDetected;
}FLOWSENSOR_Task_t;

float FLOWSENSOR_Get(FLOWSENSOR_FlowStats_t _type);
void FLOWSENSOR_Init(void);
void FLOWSENSOR_Task(void);
uint8_t FLOWSENSOR_TaskState(void);

#endif /* SENSOR_FLOWSENSOR_H_ */
