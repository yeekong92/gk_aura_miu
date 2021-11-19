/*
 * failsafe.h
 *
 *  Created on: 19 Nov 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#ifndef FAILSAFE_FAILSAFE_H_
#define FAILSAFE_FAILSAFE_H_

#include "main.h"

void FAILSAFE_SWDT_Clear(void);
void FAILSAFE_TLVRequest(TLV_t *_tlv);
void FAILSAFE_Init(void);
void FAILSAFE_Task(void);
uint8_t FAILSAFE_TaskState(void);

#endif /* FAILSAFE_FAILSAFE_H_ */
