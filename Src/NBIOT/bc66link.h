/*
 * bc66_link.h
 *
 *  Created on: 5 Jan 2021
 *      Author: muhammad.ahmad@georgekenet.net
 */

#ifndef NBIOT_BC66LINK_H_
#define NBIOT_BC66LINK_H_

#include "main.h"

#define BC66LINK_CFG_BUF_SIZE 			5000
#define BC66LINK_CFG_MAX_TRX_QUEUE 		1
#define BC66LINK_CFG_DFT_BAUDRATE		9600

typedef enum
{
	Trx_Rssi,
	Trx_Nuestats,
	Trx_Shutdown,
	Trx_Coap,
	Trx_Cdp,
} BC66LINK_TrxExchange_t;

typedef enum
{
	Coap_Get= 0,
	Coap_Post,
	Coap_Delete,
	Coap_Push,
} BC66LINK_CoapExchange_t;

typedef struct
{
	BC66LINK_TrxExchange_t exchangeType;
	BC66LINK_CoapExchange_t coapExchangeType;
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
}BC66LINK_Transaction_t;

typedef enum
{
  RESET_STATE = 100,
  CONTROL_CONFIG_STATE,
  NETWORK_SERVICE_CONFIG_STATE,
  DISABLE_NBIOT,
  WAIT_FOR_ENABLE_STATE,
  WAIT_FOR_REQUEST_STATE,
  PROCESS_REQUEST_STATE,
  UTEST_STATE,
  BC66LINK_STATE_MAX
} BC66LINK_STATE;

typedef enum
{
	Network_Not_Registered= 0,
	Network_Registered_Home= 1,
	Network_Trying_To_Register= 2,
	Network_Registration_Denied= 3,
	Network_Registration_Unknown= 4,
	Network_Registered_Roaming= 5
}BC66LINK_NetworkRegType;

typedef struct
{
	bool enable;
	uint16_t state;
	char* coapIP;
	char* coapPort;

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
		bool resetPending;

		struct
		{
			uint8_t actType;
			uint32_t requested;
			uint32_t provided;
			uint32_t pagingTime;
		}eDrx;

		struct
		{
			BC66LINK_NetworkRegType regStatus;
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

	}status;

	struct
	{
		bool isSent;
		bool isReceived;
	}data;

	uint8_t BC66Info[32];/*12+ 1 null, add some buffer just in case*/
}BC66LINK_t;

typedef struct
{
	bool enable;
	uint16_t state;
	const char* coapIPURL;
	const char* coapPort;
	const char* urn;
	bool useCOAPS;
	const char* COAPSKey;
}BC66LINK_COAP_Transaction_t;

typedef struct
{
	bool useCOAPS;
	const char* COAPSKey;
}BC66LINK_LWM2M_Register;


typedef struct
{


}BC66LINK_LWM2M_Reporting;

typedef struct
{
	bool enable;
	uint16_t state;
	const char* coapIPURL;
	const char* coapPort;
	const char* urn;
	union
	{
		BC66LINK_LWM2M_Register coap;
		BC66LINK_LWM2M_Reporting lwm2m;
	};
}BC66LINK_LWM2M_Transaction_t;

typedef union
{
	BC66LINK_COAP_Transaction_t coap;
	BC66LINK_LWM2M_Transaction_t lwm2m;
}BC66LINK_Transaction_States;

extern BC66LINK_t sBC66Link;

extern const char *rx_reset[];
extern const char *rx_resetFull[];
extern const char *rx_reboot_part0[];
extern const char *rx_reboot_part1[];
extern const char *rx_reboot_part2[];
extern const char *rx_EchoATE0[];
extern const char *rx_ATI[];
extern const char *rx_EchoOK[];
extern const char *rx_OK[];
extern const char *socket_OK[];
extern const char *socketRx_OK[];
extern const char *rx_CIMI[];
extern const char *rx_CGMR[];

void BC66LINK_Init(void);
void BC66LINK_Task(void);
uint8_t BC66LINK_TaskState(void);

#endif /* NBIOT_BC66LINK_H_ */
