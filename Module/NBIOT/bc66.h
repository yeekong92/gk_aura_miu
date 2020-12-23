/*
 * bc66.h
 *
 *  Created on: 30 Mar 2020
 *      Author: muhammad.ahmad@georgekent.net
 */

#ifndef NBIOT_BC66_H_
#define NBIOT_BC66_H_

#include "stdbool.h"
#include "main.h"
#include "mgt.h"
#include "utili.h"
#include "nbiot_app.h"

#if ENABLE_NBIOT_UPKI == 1
	#define NBIOT_DOWNLINK_PAYLOAD_SIZE		NBIOT_MGT_DOWNLINK_PAYLOAD_BUF_SIZE
#else
	#define NBIOT_DOWNLINK_PAYLOAD_SIZE		NBIOT_APP_DOWNLINK_PAYLOAD_BUF_SIZE
#endif

#define BC66_MAX_REPLY_MSG_LEN		32/*maximum reply pattern: can make do with about 30, and truncate the access*/
#define BC66_MAX_REPLY_MSG_ARRAY	6
#define BC66_MAX_URC_MSG_LEN		(13+ ((1+ NBIOT_DOWNLINK_PAYLOAD_SIZE+ 1+ 2)* 2)+ 6)	//+UCOAPCD: 2,"<status-downlink data(in hex string)-counter-crc1crc2>",0\r\n\0
#define BC66_MAX_URC_MSG_ARRAY 		2

typedef enum
{
  BC66_ERROR = 0,
  BC66_SUCCESS = 1,
  BC66_BUSY = 2
} BC66Status;

typedef enum
{
	BC66_STATE_IDLE= 0,
	BC66_STATE_PREPARING,
	BC66_STATE_TRANSMITTING,
	BC66_STATE_RECEIVING
} BC66_Job_States;

typedef enum
{
	BC66_STATUS_SUCCESS = 0,
	BC66_STATUS_BUSY,
	BC66_STATUS_TX_TIMEOUT,
	BC66_STATUS_RESPONSE_TIMEOUT,
	BC66_STATUS_RESPONSE_ERROR
}BC66_Job_Status;

typedef struct
{
	BC66_Job_Status status;
	BC66_Job_States state;
	char *txString;
	uint8_t expectedRxCnt;
	const char **expectedRx;
	uint16_t timeout;
	uint8_t noOfRetry;
	char *rxBuffer;
}BC66_Job_TypeDef;

void BC66_Init(void);
void BC66_InitBaudrate(uint32_t _baudrate);
void BC66_SetRxTxPinOD(bool _set);
void BC66_PowerPin(uint8_t _state);
void BC66_ResetPin(uint8_t _state);
void BC66_PSMPin(uint8_t _state);
void BC66_PowerUp(void);
void BC66_Reset(void);
void BC66_ExitPSM(void);
ErrorStatus BC66_Tx(__IO char* _string);
bool BC66_IsTxInProgress(void);
void BC66_SetTimeout(uint16_t _seconds);
bool BC66_IsTimeout(void);
ErrorStatus BC66_PrepareRx(void);
uint8_t BC66_NoOfMsgInQueue(void);
char* BC66_MsgDequeue(void);
uint8_t BC66_ReplyMsg_Depth(void);
char* BC66_ReplyMsg_Dequeue(void);
char* BC66_ReplyMsg_Peek(void);
uint8_t BC66_URCMsg_Depth(void);
char* BC66_URCMsg_Dequeue(void);
char* BC66_URCMsg_Peek(void);
void BC66_Job(void);
void BC66_TxRxJob(__IO char *_txString, uint8_t _expectedRxCnt,  const char **_expectedRx, uint16_t _timeout, uint8_t _noOfRetry);
void BC66_TxRxJob2(__IO char *_txString, uint8_t _expectedRxCnt,  const char **_expectedRx, uint16_t _timeout, uint8_t _noOfRetry, char* _rxBuffer);
void BC66_ResetJob(void);
bool BC66_IsIdle(void);
BC66_Job_Status BC66_GetJobStatus(void);
uint8_t BC66_GetJobState(void);

#endif /* NBIOT_BC66_H_ */
