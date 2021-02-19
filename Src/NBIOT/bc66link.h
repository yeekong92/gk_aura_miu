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

	}status;

	struct
	{
		uint8_t QLWREG;
		uint32_t QLWADDOBJ[15];/*max 15 objects*/
		uint8_t QLWADDOBJCount;
		uint8_t CSCON;
		uint8_t IP[45];
		uint32_t QLWRDRSP;
		uint32_t QLWOBSRSP;
		struct
		{
			uint8_t ping;
			uint8_t buffer;
			bool write;
			bool read;
			bool execute;
			bool observe;
			uint8_t bs_finished;
			uint8_t report;
			uint8_t report_ack;
			uint8_t lwstatus;
			uint8_t lifetime_changed;
			uint8_t binding_changed;
			uint8_t min_period_changed;
			uint8_t max_period_changed;
		}QLWURC;
	}urc;

	struct
	{
		void (*WriteRequest)(void *);
		void (*ReadRequest)(void *);
		void (*ExecuteRequest)(void *);
		void (*ObserveRequest)(void *);
	}lwm2mCallback;

	uint8_t BC66Info[32];/*12+ 1 null, add some buffer just in case*/
}BC66LINK_t;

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

typedef enum
{
	BC66LINK_LWM2M_SECURITY_MODE_PSK= 0,
	BC66LINK_LWM2M_SECURITY_MODE_NONE= 3,
}BC66LINK_LWM2M_Security_Mode_t;

typedef enum
{
	BC66LINK_LWM2M_REQUEST_RESULT_CONTENT= 1,/*correct result*/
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
	uint16_t port;
	uint8_t *endpointName;/*max 150 bytes*/
	uint16_t lifetime;
	BC66LINK_LWM2M_Security_Mode_t securityMode;
	uint8_t *pskId;/*max 150 bytes*/
	uint8_t *psk;/*max 256bytes, must be even and hex string*/
}BC66LINK_LWM2M_Register_t;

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
}BC66LINK_LWM2M_Observe_Response_t;

typedef struct
{
	union
	{
		BC66LINK_LWM2M_Register_t Register;
		BC66LINK_LWM2M_Update_t Update;
		BC66LINK_LWM2M_Add_Object_t AddObject;
		BC66LINK_LWM2M_Read_Response_t ReadResponse;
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
	uint16_t 	timeout;
	BC66LINK_Transaction_Status status;
	void (*TransactionProcess)(void *);
	void (*TransactionCompletedCb)(void);
}BC66LINK_Transaction_t;

typedef struct
{
	uint32_t messageId;
	uint32_t objectId;
	uint32_t instanceId;
	uint32_t resourceId;
	uint32_t valueType;
	uint32_t len;
	uint32_t value;
	uint32_t index;
	uint8_t flag;
}BC66LINK_LWM2M_Request_t;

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
void BC66LINK_LWM2M_SetWriteRequestCallback(void (*WriteRequest)(void *));
void BC66LINK_LWM2M_SetReadRequestCallback(void (*ReadRequest)(void *));
void BC66LINK_LWM2M_SetExecuteRequestCallback(void (ExecuteRequest)(void *));
void BC66LINK_LWM2M_SetObserveRequestCallback(void (*ObserveRequest)(void *));
void BC66LINK_StatusInit(void);
void BC66LINK_Init(void);
void BC66LINK_Enable(bool _enable);
bool BC66LINK_IsEnable(void);
bool BC66LINK_NetworkIsAvailable(void);
bool BC66LINK_NetworkIsRegistered(void);
bool BC66LINK_TransmissionIsReady(void);
bool BC66LINK_IsInBackOff(void);
void BC66LINK_SaveContext(void);
void BC66LINK_Task(void);
void BC66LINK_ProcessRequest(void);
void BC66LINK_LWM2M_Register(void *_param);
uint8_t BC66LINK_SyncRssi(void);
uint8_t BC66LINK_GetRssi(void);
void BC66LINK_TurnOff(void);
void BC66LINK_TurnOn(void);
void BC66LINK_HardReset(void);
uint8_t BC66LINK_TaskState(void);

#endif /* NBIOT_BC66LINK_H_ */
