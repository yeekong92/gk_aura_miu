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
	NMI_Reset= 			0b1,
	HARDFAULT_Reset= 	0b10,
	MEMANAGE_Reset= 	0b100,
	BUSFAULT_Reset= 	0b1000,
	USAGEFAULT_Reset=	0b10000,
	SVC_HANDLER_Reset=	0b100000,
	DEBUG_MON_Reset= 	0b1000000,
	PENDSV_Reset= 		0b10000000,
	SWDG_Reset= 		0b100000000,/*software watchdog*/
	USER_Reset=			0b1000000000,/*user reset*/
	SHUTDOWN_Reset=		0b10000000000,/*user shutdown*/
	FWU_Reset=			0b100000000000,/*firmware upgrade reset*/
	FS_CORR_CFG_Reset=	0b1000000000000,/*failsafe stored config corrupted*/
	PVD_PVM_Reset=		0b10000000000000,
	FIREWALL_Reset=		0b100000000000000,
	OB_LOAD_Reset=		0b1000000000000000,
	NRST_PIN_Reset=		0b10000000000000000,
	BOR_Reset=			0b100000000000000000,
	IWDG_Reset=			0b1000000000000000000,
	WWDG_Reset=			0b10000000000000000000,
	LOW_POWER_Reset=	0b100000000000000000000,
}FAILSAVE_Reset_t;

typedef struct
{
	uint32_t PC;
	uint32_t flag;
	uint32_t timestamp;
}FAILSAVE_ResetInfo_t;

#define FAILSAVE_CFG_RESET_LOG_COUNT	16
#define FAILSAVE_CFG_WORD_A				0xB4B1
#define FAILSAVE_CFG_WORD_B				0x8A81

void FAILSAFE_PVD_DeInit(void);
bool FAILSAFE_CFG_IsCorrupted(void);
void FAILSAFE_SWDG_Clear(void);
void FAILSAFE_TLVRequest(TLV_t *_tlv);
void FAILSAFE_Save(void);
void FAILSAFE_Init(void);
void FAILSAFE_Task(void);
uint8_t FAILSAFE_TaskState(void);

#endif /* FAILSAFE_FAILSAFE_H_ */
