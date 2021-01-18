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
}TEMPSENSOR_TypeDef;

int8_t TEMPSENSOR_Read(TEMPSENSOR_TypeDef _type);
void TEMPSENSOR_Init(bool _enableInternal, bool _enableExternal);
void TEMPSENSOR_Task(void);
bool TEMPSENSOR_KeepAwake(void);

#endif /* SENSOR_TEMPSENSOR_H_ */
