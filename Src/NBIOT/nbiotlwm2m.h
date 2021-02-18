/*
 * nbiotlwm2m.h
 *
 *  Created on: 14 Feb 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#ifndef NBIOT_NBIOTLWM2M_H_
#define NBIOT_NBIOTLWM2M_H_

#include "main.h"

void NBLWM2M_Init(void);
void NBLWM2M_Task(void);
uint8_t NBLWM2M_TaskState(void);

#endif /* NBIOT_NBIOTLWM2M_H_ */
