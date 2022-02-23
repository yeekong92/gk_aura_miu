   /*
 * configuration.h
 *
 *  Created on: 28 Dec 2020
 *      Author: muhammad.ahmad@georgekent.net
 */

#ifndef INC_CONFIGURATION_H_
#define INC_CONFIGURATION_H_

#include "main.h"
#include "sys.h"
#include "pulser.h"
#include "devicelog.h"
#include "radiolog.h"
#include "nbiot.h"
#include "bc66link.h"
#include "sensor.h"
#include "alarm.h"
#include "lwobject.h"
#include "gkcoap.h"
#include "failsafe.h"
#include "diag.h"

#define CFG_CONFIG_VERSION 				0x0007 /*Please increment this when modifying config*/
#define CFG_MCU_FLASH_SIZE				0x40000//(FLASH_BANK_SIZE)/*256K bytes, 127 pages*/
#define CFG_PARTITION_CONFIG_SIZE		(6* FLASH_PAGE_SIZE)//(4* FLASH_PAGE_SIZE)/*8192 bytes, 4 pages*///(2* FLASH_PAGE_SIZE)/*4096 bytes, 2 pages*/
#define CFG_PARTITION_1					1
#define CFG_PARTITION_2					2
#define CFG_PARTITION_CONFIG			3
#define CFG_PARTITION_SIZE				((CFG_MCU_FLASH_SIZE- CFG_PARTITION_CONFIG_SIZE)/ 2)
#define CFG_PARTITION_1_ADDR  			(FLASH_BASE)/*start of flash address*/	 	/*ORIGIN = 0x8000000, LENGTH = 122K*/
#define CFG_PARTITION_2_ADDR 			(CFG_PARTITION_1_ADDR+ CFG_PARTITION_SIZE)	/*ORIGIN = 0x0801E800, LENGTH = 122K*/
#define CFG_PARTITION_CONFIG_ADDR		(CFG_PARTITION_2_ADDR+ CFG_PARTITION_SIZE)

#define CFG_CONFIG_ADDRESS_FLASH		(CFG_PARTITION_CONFIG_ADDR)
#define CFG_CONFIG_ADDRESS_SYSTEM		(CFG_CONFIG_ADDRESS_FLASH+ sizeof(Flash_t))
#define CFG_CONFIG_ADDRESS_FAILSAFE		(CFG_CONFIG_ADDRESS_SYSTEM+ sizeof(System_t))
#define CFG_CONFIG_ADDRESS_DIAG			(CFG_CONFIG_ADDRESS_FAILSAFE+ sizeof(FAILSAFE_t))
#define CFG_CONFIG_ADDRESS_PULSER		(CFG_CONFIG_ADDRESS_DIAG+ sizeof(DIAG_t))
#define CFG_CONFIG_ADDRESS_LOG			(CFG_CONFIG_ADDRESS_PULSER+ sizeof(PULSER_t))
#define CFG_CONFIG_ADDRESS_NBIOT		(CFG_CONFIG_ADDRESS_LOG+ sizeof(LOG_t))
#define CFG_CONFIG_ADDRESS_SENSOR		(CFG_CONFIG_ADDRESS_NBIOT+ sizeof(Nbiot_t))
#define CFG_CONFIG_ADDRESS_ALARM		(CFG_CONFIG_ADDRESS_SENSOR+ sizeof(SENSOR_t))
#define CFG_CONFIG_ADDRESS_END			(CFG_CONFIG_ADDRESS_ALARM+ sizeof(ALARM_t))

#define CFG_FW_VERSION_LEN				35
#define CFG_HW_VERSION_LEN				35
#define CFG_BOARD_ID_LEN				35 /*yyyyddmm*/
#define CFG_MFC_DATE_LEN				8 /*yyyyddmm*/
#define CFG_SERIAL_NO_LEN				35
#define CFG_UID_LEN						35/*uid can be imei for nbiot or rf uid for wmbus*/
#define CFG_NAME_LEN					35
#define CFG_ADDRESS_LEN					140
#define CFG_NDEF_URL_LEN				140
#define CFG_NOTE_LEN					140

#define CFG_NBIOT_IMEI_LEN				15/*15 characters*/
#define CFG_NBIOT_IMSI_LEN				15/*int mobile subscriber identity 15 digits long.*/
#define CFG_NBIOT_ICCID_LEN				20/*ICCID is either 19 or 20 digits long.*/
#define CFG_NBIOT_PDP_ADDR_LEN			15/*255.255.255.255*/
#define CFG_NBIOT_IP_LEN				150
#define CFG_NBIOT_PORT_LEN				4
#define CFG_NBIOT_URI_LEN				35
#define CFG_NBIOT_APN_LEN				32

#define UNINIT_STRING 					""
#define EMPTY_STRING 					""
#define NAME_STRING 					"GKM AURA MIU"

typedef enum
{
	NBIOT_Transmission,
	WMBUS_Transmission
}CFG_Transmission_t;

typedef enum
{
	BTLDR_APP_CFG_FlashType= 0,/*typically btldr, app & Config. App will not run during firmware update through bootloader.*/
	APP1_APP2_CFG_FlashType,/*typically app_A,  app_B & Config. Different logical address, with embedded bootloader in each app.*/
	APP1CFG1_APP2CFG2_FlashType,/*typically app_A & app_B. Same logical address.*/
}CFG_FlashType_t;

typedef enum
{
	NONE_FlashPartition= 0,
	PARTITION_1_FlashPartition= CFG_PARTITION_1,
	PARTITION_2_FlashPartition= CFG_PARTITION_2,
	PARTITION_CONFIG_FlashPartition= CFG_PARTITION_CONFIG,
}CFG_FlashPartition_t;

typedef enum
{
	NONE_FlashBank= 0,
	BANK_1_FlashBank,
	BANK_2_FlashBank,
}CFG_FlashBank_t;

typedef struct __attribute__((aligned(8)))
{
	uint32_t checksum;
	uint16_t configVersion;
	bool useDefaultConfig;

	/*variable to manage sectors for firmware update*/
	CFG_FlashType_t type;
	CFG_FlashPartition_t  partition;
	uint32_t partitionStartAddress;/*indicate which sector should we run the mcu program from*/
	uint32_t partitionLength;
	uint32_t partitionChecksum;
	uint16_t failsafeWordA;
	uint8_t reserve[16];

	//uint8_t reserve[256];/*to add more param reduce this, thus no need to do backward compatible thing. remember to set the default value after config*/
}Flash_t;

typedef struct __attribute__((aligned(8)))
{
	uint32_t checksum;

	/*operational parameters*/
	uint32_t mcuFrequency;
	CFG_Transmission_t transmissionType;

	/*default date and time*/
	uint8_t hours;/*bcd*/
	uint8_t minutes;/*bcd*/
	uint8_t seconds;/*bcd*/
	uint8_t weekday;/*Mon is 1, Sun is 7*/
	uint8_t day;/*bcd*/
	uint8_t month;/*bcd*/
	uint8_t year;/*bcd*/
	uint8_t utc;/*bin, multiplier of 15 minutes*/

	/*encryption keys*/
	struct
	{
		uint8_t master[16];/*master key: this key can be used to auth and overwrite other key*/
		struct
		{
			uint8_t prod[16];/*production key*/
			uint8_t dev[16]; /*developer key*/
			uint8_t user[16];/*user key*/
		}cfg;/*configuration key: for configuration, mainly via nfc/ir/bluetooth*/
		struct
		{
			uint8_t a[256];/*key a: e.g. encrypt/ transcrypt key*/
			uint8_t b[256];/*key b: e.g. decrypt key*/
		}opr;/*operation key: for application usage*/
	}key;

	char fwVersion		[CFG_FW_VERSION_LEN+ 1];
	char hwVersion		[CFG_HW_VERSION_LEN+ 1];
	char boardId		[CFG_BOARD_ID_LEN+ 1];
	char mfcDate		[CFG_MFC_DATE_LEN+ 1];
	char uid			[CFG_UID_LEN+ 1];/*uid can be imei for nbiot or rf uid for wmbus*/
	char serialNo		[CFG_SERIAL_NO_LEN+ 1];
	char name			[CFG_NAME_LEN+ 1];
	char address		[CFG_ADDRESS_LEN+ 1];
	char note			[CFG_NOTE_LEN+ 1];
	char meterSerialNo	[CFG_SERIAL_NO_LEN+ 1];
	uint32_t meterModel;
	float latitude;
	float longitude;

	/*operational variable/ flags*/
	bool rteDisableSleep;
	uint64_t rteSysTick;
	SYS_SysRequest_t rteSysRequest;
	bool rteIsNFCEHMode;
	time_t rteHardShutdownTime;

	//uint8_t reserve[256];/*to add more param reduce this, thus no need to do backward compatible thing. remember to set the default value after config*/
}System_t;

typedef struct __attribute__((aligned(8)))
{
	uint32_t checksum;

	char apn[CFG_NBIOT_APN_LEN+ 1];/*to be set externally*/
	char pdpAddress[CFG_NBIOT_PDP_ADDR_LEN+ 1];/*to be set externally*/
	char imei[CFG_NBIOT_IMEI_LEN+ 1];
	char imsi[CFG_NBIOT_IMSI_LEN+ 1];
	char iccid[CFG_NBIOT_ICCID_LEN+ 1];

	NBIOT_ModemMode_t modemMode;
	uint32_t activeTime;
	uint32_t periodicTau;
	uint32_t edrx;
	uint32_t pagingTime;
	uint16_t delayBetweenCSQ_s;
	uint16_t maximumCSQRetry;
	uint32_t restartDelay_ms;
	uint16_t maxUnknwonFailureAllowed;

	uint32_t rteActiveTime;
	uint32_t rtePeriodicTau;
	uint32_t rteEdrx;
	uint32_t rtePagingTime;

	uint32_t rteTransmitAttemptedCount;/*to estimate power consumption*/
	uint32_t rteTransmitFailedCount;/*to estimate power consumption*/
	uint32_t rteAttachCount;
	uint32_t rteDisattachCount;
	uint32_t rteSimNotDetectedCount;

	struct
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
	}gkcoap;

	struct
	{
		bool enabled;
		bool enableBootstrap;
		char serverIP[150];/*max 150 bytes*/
		uint16_t serverPort;
		char endpointName[150];/*max 150 bytes*/
		uint16_t lifetime;
		BC66LINK_LWM2M_Security_Mode_t securityMode;
		char pskId[150];/*max 150 bytes*/
		char psk[256];/*max 256 bytes, must be even and hex string*/
		LWOBJ_Obj_t lwObj[MAX_ObjName];
		SWMGT_ResourceHolder_t swmgt;
		PRACT_ResourceHolder_t pract;
		DTMON_ResourceHolder_t dtmon;

		uint8_t reserve[32];/*to add more param reduce this, thus no need to do backward compatible thing. remember to set the default value after config*/
	}lwm2m;

	//uint8_t reserve[512];/*to add more param reduce this, thus no need to do backward compatible thing. remember to set the default value after config*/
}Nbiot_t;

typedef struct
{
	/*TODO: rearrange this form least frequently changed/added. i.e nbiot|wmbus last*/
	Flash_t flash;
	System_t system;
	FAILSAFE_t failsafe;
	DIAG_t diagnostic;
	PULSER_t pulser;
	LOG_t log;
	Nbiot_t nbiot;
	SENSOR_t sensors;
	ALARM_t alarm;
}Config_t;

extern Config_t config;

uint32_t CFG_GetChecksum(uint8_t *_ptr, uint32_t _length);
uint32_t CFG_GetFWUChecksum(uint16_t _crc, uint8_t *_buf, uint32_t _len); /*TODO: change this to hardware checksum(faster)*/
ErrorStatus CFG_ReadSingleStruct(uint8_t *_struct, uint16_t _length, uint32_t _address);
ErrorStatus CFG_WriteProgram(uint32_t _address, uint8_t *_writeBuffer, uint16_t _length);
ErrorStatus CFG_ErasePartition(CFG_FlashPartition_t _partition);
bool CFG_IsInPartition(CFG_FlashPartition_t _partition, uint32_t _startAddress, uint16_t _length);
ErrorStatus CFG_Store(Config_t *_cfg);
ErrorStatus CFG_Load(Config_t *_cfg);
ErrorStatus CFG_LoadSystem(Config_t *_cfg);
void CFG_TLVRequest(TLV_t *_tlv);

#endif /* INC_CONFIGURATION_H_ */
