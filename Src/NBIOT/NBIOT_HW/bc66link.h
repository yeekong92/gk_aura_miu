/*
 * bc66_link.h
 *
 *  Created on: 5 Jan 2021
 *      Author: muhammad.ahmad@georgekenet.net
 */

#ifndef NBIOT_BC66LINK_H_
#define NBIOT_BC66LINK_H_

#include "main.h"

#define BC66LINK_CFG_TX_BUF_SIZE 					(1024/*exaggerated size*/+ 1024/*lwm2m max response*/)
#define BC66LINK_CFG_MAX_TRX_QUEUE 					1
#define BC66LINK_CFG_DFT_BAUDRATE					9600
#define BC66LINK_CFG_LWM2M_RESPONSE_MAX_LEN			1024

typedef enum
{
	BC66LINK_STATE_RESET= 100,
	BC66LINK_STATE_WAIT_RESET,
	BC66LINK_STATE_CHECK_ECHO,
	BC66LINK_STATE_FIRST_AT,
	BC66LINK_STATE_SET_BC66_BAUDRATE,
	BC66LINK_STATE_SET_MCU_BAUDRATE,
	BC66LINK_STATE_DISABLE_ECHO,
	BC66LINK_STATE_FACTORY_RESET,
	BC66LINK_STATE_FWU,
	BC66LINK_STATE_PRODUCTION_BREAKPOINT,
	BC66LINK_STATE_PRODUCTION_BREAKPOINT_2,
	BC66LINK_STATE_PRODUCTION_BREAKPOINT_3,
	BC66LINK_STATE_PRODUCTION_BREAKPOINT_4,
	BC66LINK_STATE_PRODUCTION_BREAKPOINT_5,
	BC66LINK_STATE_ENABLE_ERROR_REPORTING,
	BC66LINK_STATE_GET_PRODUCT_VERSION,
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
	BC66LINK_STATE_SET_SLEEP_MODE,
	BC66LINK_STATE_AT_AFTER_SET_SLEEP_MODE,
	BC66LINK_STATE_SET_FULL_FUNCT,
	BC66LINK_STATE_WAIT_FULL_FUNCT,
	BC66LINK_STATE_SET_BAND,
	BC66LINK_STATE_CHECK_SIM_READY,
	BC66LINK_STATE_ENABLE_EXT_ERROR_REPORTING,
	BC66LINK_STATE_GET_CCID,
	BC66LINK_STATE_GET_IMSI,
	BC66LINK_STATE_CHECK_SIGNAL_STRENGTH,
	BC66LINK_STATE_WAIT_DEVICE_ATTACHMENT,
	BC66LINK_STATE_CHECK_DEVICE_ATTACHMENT,/**/
	BC66LINK_STATE_RAI_UDP_OPEN,
	BC66LINK_STATE_WAIT_FOR_ENABLE,
	BC66LINK_STATE_WAIT_FOR_REQUEST,
	BC66LINK_STATE_RAI_UDP_SEND,
	BC66LINK_STATE_SET_TIME_ZONE,
	BC66LINK_STATE_GET_TIME,
	BC66LINK_STATE_PROCESS_REQUEST,
	BC66LINK_STATE_DISABLE,
	BC66LINK_STATE_DISABLE_2,
	BC66LINK_STATE_DISABLE_POWER,
	BC66LINK_STATE_CHECK_ENABLE,
	BC66LINK_STATE_PRE_TEST_MODE,
	BC66LINK_STATE_ENTER_TEST_MODE,
	BC66LINK_STATE_START_TEST_MODE,
	BC66LINK_STATE_CHECK_TEST_MODE,
	BC66LINK_STATE_EXIT_TEST_MODE,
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
	bool echoEnabled;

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
		uint8_t regDeniedCount;
		bool isAttached;
		bool resetPending;

		/*quectel flag*/
		bool bResetExpected;/*we use this to rule out unintended bc66 reset*/
		bool isConnected;
		bool inPSM;
		bool inPSMRecovering;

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
			uint8_t year;
			uint8_t month;
			uint8_t day;
			uint8_t hour;
			uint8_t minute;
			uint8_t second;
			int8_t gmt;
		}time;

		char ip[150];/*max 150 bytes*/
	}status;

	struct
	{
		uint8_t QCOAPSEND;
		struct
		{
			struct
			{
				uint8_t type;
				uint16_t rspCode;
				uint32_t messageId;
				uint32_t len;/*max is 1400*/
				char *data;/*hex string*/
			}rsp;
		}QCOAPURC;

		uint8_t QLWREG;
		uint8_t QLWDEREG;
		uint32_t QLWADDOBJ[15];/*max 15 objects*/
		uint8_t QLWADDOBJCount;
		uint8_t CSCON;
		uint8_t IP[45];
		uint8_t QLWWRRSP;
		uint8_t QLWRDRSP;
		uint8_t QLWOBSRSP;
		uint8_t QLWEXERSP;
		uint8_t QLWNOTIFY;
		struct
		{
			uint8_t ping;
			uint8_t buffer;
			bool write;
			bool read;
			bool execute;
			bool observe;
			uint8_t bs_finished;
			bool report;
			bool report_ack;
			uint32_t report_messageId;
			uint8_t report_ack_status;
			uint32_t report_ack_messageId;
			uint8_t lwstatus;
			uint8_t lifetime_changed;
			uint8_t binding_changed;
			uint8_t min_period_changed;
			uint8_t max_period_changed;
		}QLWURC;

		struct
		{
			uint32_t earfcn;
			uint8_t earfcnOffset;
			uint16_t pci;
			uint32_t cellID;
			int16_t rsrp;
			int16_t rsrq;
			int16_t rssi;
			int16_t sinr;
			uint16_t band;
			uint16_t tac;
			uint8_t ecl;
			int16_t txPwr;
			uint8_t oprMode;

			uint32_t neighborEarfcn;
			uint8_t neighborEarfcnOffset;
			uint16_t neighborPci;
			int16_t neighborRsrp;

			uint8_t rlcUlBler;
			uint8_t rlcDlBler;
			uint8_t macUlBler;
			uint8_t macDlBler;
			uint32_t macUlTotalBytes;
			uint32_t macDlTotalBytes;
			uint32_t macUlTotalHarqTx;
			uint32_t macDlTotalHarqTx;
			uint32_t macUlTotalHarqReTx;
			uint32_t macDlTotalHarqReTx;
			uint32_t rlcUlTput;
			uint32_t rlcDlTput;
			uint32_t macUlTput;
			uint32_t macDlTput;

			uint32_t sleepDuration;
			uint32_t rxTime;
			uint32_t txTime;

			uint8_t emmState;
			uint8_t emmMode;
			uint8_t plmnState;
			uint8_t plmnType;
			uint32_t selectePlmn;
			uint32_t err;
		}QENG;
	}urc;

	struct
	{
		void (*Response)(void *);
		void (*Request)(void *);
		void (*Recovery)(void *);
	}coapCallback;

	struct
	{
		void (*WriteRequest)(void *);
		void (*ReadRequest)(void *);
		void (*ExecuteRequest)(void *);
		void (*ObserveRequest)(void *);
		void (*Recovery)(void *);
	}lwm2mCallback;

	struct
	{
		bool enable;
		bool ongoing;
		uint32_t channel;
		uint8_t dBm;
		uint32_t currChannel;
		uint8_t currDBm;
	}testMode;

	uint8_t BC66Version[32];/*12+ 1 null, add some buffer just in case*/
}BC66LINK_t;

typedef enum
{
	BC66LINK_TRANSACTION_TYPE_COAP= 0,
	BC66LINK_TRANSACTION_TYPE_LWM2M,
} BC66LINK_Transaction_Type_t;

typedef enum
{
	BC66LINK_COAP_CREATE= 0,
	BC66LINK_COAP_DELETE,
	BC66LINK_COAP_ADD_RESOURCE,
	BC66LINK_COAP_CONFIG_HEAD,
	BC66LINK_COAP_CONFIG_OPTION,
	BC66LINK_COAP_SEND,
	BC66LINK_COAP_SEND_STATUS,
	BC66LINK_COAP_CONFIG_COMMAND,
	BC66LINK_COAP_ALI_SIGN,
	BC66LINK_COAP_GK_POST,
} BC66LINK_Coap_t;

typedef enum
{
	BC66LINK_LWM2M_CONFIGURE= 0,
	BC66LINK_LWM2M_REGISTER,
	BC66LINK_LWM2M_UPDATE,
	BC66LINK_LWM2M_DEREGISTER,
	BC66LINK_LWM2M_ADD_OBJECT,
	BC66LINK_LWM2M_DELETE_OBJECT,
	BC66LINK_LWM2M_WRITE_RESPONSE,
	BC66LINK_LWM2M_READ_RESPONSE,
	BC66LINK_LWM2M_EXECUTE_RESPONSE,
	BC66LINK_LWM2M_OBSERVE_RESPONSE,
	BC66LINK_LWM2M_NOTIFY,
	BC66LINK_LWM2M_READ_DATA,
	BC66LINK_LWM2M_STATUS,
} BC66LINK_Lwm2m_t;

typedef enum
{
	BC66LINK_TRANSACTION_STATUS_SUCCESS= 0,
	BC66LINK_TRANSACTION_STATUS_ERROR,
	BC66LINK_TRANSACTION_STATUS_TIMEOUT,
} BC66LINK_Transaction_Status;


typedef enum
{
	BC66LINK_COAP_ENCRYPTION_NONE= 0,
	BC66LINK_COAP_ENCRYPTION_PSK= 1,
}BC66LINK_COAP_Encryption_Mode_t;

typedef struct
{
	uint16_t port;
	BC66LINK_COAP_Encryption_Mode_t mode;
	uint8_t *pskId;/*max 150 bytes*/
	uint8_t *psk;/*max 256 bytes, must be even and hex string*/
}BC66LINK_COAP_Create_t;

typedef struct
{
}BC66LINK_COAP_Delete_t;

typedef struct
{
	uint16_t length;
	char * resourceName;
}BC66LINK_COAP_AddResource_t;

typedef struct
{
	uint8_t mode;
	uint16_t msgid;
	uint8_t tokenLength;
	char *token;
}BC66LINK_COAP_ConfigHead_t;

typedef struct
{
	uint8_t optCount;/*1-12*/
	uint8_t optName[12];
	char* optValue[12];
}BC66LINK_COAP_ConfigOption_t;

typedef struct
{
	uint8_t type;
	uint16_t methodRspcode;
	char *ipAddr;
	uint16_t port;
	uint16_t length;
	char *data;
}BC66LINK_COAP_Send_t;

typedef struct
{
}BC66LINK_COAP_SendStatus_t;

typedef struct
{
	uint8_t showra;
	uint8_t showrspopt;
}BC66LINK_COAP_ConfigCommand_t;

typedef struct
{
	char *deviceId;
	char *deviceName;
	char *deviceSecretKey;
	char *productKey;
}BC66LINK_COAP_AliSign_t;

typedef struct
{
	char *uri;
	char *ipAddr;
	uint16_t port;
	uint16_t length;
	char *data;
	char *imei;
	uint8_t packetType;
	uint16_t rxLength;
	char *rxData;
}BC66LINK_COAP_GKPost_t;

typedef struct
{
	union
	{
		BC66LINK_COAP_Create_t Create;
		BC66LINK_COAP_Delete_t Delete;
		BC66LINK_COAP_AddResource_t AddResource;
		BC66LINK_COAP_ConfigHead_t ConfigHead;
		BC66LINK_COAP_ConfigOption_t ConfigOption;
		BC66LINK_COAP_Send_t Send;
		BC66LINK_COAP_SendStatus_t SendStatus;
		BC66LINK_COAP_ConfigCommand_t ConfigCommand;
		BC66LINK_COAP_AliSign_t AliSign;
		BC66LINK_COAP_GKPost_t GKPost;
	};
}BC66LINK_COAP_Transaction_t;

typedef struct
{
	uint8_t type;
	uint16_t rspCode;
	uint32_t messageId;
	uint32_t len;/*max is 1400*/
	char *data;/*hex string*/
}BC66LINK_COAP_Response_t;

typedef struct
{
	uint8_t type;
	char* method;
	uint32_t messageId;
	char *mode;/*hex string*/
	uint32_t tokenLen;
	char *token;/*hex string*/
	uint32_t optionName;
	uint32_t optionValue;
	uint32_t len;/*max is 1400*/
	char *data;/*hex string*/
}BC66LINK_COAP_Request_t;

typedef struct
{
	uint8_t state;
}BC66LINK_COAP_Recovery_t;

typedef enum
{
	BC66LINK_LWM2M_SECURITY_MODE_PSK= 0,
	BC66LINK_LWM2M_SECURITY_MODE_NONE= 3,
}BC66LINK_LWM2M_Security_Mode_t;

typedef enum
{
	BC66LINK_LWM2M_REQUEST_RESULT_CONTENT= 1,/*correct result*/
	BC66LINK_LWM2M_REQUEST_RESULT_CHANGED= 2,/*indicate correct result for execute request*/
	BC66LINK_LWM2M_REQUEST_RESULT_BADREQUEST= 11,
	BC66LINK_LWM2M_REQUEST_RESULT_UNAUTHORIZED= 12,
	BC66LINK_LWM2M_REQUEST_RESULT_NOTFOUND= 13,
	BC66LINK_LWM2M_REQUEST_RESULT_METHODNOTALLOWED= 14,
	BC66LINK_LWM2M_REQUEST_RESULT_NOTACCEPTABLE= 15,
}BC66LINK_LWM2M_Request_Result_t;

typedef enum
{
	BC66LINK_LWM2M_VALUE_TYPE_STRING= 1,
	BC66LINK_LWM2M_VALUE_TYPE_OPAQUE= 2,
	BC66LINK_LWM2M_VALUE_TYPE_INTEGER= 3,
	BC66LINK_LWM2M_VALUE_TYPE_FLOAT= 4,
	BC66LINK_LWM2M_VALUE_TYPE_BOOLEAN= 5,
}BC66LINK_LWM2M_Value_Type_t;

typedef enum
{
	BC66LINK_LWM2M_OBSERVE_OBSERVE= 0,
	BC66LINK_LWM2M_OBSERVE_CANCEL= 1,
}BC66LINK_LWM2M_Observe_Type_t;

typedef struct
{
	bool enableBootstrap;
	uint8_t *serverIP;/*max 150 bytes*/
	uint16_t serverPort;
	uint8_t *endpointName;/*max 150 bytes*/
	uint32_t lifetime;
	BC66LINK_LWM2M_Security_Mode_t securityMode;
	uint8_t *pskId;/*max 150 bytes*/
	uint8_t *psk;/*max 256bytes, must be even and hex string*/
}BC66LINK_LWM2M_Configure_t;

typedef struct
{


}BC66LINK_LWM2M_Update_t;

typedef struct
{
	uint32_t objectId;/*max 15 objects*/
	uint32_t instanceId;/*of which max 4 instances*/
	uint32_t noOfResource;/*of which max 14 resources*/
	uint32_t resourceId[14];
}BC66LINK_LWM2M_Add_Object_t;

typedef struct
{
	uint32_t messageId;
	BC66LINK_LWM2M_Request_Result_t	result;
}BC66LINK_LWM2M_Write_Response_t;

typedef struct
{
	uint32_t messageId;
	BC66LINK_LWM2M_Request_Result_t	result;
	uint32_t objectId;
	uint32_t instanceId;
	uint32_t resourceId;
	BC66LINK_LWM2M_Value_Type_t valueType;
	uint16_t len;
	char *value;/*string*/
	uint16_t index;
}BC66LINK_LWM2M_Read_Response_t;

typedef struct
{
	uint32_t messageId;
	BC66LINK_LWM2M_Request_Result_t	result;
	uint32_t objectId;
	uint32_t instanceId;
	uint32_t resourceId;
	BC66LINK_LWM2M_Value_Type_t valueType;
	uint16_t len;
	char *value;/*string*/
	uint16_t index;
	bool observe;
}BC66LINK_LWM2M_Observe_Response_t;

typedef struct
{
	uint32_t messageId;
	BC66LINK_LWM2M_Request_Result_t	result;
}BC66LINK_LWM2M_Execute_Response_t;

typedef struct
{
	uint32_t objectId;
	uint32_t instanceId;
	uint32_t resourceId;
	BC66LINK_LWM2M_Value_Type_t valueType;
	uint16_t len;
	char *value;/*string*/
	uint16_t index;
	uint8_t ack;
	uint8_t raiFlag;
	uint8_t objectIndex;/*for own reference, not used by bc66*/
	uint8_t resourceIndex;/*for own reference, not used by bc66*/
	uint8_t ackStatus;
}BC66LINK_LWM2M_Notify_t;

typedef struct
{
	union
	{
		BC66LINK_LWM2M_Configure_t Configure;
		BC66LINK_LWM2M_Update_t Update;
		BC66LINK_LWM2M_Add_Object_t AddObject;
		BC66LINK_LWM2M_Write_Response_t WriteResponse;
		BC66LINK_LWM2M_Read_Response_t ReadResponse;
		BC66LINK_LWM2M_Observe_Response_t ObserveResponse;
		BC66LINK_LWM2M_Execute_Response_t ExecuteResponse;
		BC66LINK_LWM2M_Notify_t Notify;
	};
}BC66LINK_LWM2M_Transaction_t;

typedef struct
{
	BC66LINK_Transaction_Type_t type;
	union
	{
		BC66LINK_Coap_t coapType;
		BC66LINK_Lwm2m_t lwm2mType;
	};

	union
	{
		BC66LINK_COAP_Transaction_t coap;
		BC66LINK_LWM2M_Transaction_t lwm2m;
	};

	uint8_t state;
	char *coapURI;
	uint8_t *txBuffer;
	uint16_t txLen;
	uint8_t *rxBuffer;
	uint16_t rxLen;
	bool transactionInQueue;
	bool transactionInProgress;
	bool transactionCompleted;
	bool txSent;
	bool rxReceived;
	uint32_t 	timeout_ms;
	BC66LINK_Transaction_Status status;
	void (*TransactionProcess)(void *);
	void (*TransactionCompletedCb)(void);
	BC66LINK_t *link;
}BC66LINK_Transaction_t;

typedef struct
{
	uint32_t messageId;
	uint32_t objectId;
	uint32_t instanceId;
	uint32_t resourceId;
	BC66LINK_LWM2M_Value_Type_t valueType;
	uint32_t len;
	uint8_t *value;
	uint32_t index;
	uint8_t flag;
}BC66LINK_LWM2M_Request_t;

typedef struct
{
	uint8_t state;
}BC66LINK_LWM2M_Recovery_t;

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

uint8_t BC66LINK_QueueDepth(void);
ErrorStatus BC66LINK_Enqueue(BC66LINK_Transaction_t *_trx);
BC66LINK_Transaction_t *BC66LINK_Dequeue(void);
void BC66LINK_COAP_SetResponseCallback(void (*Response)(void *));
void BC66LINK_COAP_SetRequestCallback(void (*Request)(void *));
void BC66LINK_COAP_SetRecoveryCallback(void (*Recovery)(void *));
void BC66LINK_LWM2M_SetWriteRequestCallback(void (*WriteRequest)(void *));
void BC66LINK_LWM2M_SetReadRequestCallback(void (*ReadRequest)(void *));
void BC66LINK_LWM2M_SetExecuteRequestCallback(void (*ExecuteRequest)(void *));
void BC66LINK_LWM2M_SetObserveRequestCallback(void (*ObserveRequest)(void *));
void BC66LINK_StatusInit(void);
void BC66LINK_Init(void);
void BC66LINK_Enable(bool _enable);
bool BC66LINK_IsEnable(void);
bool BC66LINK_SIMIsPresent(void);
bool BC66LINK_NetworkIsAvailable(void);
bool BC66LINK_NetworkIsRegistered(void);
uint8_t BC66LINK_RegistrationStatus();
uint8_t BC66LINK_NetworkDeniedCount(void);
bool BC66LINK_TransmissionIsReady(void);
bool BC66LINK_LWM2MIsRegistered(void);
bool BC66LINK_IsInBackOff(void);
bool BC66LINK_IsInPSM(void);
uint8_t BC66LINK_GetState(void);
void BC66LINK_SaveContext(void);
void BC66LINK_ResetModem(void);
void BC66LINK_Reset(void);
void BC66LINK_CancelTransaction(void);
void BC66LINK_TestMode(bool _enable, uint32_t _channel, uint8_t _dbm);
void BC66LINK_Task(void);
void BC66LINK_ProcessRequest(void);
uint8_t BC66LINK_SyncRssi(void);
uint8_t BC66LINK_GetRssi(void);
void BC66LINK_TurnOff(void);
void BC66LINK_TurnOn(void);
uint8_t BC66LINK_TaskState(void);

#endif /* NBIOT_BC66LINK_H_ */
