/*
 * mgt.h
 *
 *  Created on: 18 Dec 2020
 *      Author: muhammad.ahmad@georgekent.net
 */

#ifndef INC_MGT_H_
#define INC_MGT_H_

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include "main.h"
#include "utili.h"

typedef enum
{
	NoTask_TaskId= 0,
	Pulse_Cntr_TaskId,
	Exti_TaskId,
	Meter_Log_TaskId,
	Nbiot_TaskId,
	Nbiot_MsgReply_SubTaskId,/*this is actually a subtask*/
	Nfc_TaskId,
	Rtc_TaskId,
	Msg_TaskId,
	Wmbus_TaskId,
	Dbg_TaskId,
	MAX_TASKID
}MGT_TaskIDTypeDef;

typedef struct
{
	uint32_t sleepTimestamp;
	uint32_t sleepPeriod;
}MGT_TaskInfoTypeDef;

#define MGT_CFG_PULSE_CNTR_PRIORITY 	1
#define MGT_CFG_EXTI_PRIORITY 			2
#define MGT_CFG_EEPROM_PRIORITY 		2
#define MGT_CFG_NBIOT_PRIORITY	 		2
#define MGT_CFG_WMBUS_PRIORITY			2
#define MGT_CFG_NFC_PRIORITY 			2
#define MGT_CFG_RTC_PRIORITY 			1
#define MGT_CFG_SYSTIC_PRIORITY 		0

extern MGT_TaskInfoTypeDef pMGT_TaskInfo[MAX_TASKID];

#define MGT_IsAwake(x)	LPTIM2_IsAwake(x)
#define MGT_Sleep(x, y)	LPTIM2_Sleep(x, y)
#define MGT_GetTick		LPTIM2_GetTick
void MGT_Init(void);
void MGT_Task(void);

#endif /* INC_MGT_H_ */
