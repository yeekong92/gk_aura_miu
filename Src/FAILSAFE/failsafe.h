/*
 * failsafe.h
 *
 *  Created on: 19 Nov 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#ifndef FAILSAFE_FAILSAFE_H_
#define FAILSAFE_FAILSAFE_H_

#include "main.h"

typedef enum
{
	NMI_SwReset= 		0b1,
	HARDFAULT_SwReset= 	0b10,
	MEMANAGE_SwReset= 	0b100,
	BUSFAULT_SwReset= 	0b1000,
	USAGEFAULT_SwReset=	0b10000,
	SVC_HANDLER_SwReset=0b100000,
	DEBUG_MON_SwReset= 	0b1000000,
	PENDSV_SwReset= 	0b10000000,
	SWDG_SwReset= 		0b100000000,/*software watchdog*/
	SYSTEM_SwReset=		0b1000000000,/*user request*/
}FAILSAVE_SwReset_t;

void FAILSAFE_SWDT_Clear(void);
void FAILSAFE_TLVRequest(TLV_t *_tlv);
void FAILSAFE_Init(void);
void FAILSAFE_Task(void);
uint8_t FAILSAFE_TaskState(void);

#endif /* FAILSAFE_FAILSAFE_H_ */
