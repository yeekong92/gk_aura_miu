///*
// * diagnostic.h
// *
// *  Created on: 27 Mar 2021
// *      Author: muhammad.ahmad@georgekent.net
// */
//
//#ifndef DIAG_H_
//#define DIAG_H_
//
//#include "main.h"
//#include "sensor.h"
//
//#define DIAG_CFG_BUFFER_SIZE				(0x4000- (4+ 4))/*SRAM2, 16K*/
//#define DIAG_CFG_MAXIMUM_ENTRY_SIZE			(7+ 256) /*e.g. TASK_INFO_DiagEntry*/
//#define DIAG_CFG_VALIDATION_ENTRY_COUNT		10/*expected consecutive count needed to validate the entries from unknown point in buffer*/
//#define DIAG_CFG_BUFFER_LOW_THRESHOLD		(DIAG_CFG_MAXIMUM_ENTRY_SIZE* 2)
//
//typedef enum
//{
//	No_Error_DiagErr= 0,
//	FAILED_TO_VALIDATE_BUFFER_DiagErr= 1,
//	UNEXPECTED_EMPTY_BYTES_DiagErr= 2,
//}DIAG_DiagErr_t;
//
///*DIAG Message packet format
// * 1) 4 byte time()
// * 2) 1 byte DiagMsg_t
// * 3) Message, format depends on DiagMsg_t (see below)
// * */
//
//typedef enum
//{
//	UNDEFINED_DiagEntry= 0,
//
//	/*Description: The software application flow information.
//	 *Format: SOFTWARE_FLOW_DiagEntry(1B)|time(4B)|SYS_TaskId_t(1B)|TaskFlowCode(2B) */
//	TASK_FLOW_DiagEntry,
//
//	/*Description: Error reported by any task/subtask.
//	 *Format: SOFTWARE_ERROR_DiagEntry(1B)|time(4B)|SYS_TaskId_t(1B)|TaskErrorCode(2B) */
//	TASK_ERROR_DiagEntry,
//
//	/*Description: Generic software application status/info to be reported.
//	 *Format: SOFTWARE_INFO_DiagEntry(1B)|time(4B)|SYS_TaskId_t(1B)|InfoMsgLen(1B)|InfoMsg(char[InfoMsgLen])*/
//	TASK_INFO_DiagEntry,
//
//	/*Description: Data send out to LPUART TX.
//	 *Format: MCU_LPUART_TX_DiagEntry(1B)|time(4B)|SYS_TaskId_t(1B)|DataLen(1B)|Data(byte[DataLen])*/
//	MCU_LPUART_TX_DiagEntry,
//
//	/*Description: Data received  from LPUART RX.
//	 *Format: MCU_LPUART_RX_DiagEntry(1B)|time(4B)|SYS_TaskId_t(1B)|DataLen(1B)|Data(byte[DataLen])*/
//	MCU_LPUART_RX_DiagEntry,
//
//	/*Description: Average current recorded, periodic or when value changed.
//	 *Format: BOARD_CURRENT_DiagEntry(1B)|time(4B)|Current_100uA(4B)*/
//	BOARD_CURRENT_DiagEntry,
//
//	/*Description: Software activity on mcu input/output pins(i.e. turn on power, input pin changed etc).
//	 *Format: MCU_IOPIN_STATUS_DiagEntry(1B)|time(4B)|SYS_TaskId_t(1B)|Port(1B)|Pin(1B)|PinValue(1B)*/
//	MCU_IOPIN_STATUS_DiagEntry,
//
//	/*Description: Mcu interrupt request activity.
//	 *Format: MCU_IRQ_DiagEntry(1B)|time(4B)|SYS_TaskId_t(1B)|IRQn_Type(1B)|flag(1B)*/
//	MCU_IRQ_DiagEntry,
//
//	/*Description: Sensors value recorded, periodic or when value changed.
//	 *Format: SENSORS_STATUS_DiagEntry(1B)|time(4B)|SENSOR_t(1B)|values(4B)*/
//	SENSORS_STATUS_DiagEntry,
//
//	MAX_DiagEntry,
//}DIAG_DiagEntry_t;
//
//uint16_t DIAG_GetHead(void);
//uint16_t DIAG_GetTail(void);
//uint16_t DIAG_GetEntryCount(void);
//uint16_t DIAG_GetByteCount(void);
//uint16_t DIAG_GetIndicesDifference(void);
//void DIAG_ClearReadOffset(void);
//void DIAG_Read(uint8_t *_outBuf, uint16_t _outBufLen, uint16_t *_bytesRead, uint16_t *_entryRead);
//void __DIAG_FLOW(SYS_TaskId_t _taskId, uint16_t _flowCode);
//void __DIAG_ERROR(SYS_TaskId_t _taskId, uint16_t _errorCode);
//void DIAG_Init(void);
//void DIAG_Task(void);
//uint8_t DIAG_TaskState(void);
//
//#endif /* DIAG_H_ */
