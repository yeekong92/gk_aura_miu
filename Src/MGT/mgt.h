/*
 * mgt.h
 *
 *  Created on: 18 Dec 2020
 *      Author: muhammad.ahmad@georgekent.net
 */

#ifndef INC_MGT_H_
#define INC_MGT_H_

#include "main.h"
#include "mgtclock.h"
#include "mgtpower.h"

typedef enum
{
	NoTask_TaskId= 0,
	M95M01_TaskId,
	BC66_Phy_TaskId,
	BC66_Link_TaskId,
	Pulse_Cntr_TaskId,
	Exti_TaskId,
	Meter_Log_TaskId,
	Nbiot_TaskId,
	Nbiot_GKCOAP_TaskId,/*this is actually a subtask*/
	Nbiot_GKCOAP_Report_TaskId,/*this is actually a subtask of a subtask*/
	Nbiot_GKCOAPPKT_TaskId,/*this is actually a subtask*/
	Nfc_TaskId,
	Rtc_TaskId,
	Msg_TaskId,
	Wmbus_TaskId,
	Dbg_TaskId,
	Sensor_TaskId,
	FlowSensor_TaskId,
	McuAdc_TaskId,
	Diag_TaskId,
	Alarm_TaskId,
	MAX_TaskId
}MGT_TaskId_t;

typedef enum
{
	/*make sure the state can be OR-ed to indicate higher priority state to not sleep*/
	TaskStateSleep= 0b0,
	TaskStateBackgroundRun= 0b1,/*in this state we need to enable Vrefint during stop mode(disable ULP), so we can keep our Power Voltage Monitoring(PVD).*/
	TaskStateRun= 0b11,
}MGT_TaskState_t;

typedef struct
{
	uint64_t sleepTimestamp;
	uint32_t sleepPeriod;
}MGT_TaskInfo_t;

#define MGT_CFG_LPTIM2_PRIORITY		 		1
#define MGT_CFG_PULSE_CNTR_PRIORITY 		0
#define MGT_CFG_EXTI_PRIORITY 				2
#define MGT_CFG_SENSOR_PRIORITY 			2
#define MGT_CFG_SENSOR_DMA_PRIORITY 		3/*ADC DMA priority must be lower than ADC itself*/
#define MGT_CFG_EEPROM_PRIORITY 			2
#define MGT_CFG_NBIOT_PRIORITY	 			2
#define MGT_CFG_WMBUS_PRIORITY				2
#define MGT_CFG_NFC_PRIORITY 				2
#define MGT_CFG_RTCALARM_PRIORITY			1
#define MGT_CFG_RTCWKUP_PRIORITY			1
#define MGT_CFG_SYSTIC_PRIORITY 			1

#define MGT_CFG_EXTRA_AWAKE_CYCLE 			4/*This is important to be adjusted depending on task case statement after wakeup.
 	 	 	 	 	 	 	 	 	 	 	 For example, task bc66link(delay between csq) failed to proceed to next case because mcu immediately fell asleep after woke up.
 	 	 	 	 	 	 	 	 	 	 	 The task need at least 4 cycle to evaluate next case.*/

extern MGT_TaskInfo_t pMGT_TaskInfo[MAX_TaskId];

void MGT_PreInit(void);
void MGT_Init(void);
void MGT_Task(void);
uint32_t MGT_GetTick(void);
bool MGT_IsAwake(MGT_TaskId_t _taskId);
void MGT_Sleep(MGT_TaskId_t _taskId, uint32_t _periodMs);
bool MGT_IsTimeout(MGT_TaskId_t _taskId);
void MGT_SetTimeout(MGT_TaskId_t _taskId, uint32_t _periodMs);
void MGT_Delay(uint32_t _periodMs);
void MGT_EnablePortClock(GPIO_TypeDef *_gpioPort);
const char* MGT_GetTaskIdName(MGT_TaskId_t _taskId);
void MGT_RequestReboot(bool _whatever);
void MGT_RequestSwitchBank(void);
void MGT_FailureHandler(void);

#endif /* INC_MGT_H_ */
