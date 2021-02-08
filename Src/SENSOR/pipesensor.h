/*
 * pipesensor.h
 *
 *  Created on: 8 Feb 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#ifndef SENSOR_SENSOR_HW_PIPESENSOR_H_
#define SENSOR_SENSOR_HW_PIPESENSOR_H_

#include "main.h"

uint32_t PIPESENSE_BackFlow_GetCurrentValue(void);
bool PIPESENSE_BackFlow_GetFlag(void);
void PIPESENSE_BackFlow_SetFlag(bool _flag);
bool PIPESENSE_Burst_GetFlag(void);
void PIPESENSE_Burst_SetFlag(bool _flag);
bool PIPESENSE_NoConsumption_GetFlag(void);
void PIPESENSE_NoConsumption_SetFlag(bool _flag);
bool PIPESENSE_Leakage_GetFlag(void);
void PIPESENSE_Leakage_SetFlag(bool _flag);
void PIPESENSE_Init(void);
void PIPESENSOR_Task(void);
uint8_t PIPESENSOR_TaskState(void);

#endif /* SENSOR_SENSOR_HW_PIPESENSOR_H_ */
