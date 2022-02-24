/*
 * nbiotgkcoap.h
 *
 *  Created on: 14 Feb 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#ifndef NBIOT_GKCOAP_H_
#define NBIOT_GKCOAP_H_

#include "main.h"
#include "bc66link.h"

#define GKCOAP_CFG_BUFFER_SIZE		(128*4)
#define GKCOAP_CFG_LOG_COUNT_MAX	31
#define GKCOAP_CFG_LOG_BUFFER_SIZE	(GKCOAP_CFG_LOG_COUNT_MAX* sizeof(DEVICELOG_Log_t))
#define GKCOPA_CFG_MSG_BUFFER_SIZE	(/*flash msg header*/8+ /*fota packet*/128)
#define GKCOPA_CFG_REPORT_INTERVAL	(config.nbiot.gkcoap.reportInterval_ms)

typedef struct
{
	BC66LINK_Coap_t coapType;
	uint32_t messageId;
	uint32_t objectId;
	uint32_t instanceId;
	uint8_t resourceIndex;
	uint8_t resourceCount;
	uint32_t valueType;
	uint32_t len;
	uint32_t value;
	uint32_t index;
	uint8_t flag;
}GKCOAP_COAP_Request_t;

typedef enum
{
	START_TIME_ReportTrigger,
	LOG_COUNT_ReportTrigger,
	MAX_ReportTrigger,
} GKCOAP_ReportTrigger_t;

typedef enum
{
	GKCOAP_REG_STATE_IDLE,
	GKCOAP_REG_STATE_SEND_PACKET,
	GKCOAP_REG_STATE_CHECK_SEND_PACKET,
	GKCOAP_REG_STATE_SET_BACKOFF,
	GKCOAP_REG_STATE_BACKOFF,
	GKCOAP_REG_STATE_FAILED,
	GKCOAP_REG_STATE_COMPLETE,
	GKCOAP_REG_STATE_MAX
} GKCOAP_REG_STATE_t;

typedef enum
{
	GKCOAP_REPORT_STATE_IDLE,
	GKCOAP_REPORT_CHECK_LOG,
	GKCOAP_REPORT_FETCH_LOG,
	GKCOAP_REPORT_STATE_SEND_PACKET,
	GKCOAP_REPORT_STATE_CHECK_SEND_PACKET,
	GKCOAP_REPORT_STATE_SET_BACKOFF,
	GKCOAP_REPORT_STATE_BACKOFF,
	GKCOAP_REPORT_STATE_FAILED,
	GKCOAP_REPORT_STATE_COMPLETE,
	GKCOAP_REPORT_STATE_MAX
} GKCOAP_REPORT_STATE_t;

typedef enum
{
	Idle_FotaState,
	Get_Version_FotaState,
	Check_Version_FotaState,
	Get_Total_FotaState,
	Flash_Init_FotaState,
	Flash_Init_Check_FotaState,
	Get_Packet_FotaState,
	Process_Packet_FotaState,
	Flash_Write_FotaState,
	Flash_Write_Check_FotaState,
	Switch_Bank_FotaState,
	Switch_Bank_Check_FotaState,
	Backoff_FotaState,
	Failed_FotaState,
	Complete_FotaState,
	Max_FotaState
} GKCOAP_FotaState_t;

typedef struct
{
	uint8_t hours;
	uint8_t minutes;
	uint8_t seconds;
	uint8_t date;
	uint8_t month;
	uint8_t year;
	uint8_t meterPulse[4];
	uint8_t statusCode;
	uint8_t temperature;
	uint8_t adcVoltage[4];
}GKCOAP_Log_t;

typedef struct
{
	bool enabled;
	uint16_t localPort;
	uint8_t activeServer;/*1 for server1, 2 for server2*/
	char server1IP[150];/*max 150 bytes*/
	uint16_t server1Port;
	char server2IP[150];/*max 150 bytes*/
	uint16_t server2Port;
	char serverURI[35+ 1];
	BC66LINK_COAP_Encryption_Mode_t mode;
	uint8_t pskId[150];/*max 150 bytes*/
	uint8_t psk[256];/*max 256 bytes, must be even and hex string*/
	uint32_t retryBackoffMinMs;
	uint32_t retryBackoffMaxMs;
	uint8_t retryMax;
	uint8_t packetType;
	uint32_t reportStartTime;
	uint32_t reportInterval_ms;
	GKCOAP_ReportTrigger_t reportTriggerType;
	uint32_t reportTriggerLogCount;

	uint8_t reserve[32];/*to add more param reduce this, thus no need to do backward compatible thing. remember to set the default value after config*/
}GKCOAP_t;

void GKCOAP_Link_HardReset(void);
void GKCOAP_Register_Request(void);
bool GKCOAP_Register_Completed(void);
void GKCOAP_Report_Request(void);
void GKCOAP_Fota_Request(void);
void GKCOAP_Init(GKCOAP_t *_config);
void GKCOAP_Task(void);
uint8_t GKCOAP_TaskState(void);

#endif /* NBIOT_GKCOAP_H_ */
