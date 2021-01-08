/*
 * nbiot.h
 *
 *  Created on: 14 May 2018
 *      Author: muhammad.ahmad@georgekent.net
 */

#ifndef NBIOT_H_
#define NBIOT_H_

#include <stdint.h>
#include <stdbool.h>
#include "nbiot_app.h"

#define CFG_NBIOT_DFT_BAUDRATE	115200

#define NBIOT_UPKI_HEADER_SIZE				(/*upkiStatus*/1+ UPKI_APPCONFIG_IV_SIZE+ UPKI_APPCONFIG_TAG_SIZE)
#define NBIOT_MGT_UPLINK_PAYLOAD_BUF_SIZE	(NBIOT_UPKI_HEADER_SIZE+ NBIOT_APP_UPLINK_PAYLOAD_BUF_SIZE)
#define NBIOT_MGT_DOWNLINK_PAYLOAD_BUF_SIZE	(NBIOT_UPKI_HEADER_SIZE+ NBIOT_APP_DOWNLINK_PAYLOAD_BUF_SIZE)

#if NBIOT_MGT_UPLINK_PAYLOAD_BUF_SIZE > NBIOT_MGT_DOWNLINK_PAYLOAD_BUF_SIZE
	#define NBIOT_MGT_PAYLOAD_BUF_SIZE	NBIOT_MGT_UPLINK_PAYLOAD_BUF_SIZE
#else
	#define NBIOT_MGT_PAYLOAD_BUF_SIZE	NBIOT_MGT_DOWNLINK_PAYLOAD_BUF_SIZE
#endif

//#define MAX_NBIOT_RESPONSE_LEN 512
#define CONFIG_NBIOT_URI_LEN		35 /*redefine here cos error when include #include "configuration.h" and im in hurry*/
#define NBIOT_HEADER_SIZE			(22+ CONFIG_NBIOT_URI_LEN+ 13)// AT+USELCP=1;+UCOAP=1,"<URI>";+UCOAPC=4,"
#define NBIOT_HEADER_IMEI_SIZE		(30)/*15*2 digits IMEI*/ /*x2 cos hex string*/
#define NBIOT_HEADER_PKT_TYPE_SIZE	(2)/*1*2 1b packet type*/
#define NBIOT_HEADER_ENC_CTR_SIZE	(8)/*4*2 4b CTR counter(optional depends on packet type)*/
#define NBIOT_HEADER_ENC_CRC_SIZE	(4)/*2*2 2b CRC to be included before encryption for checking valid packet(optional depends on packet type)*/
#define NBIOT_FOOTER_SIZE			(2+ 4+ 6) //1byte counter + 2byte crc)*2/*in hexstring*/ +  ",0\r\n\0
#if ENABLE_NBIOT_UPKI == 1
	#define NBIOT_PAYLOAD_SIZE		NBIOT_MGT_PAYLOAD_BUF_SIZE
#else
	#define NBIOT_PAYLOAD_SIZE		NBIOT_APP_PAYLOAD_BUF_SIZE
#endif
#define NBIOT_BUF_SIZE 				(NBIOT_HEADER_SIZE+ NBIOT_HEADER_IMEI_SIZE+ NBIOT_HEADER_PKT_TYPE_SIZE+ NBIOT_HEADER_ENC_CTR_SIZE+ NBIOT_HEADER_ENC_CRC_SIZE+ ((NBIOT_PAYLOAD_SIZE)* 2)+ NBIOT_FOOTER_SIZE)
#define NBIOT_MAX_TRX_QUEUE 		1

typedef enum
{
	_Coap= 0,
	_Cdp,
} NBIOT_ExchangeType;

typedef enum
{
	_Trx_Rssi,
	_Trx_Nuestats,
	_Trx_Shutdown,
	_Trx_Coap,
	_Trx_Cdp,
} NBIOT_TrxExchangeType;

typedef enum
{
	_Coap_Get= 0,
	_Coap_Post,
	_Coap_Delete,
	_Coap_Push,
} NBIOT_CoapExchangeType;

typedef struct
{
	int16_t signalPower;
	int16_t totalPower;
	int16_t txPower;
	uint32_t cellID;
	uint8_t ecl;
	int16_t snr;
	uint32_t earfcn;
	uint16_t pci;
	int16_t rsrq;
	uint8_t rejectType;
	uint8_t rejectCause;
}NBIOT_TrxNuestatsTypeDef;

typedef struct
{
	NBIOT_TrxExchangeType exchangeType;
	NBIOT_CoapExchangeType coapExchangeType;
	char *coapURI;
	uint8_t *txBuffer;
	uint16_t txLen;
	uint8_t *rxBuffer;
	uint16_t rxLen;
	bool transactionInProgress;
	bool transactionCompleted;
	bool txSent;
	bool rxReceived;
	uint16_t 	timeout;
	void (*TransactionCompletedCb)(void);
}NBIOT_TransactionTypeDef;

typedef enum
{
  _RESET_STATE = 100,
  _CONTROL_CONFIG_STATE,
  _NETWORK_SERVICE_CONFIG_STATE,
  _DISABLE_NBIOT,
  _WAIT_FOR_ENABLE_STATE,
  _WAIT_FOR_REQUEST_STATE,
  _PROCESS_REQUEST_STATE,
  _UTEST_STATE,
  _NBIOT_MAJOR_STATE_MAX
} NBIOT_MAJOR_STATE;

typedef enum
{
	_Network_Not_Registered= 0,
	_Network_Registered_Home= 1,
	_Network_Trying_To_Register= 2,
	_Network_Registration_Denied= 3,
	_Network_Registration_Unknown= 4,
	_Network_Registered_Roaming= 5
}NBIOT_NetworkRegType;

typedef struct
{
	bool enable;
	uint16_t state;

	struct
	{
		bool ufotas01Received;//temp
		bool isWaitingForUfotas01;
		uint16_t cgpaddrCnt;//temp
		uint16_t cgpaddrRetried;//temp
		bool cmeErrorReceived;
		uint16_t cmeErrorType;
		bool inPowerSavingMode;
		bool cpsmsIsEnabled;
		uint8_t cpsmsTauValue;
		uint8_t cpsmsActiveTimeValue;
		uint8_t rssi;
		bool rssiQueryReceived;
		uint16_t csqAttemptCount;
		uint8_t ceregAttemptCount;
		bool isAttached;

		struct
		{
			uint8_t actType;
			uint32_t requested;
			uint32_t provided;
			uint32_t pagingTime;
		}eDrx;

		struct
		{
			NBIOT_NetworkRegType regStatus;
			uint16_t trackingAreaCode;
			uint32_t cellId;
			uint8_t accessTechnology;
			uint8_t rejectType;
			uint8_t rejectCause;
			uint8_t activeTime_raw;
			uint8_t periodicTau_raw;
			uint32_t activeTime;
			uint32_t periodicTau;
		}cereg;

		struct
		{
			int16_t signalPower;
			int16_t totalPower;
			int16_t txPower;
			uint32_t txTime;
			uint32_t rxTime;
			uint32_t cellID;
			uint8_t ecl;
			int16_t snr;
			uint16_t earfcn;
			uint16_t pci;
			int16_t rsrq;
		}radio;

		struct
		{
			uint16_t rlcUlBler;
			uint16_t rlcDlBler;
			uint16_t macUlBler;
			uint16_t macDlBler;
			uint32_t totalTxBytes;
			uint32_t totalRxBytes;
			uint32_t totalTxBlocks;
			uint32_t totalRxBlocks;
			uint32_t totalRtxBlocks;
			uint32_t totalAckNackRx;
		}bler;

		struct
		{
			uint16_t rlcUl;
			uint16_t rlcDl;
			uint16_t macUl;
			uint16_t macDl;
		}thp;

		struct
		{
			uint8_t autoconnect;
			uint8_t cr03540338Scrambling;
			uint8_t cr0859CiAvoid;
			uint8_t combineAttach;
			uint8_t cellReselection;
			uint8_t enableBip;
			uint8_t NASSimPowerSavingEnable;
			uint8_t rlfUpdate;
		}nconfig;

		struct
		{
			uint32_t par1;
			uint32_t par2;
			uint32_t par3;
			float 	 min;
			float 	 avg;
			float 	 max;
		}utest;

	}status;

	struct
	{
		bool isSent;
		bool isReceived;
		//char data[MAX_NBIOT_RESPONSE_LEN];
	}data;

//#ifdef QUECTEL_BC66_TEST
	uint8_t BC66Info[32];/*12+ 1 null, add some buffer just in case*/
//#else
//	uint8_t SARAFwVersion[13+ 7];/*12+ 1 null, add some buffer just in case*/
//#endif
	char* coapIP;
	char* coapPort;
}NBIOT_TypeDef;

extern NBIOT_TypeDef nbiot;

uint8_t NBIOT_QueueDepth(void);
ErrorStatus NBIOT_Enqueue(NBIOT_TransactionTypeDef *_trx);
NBIOT_TransactionTypeDef *NBIOT_Dequeue(void);
void NBIOT_Init(void);
void NBIOT_Enable(bool _enable);
bool NBIOT_IsEnable(void);
bool NBIOT_NetworkIsAvailable(void);
bool NBIOT_NetworkIsRegistered(void);
bool NBIOT_TransmissionIsReady(void);
bool NBIOT_IsInBackOff(void);
void NBIOT_LowLevelTask(void);
void NBIOT_Task(void);
uint8_t NBIOT_SyncRssi(void);
uint8_t NBIOT_GetRssi(void);
void NBIOT_TurnOff(void);
void NBIOT_TurnOn(void);
void NBIOT_HardReset(void);
void NBIOT_NonSignallingMode(bool _enter, uint8_t _mode, uint32_t _par1, uint32_t _par2, uint32_t _par3);
uint8_t NBIOT_GetTaskState(void);
void NBIOT_SaveSaraN2Context(void);

#endif /* NBIOT_H_ */
