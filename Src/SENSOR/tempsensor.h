/*
 * tempsensor.h
 *
 *  Created on: 18 Jan 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#ifndef SENSOR_TEMPSENSOR_H_
#define SENSOR_TEMPSENSOR_H_

#include "main.h"

typedef enum
{
	Internal,
	External,
}TEMPSENSOR_t;

int8_t TEMPSENSOR_Read(TEMPSENSOR_t _type);
void TEMPSENSOR_Init(bool _enableInternal, bool _enableExternal);
void TEMPSENSOR_Task(void);
uint8_t TEMPSENSOR_TaskState(void);

#endif /* SENSOR_TEMPSENSOR_H_ */
