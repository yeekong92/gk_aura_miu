/*
 * bc66.h
 *
 *  Created on: 30 Mar 2020
 *      Author: muhammad.ahmad@georgekent.net
 */

#ifndef NBIOT_BC66_H_
#define NBIOT_BC66_H_

#include "main.h"
#include "nbiot_app.h"

#define CFG_BC66_LINK_DFT_BAUDRATE	9600

#if ENABLE_NBIOT_UPKI == 1
	#define NBIOT_DOWNLINK_PAYLOAD_SIZE		NBIOT_MGT_DOWNLINK_PAYLOAD_BUF_SIZE
#else
	#define NBIOT_DOWNLINK_PAYLOAD_SIZE		NBIOT_APP_DOWNLINK_PAYLOAD_BUF_SIZE
#endif

#define CFG_BC66_PHY_MAX_REPLY_MSG_LEN		32/*maximum reply pattern: can make do with about 30, and truncate the access*/
#define CFG_BC66_PHY_MAX_REPLY_MSG_ARRAY	6
#define CFG_BC66_PHY_MAX_URC_MSG_LEN		(13+ ((1+ NBIOT_DOWNLINK_PAYLOAD_SIZE+ 1+ 2)* 2)+ 6)	//+UCOAPCD: 2,"<status-downlink data(in hex string)-counter-crc1crc2>",0\r\n\0
#define CFG_BC66_PHY_MAX_URC_MSG_ARRAY 		2

typedef enum
{
  BC66_PHY_ERROR = 0,
  BC66_PHY_SUCCESS = 1,
  BC66_PHY_BUSY = 2
} BC66_PHY_Status;

typedef enum
{
  BC66_PHY_POWER_DISABLED = 0,
  BC66_PHY_POWER_SLEEP = 1,
  BC66_PHY_POWER_ACTIVE = 2
} BC66_PHY_Power;

typedef enum
{
	BC66_PHY_STATE_IDLE= 0,
	BC66_PHY_STATE_PREPARING,
	BC66_PHY_STATE_TRANSMITTING,
	BC66_PHY_STATE_RECEIVING
} BC66_PHY_Job_States;

typedef enum
{
	BC66_PHY_STATUS_SUCCESS = 0,
	BC66_PHY_STATUS_BUSY,
	BC66_PHY_STATUS_TX_TIMEOUT,
	BC66_PHY_STATUS_RESPONSE_TIMEOUT,
	BC66_PHY_STATUS_RESPONSE_ERROR
}BC66_PHY_Job_Status;

typedef struct
{
	BC66_PHY_Job_Status status;
	BC66_PHY_Job_States state;
	char *txString;
	uint8_t expectedRxCnt;
	const char **expectedRx;
	uint16_t timeout;
	uint8_t noOfRetry;
	char *rxBuffer;
}BC66_PHY_Job_TypeDef;

void BC66_PHY_Init(void);
void BC66_PHY_InitBaudrate(uint32_t _baudrate);
void BC66_PHY_SetRxTxPinOD(bool _rxPin, bool _txPin);
void BC66_PHY_PowerState(BC66_PHY_Power _state);
void BC66_PHY_PowerSignalPin(uint8_t _state);
void BC66_PHY_ResetPin(uint8_t _state);
void BC66_PHY_PSMPin(uint8_t _state);
void BC66_PHY_PowerUp(void);
void BC66_PHY_Power_EnterPSM(void);
void BC66_PHY_Power_ExitPSM(void);
void BC66_PHY_Reset(void);
void BC66_PHY_ExitPSM(void);
ErrorStatus BC66_PHY_Tx(__IO char* _string);
bool BC66_PHY_IsTxInProgress(void);
ErrorStatus BC66_PHY_PrepareRx(void);
uint8_t BC66_PHY_NoOfMsgInQueue(void);
char* BC66_PHY_MsgDequeue(void);
uint8_t BC66_PHY_ReplyMsg_Depth(void);
char* BC66_PHY_ReplyMsg_Dequeue(void);
char* BC66_PHY_ReplyMsg_Peek(void);
uint8_t BC66_PHY_URCMsg_Depth(void);
char* BC66_PHY_URCMsg_Dequeue(void);
char* BC66_PHY_URCMsg_Peek(void);
void BC66_PHY_Job(void);
void BC66_PHY_TxRxJob(__IO char *_txString, uint8_t _expectedRxCnt,  const char **_expectedRx, uint16_t _timeout, uint8_t _noOfRetry);
void BC66_PHY_TxRxJob2(__IO char *_txString, uint8_t _expectedRxCnt,  const char **_expectedRx, uint16_t _timeout, uint8_t _noOfRetry, char* _rxBuffer);
void BC66_PHY_ResetJob(void);
bool BC66_PHY_IsIdle(void);
BC66_PHY_Job_Status BC66_PHY_GetJobStatus(void);
bool BC66_PHY_KeepAwake(void);

#endif /* NBIOT_BC66_PHY_H_ */
