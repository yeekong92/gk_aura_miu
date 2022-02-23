/*
 * diagnostic.h
 *
 *  Created on: 27 Mar 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#ifndef DIAG_H_
#define DIAG_H_

#include "main.h"
#include "sensor.h"

#define DIAG_CFG_VERSION					0x01
#define DIAG_CFG_ENTRY_SIZE					(10)
#define DIAG_CFG_MAX_ENTRY					(1000)
#define DIAG_CFG_BUFFER_SIZE				(DIAG_CFG_ENTRY_SIZE* DIAG_CFG_MAX_ENTRY)/*SRAM2, 16K. We use one entry as overflow buffer*/

/*DIAG Message packet format
 * 1) 2 bit  packet type 0b00:No value 0b01:Has value 0b10:RFU 0b11:RFU
 * 2) 14 bit diag code <6bit: task id><8bit: code>
 * 3) 4 byte time()
 * 4) 4 bytes value (for packet type 0b01)
 * */

typedef enum
{
	START_NoTaskDCode= (0b00111111& NO_TASK_TaskId)<< 8,
	START_SysDCode= (0b00111111& SYS_TaskId)<< 8,
	START_M95M01DCode= (0b00111111& M95M01_TaskId)<< 8,
	START_BC66PhyDCode= (0b00111111& BC66_PHY_TaskId)<< 8,
	START_BC66LinkDCode= (0b00111111& BC66_LINK_TaskId)<< 8,
	START_PulserDCode= (0b00111111& PULSER_TaskId)<< 8,
	START_ExtiDCode= (0b00111111& EXTI_TaskId)<< 8,
	START_MeterLogDCode= (0b00111111& METER_Log_TaskId)<< 8,
	START_NbiotDCode= (0b00111111& NBIOT_TaskId)<< 8,
		CME_ERROR_NbiotDCode,
	START_NbiotGkCoapDCode= (0b00111111& NBIOT_GKCOAP_TaskId)<< 8,
	START_NbiotGkCoapReportDCode= (0b00111111& NBIOT_GKCOAP_REPORT_TaskId)<< 8,
	START_NbiotGkCoapPktDCode= (0b00111111& NBIOT_GKCOAP_PKT_TaskId)<< 8,
	START_NbiotLwm2mCode= (0b00111111& NBIOT_LWM2M_TaskId)<< 8,
	START_NFCDCode= (0b00111111& NFC_TaskId)<< 8,
	START_RTCDCode= (0b00111111& RTC_TaskId)<< 8,
	START_MSGDCode= (0b00111111& MSG_TaskId)<< 8,
	START_WMBUSDCode= (0b00111111& WMBUS_TaskId)<< 8,
	START_DbgDCode= (0b00111111& DBG_TaskId)<< 8,
	START_SensorDCode= (0b00111111& SENSOR_TaskId)<< 8,
		AVECURRENT_UA_DiagDCode,
	START_FlowSensorDCode= (0b00111111& FLOWSENSOR_TaskId)<< 8,
	START_McuAdcDCode= (0b00111111& MCUADC_TaskId)<< 8,
	START_DiagDCode= (0b00111111& DIAG_TaskId)<< 8,
		PERIODIC_TIMESTAMP_S_DiagDCode,
	START_AlarmDCode= (0b00111111& ALARM_TaskId)<< 8,
}DIAG_DCode_t;

//
//typedef enum
//{
//	START_NoTaskDCode= (0b00111111& NO_TASK_TaskId)<< 8,
//}DIAG_NoTaskDCode_t;
//
//typedef enum
//{
//	START_SysDCode= (0b00111111& SYS_TaskId)<< 8,
//}DIAG_SysDCode_t;
//
//typedef enum
//{
//	START_M95M01DCode= (0b00111111& M95M01_TaskId)<< 8,
//}DIAG_M95M01DCode_t;
//
//typedef enum
//{
//	START_BC66PhyDCode= (0b00111111& BC66_PHY_TaskId)<< 8,
//}DIAG_BC66PhyDCode_t;
//
//typedef enum
//{
//	START_BC66LinkDCode= (0b00111111& BC66_LINK_TaskId)<< 8,
//}DIAG_BC66LinkDCode_t;
//
//typedef enum
//{
//	START_PulserDCode= (0b00111111& PULSER_TaskId)<< 8,
//}DIAG_PulserDCode_t;
//
//typedef enum
//{
//	START_ExtiDCode= (0b00111111& EXTI_TaskId)<< 8,
//}DIAG_ExtiDCode_t;
//
//typedef enum
//{
//	START_MeterLogDCode= (0b00111111& METER_Log_TaskId)<< 8,
//}DIAG_MeterLogDCode_t;
//
//typedef enum
//{
//	START_NbiotDCode= (0b00111111& NBIOT_TaskId)<< 8,
//}DIAG_NbiotDCode_t;
//
//typedef enum
//{
//	START_NbiotGkCoapDCode= (0b00111111& NBIOT_GKCOAP_TaskId)<< 8,
//}DIAG_NbiotGkCoapDCode_t;
//
//typedef enum
//{
//	START_NbiotGkCoapReportDCode= (0b00111111& NBIOT_GKCOAP_REPORT_TaskId)<< 8,
//}DIAG_NbiotGkCoapReportDCode_t;
//
//typedef enum
//{
//	START_NbiotGkCoapPktDCode= (0b00111111& NBIOT_GKCOAP_PKT_TaskId)<< 8,
//}DIAG_NbiotGkCoapPktDCode_t;
//
//typedef enum
//{
//	START_NFCDCode= (0b00111111& NFC_TaskId)<< 8,
//}DIAG_NFCDCode_t;
//
//typedef enum
//{
//	START_RTCDCode= (0b00111111& RTC_TaskId)<< 8,
//}DIAG_RTCDCode_t;
//
//typedef enum
//{
//	START_MSGDCode= (0b00111111& MSG_TaskId)<< 8,
//}DIAG_MSGDCode_t;
//
//typedef enum
//{
//	START_WMBUSDCode= (0b00111111& WMBUS_TaskId)<< 8,
//}DIAG_WMBUSDCode_t;
//
//typedef enum
//{
//	START_DbgDCode= (0b00111111& DBG_TaskId)<< 8,
//}DIAG_DbgDCode_t;
//
//typedef enum
//{
//	START_SensorDCode= (0b00111111& SENSOR_TaskId)<< 8,
//}DIAG_SensorDCode_t;
//
//typedef enum
//{
//	START_FlowSensorDCode= (0b00111111& FLOWSENSOR_TaskId)<< 8,
//}DIAG_FlowSensorDCode_t;
//
//typedef enum
//{
//	START_McuAdcDCode= (0b00111111& MCUADC_TaskId)<< 8,
//}DIAG_McuAdcDCode_t;
//
//typedef enum
//{
//	START_DiagDCode= (0b00111111& DIAG_TaskId)<< 8,
//	PERIODIC_TIMESTAMP_S_DiagDCode,
//}DIAG_DiagDCode_t;
//
//typedef enum
//{
//	START_AlarmDCode= (0b00111111& ALARM_TaskId)<< 8,
//}DIAG_AlarmDCode_t;

typedef enum
{
	NONE_DiagTLVTag= 0,
	RESET_DiagTLVTag,
	GET_LOG_DiagTLVTag,
}SYS_DiagTLVTag_t;

/*TO EXPORT OUT TO CFG*/
typedef struct __attribute__((aligned(8)))/*compulsory alignment*/
{
	uint32_t checksum;/*compulsory checksum*/
	uint8_t version;

	uint32_t rteLogHeadIndex;
	uint32_t rteLogTailIndex;
	uint32_t rteLogReadIndex;

	uint16_t rteHardfaultRebootCount;
	uint16_t rteFailsafeRebootCount;
	uint16_t rtePVDRebootCount;
	uint16_t rteBORCount;
	uint16_t rteWatchdogRebootCount;
	uint16_t rteShutdownCount;
	uint16_t rteRebootCount;
	uint16_t rteVRefDippedCount;
	uint16_t rteNbModemSelfResetCount;

	uint8_t reserve[128];/*to add more param reduce this, thus no need to do backward compatible thing. remember to set the default value after config*/
}DIAG_t;

void DIAG_Code(uint16_t _dcode, float _value);
uint16_t DIAG_Get(uint8_t *_buffer, uint16_t _maxLen);
void DIAG_Reset(void);
void DIAG_TLVRequest(TLV_t *_tlv);
void DIAG_Init(DIAG_t *_config);
void DIAG_Task(void);
uint8_t DIAG_TaskState(void);

#endif /* DIAG_H_ */
