/*
 * nbiot_app.h
 *
 *  Created on: 5 Aug 2018
 *      Author: muhammad.ahmad@georgekent.net
 */

#ifndef NBIOT_NBIOT_APP_H_
#define NBIOT_NBIOT_APP_H_

#include <string.h>
#include <stdlib.h>
#include <stdbool.h>
#include "main.h"

#if ENABLE_NBIOT_UPKI == 1
	#define NBIOT_APP_UPKI_MAX_DATA_SIZE			(512- (/*upki header*/1+ /*iv*/16+ 12/*tag*/))
	#define NBIOT_APP_UPKI_MAX_LOGS					(1+ (/*max upki lib buff*/NBIOT_APP_UPKI_MAX_DATA_SIZE- (/*rssi*/1+ /*1st log(full)*/16+ /*hasMore*/1+ /*hasMore2*/1+ /*radio log*/40+ /*diag info*/20+ /*padding?*/1))/ /*subsequent log size*/10)
#if NBIOT_APP_UPKI_MAX_LOGS > 31
	#define NBIOT_APP_MAX_LOGS						31
#else
	#define NBIOT_APP_MAX_LOGS						NBIOT_APP_UPKI_MAX_LOGS
#endif
	#define NBIOT_APP_FOTA_PACKET_COUNT				(NBIOT_APP_UPKI_MAX_DATA_SIZE/ 128)//1/*expecting to do only 128(1* 128)  FOTA at a time, not enough RAM for PKI*/
#else
	#define NBIOT_APP_MAX_LOGS						31
	#define NBIOT_APP_FOTA_PACKET_COUNT				4/*expecting to do 512(4* 128) FOTA at a time*/
#endif

#define NBIOT_APP_FOTA_RESPONSE_SIZE			(128* (NBIOT_APP_FOTA_PACKET_COUNT))
#define NBIOT_APP_REPORT_REGISTER_RESPONSE_SIZE	(/*time*/6+ /*no of command*/1+ /*maximum tlv message payload*/256)

#define NBIOT_APP_UPLINK_PAYLOAD_BUF_SIZE	   	(/*rssi*/1+ /*1st log(full)*/16+ /*hasMore*/1+ /*10B x subsequent logs*/(10* (NBIOT_APP_MAX_LOGS- 1))+ /*hasMore2*/1+ /*radio log*/40+ /*diag info*/20+ /*padding?*/1)
#if NBIOT_APP_FOTA_RESPONSE_SIZE > NBIOT_APP_REPORT_REGISTER_RESPONSE_SIZE
	#define NBIOT_APP_DOWNLINK_PAYLOAD_BUF_SIZE 	NBIOT_APP_FOTA_RESPONSE_SIZE
#else
	#define NBIOT_APP_DOWNLINK_PAYLOAD_BUF_SIZE 	NBIOT_APP_REPORT_REGISTER_RESPONSE_SIZE
#endif

#if NBIOT_APP_UPLINK_PAYLOAD_BUF_SIZE > NBIOT_APP_DOWNLINK_PAYLOAD_BUF_SIZE
	#define NBIOT_APP_PAYLOAD_BUF_SIZE	NBIOT_APP_UPLINK_PAYLOAD_BUF_SIZE
#else
	#define NBIOT_APP_PAYLOAD_BUF_SIZE	NBIOT_APP_DOWNLINK_PAYLOAD_BUF_SIZE
#endif

#define NBIOT_APP_LOG_BUF_SIZE 					(NBIOT_APP_MAX_LOGS* 16)//sizeof(METER_LOG_LogTypeDef))
#define NBIOT_APP_MSG_BUF_SIZE 					((/*flash msg header*/8+ /*fota packet*/128)* NBIOT_APP_FOTA_PACKET_COUNT/*queue all at the same time*/)/*this is specifically for fota, for tlv message downlink, we use nbiot_packet buffer*/

#define NBIOT_APP_MAX_TRX_RETRY					3
#define NBIOT_APP_MAX_EEPROM_TRX_RETRY			3


#if ENABLE_ACCELERATED_TEST == 1
	#define NBIOT_APP_MIN_RETRY_DELAY				1/*min seconds before retry*/
	#define NBIOT_APP_MAX_RETRY_DELAY				2/*max seconds before retry*/
#else
	#ifndef SOFTESTRADIO
		#define NBIOT_APP_MIN_RETRY_DELAY				(config.nbiot.minRetryDelay)/*min seconds before retry*/
		#define NBIOT_APP_MAX_RETRY_DELAY				(config.nbiot.maxRetryDelay)/*max seconds before retry*/
	#else
		#define NBIOT_APP_MIN_RETRY_DELAY				5/*min seconds before retry*/
		#define NBIOT_APP_MAX_RETRY_DELAY				10/*max seconds before retry*/
	#endif
#endif

typedef enum
{
	NBIOT_APP_IDLE,
	NBIOT_APP_KEYEXCHANGE,
	NBIOT_APP_REGISTER,
	NBIOT_APP_REPORTING,
	NBIOT_APP_FOTA,
	NBIOT_APP_MSGREPLY,
	NBIOT_APP_SHUTDOWN,
	NBIOT_APP_DEAD,
}NBIOT_APP_Type_TypeDef;

typedef enum
{
	NBIOT_APP_KEYEXCHANGE_STATE_PREPARING ,
	NBIOT_APP_KEYEXCHANGE_STATE_TRANSMIT,
	NBIOT_APP_KEYEXCHANGE_STATE_VALIDATE,

	NBIOT_APP_REGISTER_STATE_TRANSMIT,
	NBIOT_APP_REGISTER_STATE_VALIDATE,
	NBIOT_APP_REGISTER_STATE_WAIT,

	NBIOT_APP_REPORTING_STATE_PREPARING_1,
	NBIOT_APP_REPORTING_STATE_PREPARING_2,
	NBIOT_APP_REPORTING_STATE_TRANSMIT,
	NBIOT_APP_REPORTING_STATE_VALIDATE,
	NBIOT_APP_REPORTING_STATE_WAIT,

	NBIOT_APP_MSGREPLY_STATE_TRANSMIT,
	NBIOT_APP_MSGREPLY_STATE_VALIDATE,
	NBIOT_APP_MSGREPLY_STATE_WAIT,

	NBIOT_APP_FOTA_STATE_GET_VERSION,
	NBIOT_APP_FOTA_STATE_GET_TOTAL,
	NBIOT_APP_FOTA_STATE_GET_PACKET,
	NBIOT_APP_FOTA_STATE_WAIT,
	NBIOT_APP_FOTA_STATE_SOFT_RESET,
}NBIOT_APP_States_TypeDef;

void NBIOT_APP_Init(void);
void NBIOT_APP_Task(void);
uint8_t NBIOT_APP_GetTaskState(void);
void NBIOT_APP_SaveContext(void);
void NBIOT_App_RequestRegister(void);
void NBIOT_App_RequestFOTACheck(void);
void NBIOT_APP_ForceSend(bool _set);
bool NBIOT_APP_InWaitState(void);
bool NBIOT_APP_IsDead(void);

#endif /* NBIOT_NBIOT_APP_H_ */
