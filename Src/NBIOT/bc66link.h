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
	BC66LINK_TRANSACTION_TYPE_COAP= 0,
	BC66LINK_TRANSACTION_TYPE_LWM2M,
} BC66LINK_Transaction_Type_t;

typedef enum
{
	BC66LINK_COAP_GET= 0,
	BC66LINK_COAP_POST,
	BC66LINK_COAP_DELETE,
	BC66LINK_COAP_PUSH,
} BC66LINK_Coap_t;

typedef enum
{
	BC66LINK_LWM2M_REGISTER= 0,
	BC66LINK_LWM2M_REPORTING,
} BC66LINK_Lwm2m_t;

typedef enum
{
	BC66LINK_TRANSACTION_STATUS_SUCCESS= 0,
	BC66LINK_TRANSACTION_STATUS_ERROR,
	BC66LINK_TRANSACTION_STATUS_TIMEOUT,
} BC66LINK_Transaction_Status;

typedef struct
{
	BC66LINK_Transaction_Type_t type;
	union
	{
		BC66LINK_Coap_t coapType;
		BC66LINK_Lwm2m_t lwm2mType;
	};

	uint8_t state;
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
	BC66LINK_Transaction_Status status;
	void (*TransactionProcess)(void *);
	void (*TransactionCompletedCb)(void);
}BC66LINK_Transaction_t;

typedef enum
{
	BC66LINK_STATE_RESET= 100,
	BC66LINK_STATE_SET_BAUDRATE,
	BC66LINK_STATE_DISABLE_ECHO,
	BC66LINK_STATE_ENABLE_ERROR_REPORTING,
	BC66LINK_STATE_GET_PRODUCT_INFO,
	BC66LINK_STATE_GET_PRODUCT_SNO,
	BC66LINK_STATE_SET_MIN_FUNCT,
	BC66LINK_STATE_SET_APN,
	BC66LINK_STATE_SET_BAND_LIST,
	BC66LINK_STATE_SOFT_RESET,
	BC66LINK_STATE_WAIT_SOFT_RESET,
	BC66LINK_STATE_DISABLE_ECHO_2,
	BC66LINK_STATE_ENABLE_ERROR_REPORTING_2,
	BC66LINK_STATE_SET_NETWORK_LED,
	BC66LINK_STATE_ENABLE_PSM_URC,
	BC66LINK_STATE_ENABLE_PDP_ADDRESS_URC,
	BC66LINK_STATE_ENABLE_CEREG_URC,
	BC66LINK_STATE_ENABLE_CONNECTION_URC,
	BC66LINK_STATE_SET_TAU_ACTIVETIME,
	BC66LINK_STATE_SET_PAGING_EDRX,
	BC66LINK_STATE_SET_FULL_FUNCT,
	BC66LINK_STATE_WAIT_FULL_FUNCT,
	BC66LINK_STATE_CHECK_SIM_READY,
	BC66LINK_STATE_ENABLE_EXT_ERROR_REPORTING,
	BC66LINK_STATE_GET_CCID,
	BC66LINK_STATE_GET_IMSI,
	BC66LINK_STATE_CHECK_SIGNAL_STRENGTH,
	BC66LINK_STATE_WAIT_DEVICE_ATTACHMENT,
	BC66LINK_STATE_CHECK_DEVICE_ATTACHMENT,
	BC66LINK_STATE_WAIT_FOR_ENABLE,
	BC66LINK_STATE_WAIT_FOR_REQUEST,
	BC66LINK_STATE_PROCESS_REQUEST,
	BC66LINK_STATE_DISABLE,
	BC66LINK_STATE_MAX
} BC66LINK_State_t;

typedef enum
{
	BC66LINK_NETWORK_UNREGISTERED= 0,
	BC66LINK_NETWORK_REGISTERED_AS_HOME= 1,
	BC66LINK_NETWORK_REGISTERING= 2,
	BC66LINK_NETWORK_REGISTRATION_DENIED= 3,
	BC66LINK_NETWORK_REGISTRATION_UNKWON= 4,
	BC66LINK_NETWORK_REGISTERED_AS_ROAMING= 5
}BC66LINK_Network_t;

typedef struct
{
	bool enable;
	BC66LINK_State_t state;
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
			BC66LINK_Network_t regStatus;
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

	struct
	{
		uint8_t QLWREG;
	}urc;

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
}BC66LINK_LWM2M_Register_t;


typedef struct
{


}BC66LINK_LWM2M_Reporting_t;

typedef struct
{
	bool enable;
	uint16_t state;
	const char* coapIPURL;
	const char* coapPort;
	const char* urn;
	union
	{
		BC66LINK_LWM2M_Register_t coap;
		BC66LINK_LWM2M_Reporting_t lwm2m;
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
