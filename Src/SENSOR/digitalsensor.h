/*
 * digitalsensor.h
 *
 *  Created on: 16 Jan 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#ifndef SENSOR_DIGITALSENSOR_H_
#define SENSOR_DIGITALSENSOR_H_

#include "main.h"

uint32_t DIGISENSOR_GetCount_TamperIN(void);
uint32_t DIGISENSOR_GetTotalCount_TamperIN(void);
void DIGISENSOR_ClearCount_TamperIN(void);
void  DIGISENSOR_ClearTotal_TamperIN(void);
uint32_t DIGISENSOR_GetCount_RSTamper(void);
uint32_t DIGISENSOR_GetTotalCount_RSTamper(void);
void DIGISENSOR_ClearCount_RSTamper(void);
void  DIGISENSOR_ClearTotal_RSTamper(void);
void DIGISENSOR_Init(void);
void DIGISENSOR_Task(void);
uint8_t DIGISENSOR_TaskState(void);

#endif /* SENSOR_DIGITALSENSOR_H_ */
