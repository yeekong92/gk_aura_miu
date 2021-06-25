   /*
 * configuration.h
 *
 *  Created on: 28 Dec 2020
 *      Author: muhammad.ahmad@georgekent.net
 */

#ifndef INC_CONFIGURATION_H_
#define INC_CONFIGURATION_H_

#include "main.h"
#include "pulsecntr.h"
#include "devicelog.h"
#include "radiolog.h"
#include "bc66link.h"
#include "sensor.h"
#include "ipsoobject.h"
#include "lwobject.h"
#include "gkcoap.h"

#define CFG_MCU_FLASH_SIZE				(FLASH_BANK_SIZE)/*256K bytes, 127 pages*/
#define CFG_CONFIG_SECTOR_SIZE			(4* FLASH_PAGE_SIZE)/*8192 bytes, 4 pages*///(2* FLASH_PAGE_SIZE)/*4096 bytes, 2 pages*/
#define CFG_PROGRAM_SECTOR_SIZE			((CFG_MCU_FLASH_SIZE- CFG_CONFIG_SECTOR_SIZE)/ 2)
#define CFG_PROGRAM_SECTOR_1_ADDR  		(FLASH_BASE)/*start of flash address*/	 				/*ORIGIN = 0x8000000, LENGTH = 124K*/
#define CFG_PROGRAM_SECTOR_2_ADDR 		(CFG_PROGRAM_SECTOR_1_ADDR+ CFG_PROGRAM_SECTOR_SIZE)	/*ORIGIN = 0x801F000, LENGTH = 124K*/
#define CFG_CONFIG_SECTOR_ADDR			(CFG_PROGRAM_SECTOR_2_ADDR+ CFG_PROGRAM_SECTOR_SIZE)

#define CFG_FW_VERSION_LEN				35
#define CFG_HW_VERSION_LEN				35
#define CFG_MFC_DATE_LEN				8 /*yyyyddmm*/
#define CFG_SERIAL_NO_LEN				35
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

#define CFG_RF_UID_LEN					8

#define UNINIT_STRING 					""
#define EMPTY_STRING 					""

typedef enum
{
	CFG_TRANSMISSION_NBIOT,
	CFG_TRANSMISSION_WMBUS
}CFG_Transmission_Type_t;

typedef struct __attribute__((aligned(8)))
{
	uint32_t checksum;
	uint16_t configVersion;

	/*operational parameters*/
	uint32_t mcuFrequency;
	CFG_Transmission_Type_t transmissionType;
	bool PVDEnabled;
	uint8_t PVDLevel;
	bool BOREnabled;
	uint8_t BORLevel;

	uint32_t programStartAddress;/*indicate which sector should we run the mcu program from*/
	uint32_t programLength;
	uint32_t programChecksum;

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
	uint8_t key0[16];
	uint8_t key1[16];/*key 0 is master key to read other key*/
	uint8_t key2[16];
	uint8_t key3[16];

	struct
	{
		uint8_t currentSector;
		bool powerEnabled;
		bool inhibitStopMode;
		bool isRebooting;
		bool isNFCEHMode;
		uint8_t reserve[32];
	}status;

	/*reserve*/
	uint8_t reserve[128];/*to add more param reduce this, thus no need to do backward compatible thing. remember to set the default value after config*/
}System_t;

typedef struct __attribute__((aligned(8)))
{
	uint32_t checksum;

	/*pcb/electronics/meter info*/
	char fwVersion[CFG_FW_VERSION_LEN+ 1];
	char hwVersion[CFG_HW_VERSION_LEN+ 1];
	char mfcDate[CFG_MFC_DATE_LEN+ 1];
	char serialNo[CFG_SERIAL_NO_LEN+ 1];
	char name[CFG_NAME_LEN+ 1];
	char address[CFG_ADDRESS_LEN+ 1];
	char note[CFG_NOTE_LEN+ 1];
	char meterSerialNo[CFG_SERIAL_NO_LEN+ 1];
	uint32_t meterModel;
	float initialMeterReading;
	uint32_t initialPulseReading;
	float latitude;
	float longitude;

	/*nbiot info*/
	char imei[CFG_NBIOT_IMEI_LEN+ 1];
	char imsi[CFG_NBIOT_IMSI_LEN+ 1];
	char iccid[CFG_NBIOT_ICCID_LEN+ 1];
	char pdpAddress[CFG_NBIOT_PDP_ADDR_LEN+ 1];
	char apn[CFG_NBIOT_APN_LEN+ 1];
	char coapIP[CFG_NBIOT_IP_LEN+ 1];
	char coapPort[CFG_NBIOT_PORT_LEN+ 1];
	char coapIP2[CFG_NBIOT_IP_LEN+ 1];
	char coapPort2[CFG_NBIOT_PORT_LEN+ 1];
	char coapURI[CFG_NBIOT_URI_LEN+ 1];
	char uid[CFG_RF_UID_LEN+ 1];

	/*reserve*/
	uint8_t reserve[128];/*to add more param reduce this, thus no need to do backward compatible thing. remember to set the default value after config*/
}Info_t;

typedef struct __attribute__((aligned(8)))
{
	uint32_t checksum;

	uint32_t enableMask;
	uint32_t minADCSensorsBackOffPeriod;/*miminum time between consecutive adc scanning(to mimimize power consumption) in milisecond*/
	uint8_t acceleroRWRegisters[23];
	uint8_t acceleroMode;
	bool useAcceleroTempSensor;
	int8_t temperatureOffset;

	//SENSOR_Object_t obj[SENSOR_OBJ_MAX];
	SENSOR_Alarm_Object_t alarm[SENSOR_ALARM_MAX];

	struct
	{
		float RSense;/*in ohm*/
		float designCapacity;/*in Ah*/
		float lowThreshold;
		float lowDebounce;
	}battery;

	struct
	{
		uint32_t samplingPeriod_s;
		float burstThreshold_m3;/*in m3*/
		uint32_t burstSamplingInterval_s;/*in seconds*/
		uint32_t noConsumpSamplingInterval_s;/*in seconds*/
		float leakageThreshold_m3;/*in m3*/
		uint32_t leakageSamplingInterval_s;/*in seconds*/
		uint32_t backflowThreshold;
		struct
		{
			float rate;
			float slowRate;
			float minRate;
			float maxRate;
			int32_t backwardPulse;
		}status;
	}flow;

	struct
	{
		uint8_t intArmedThreshold;//0x3E/*80 degree*//*region of which 6D interrupt is generated*/
		uint8_t intDisarmedThreshold;/*30 degree*//*clearance from threshold of which 6d interrupt of the axis need to be disabled*/
	}position;

	uint8_t reserve[128];/*to add more param reduce this, thus no need to do backward compatible thing. remember to set the default value after config*/
}Sensors_t;

typedef struct __attribute__((aligned(8)))
{
	uint32_t checksum;
	PULSECNTR_Mode_t mode;
	int32_t offsetPulse;
	int32_t lastPulse;
	float literPerPulse;
	bool contextSaved;

	bool enableErrorPatternCheck;
	uint16_t errorPatternConfirmationCount;
	uint32_t errorPatternCount;
	bool errorPatternCompensationStarted;
	uint8_t errorPatternState;
	int32_t errorPatternPreviousPulse;
	bool errorPatternJustStarted;
	bool useCompensatedValue;

	/*reserve*/
	uint8_t reserve[128];/*to add more param reduce this, thus no need to do backward compatible thing. remember to set the default value after config*/
}PulseCntr_t;

typedef struct __attribute__((aligned(8)))
{
	uint32_t checksum;

	struct
	{
		bool contextSaved;
		bool logConfigured;
		bool deviceLogEnabled;
		bool tamperLogEnabled;
		RTC_TickType_t tickType;
		RTC_AlarmStartMarker_t startMarker;
		DEVICELOG_StartType_t startType;
		uint32_t tickSize;
		uint8_t reserve[32];

		struct {
			uint32_t nextTick;
			uint32_t currentEEPROMAddress;
			uint32_t logsInEEPROMFloorIndex;
			uint32_t logsInEEPROMCeilingIndex;
			uint32_t logCount;
			uint32_t periodicLogCount;
			uint32_t tamperLogCount;
			uint8_t reserve[32];
		}status;
	}device;

	struct
	{
		bool contextSaved;
		bool logEnabled;
		uint8_t reserve[32];
		struct
		{
			uint32_t currentEEPROMAddress;
			uint32_t logsInEEPROMFloorIndex;
			uint32_t logsInEEPROMCeilingIndex;
			uint32_t logCount;
			uint8_t reserve[32];
		}status;
	}radio;

	/*reserve*/
	uint8_t reserve[128];/*to add more param reduce this, thus no need to do backward compatible thing. remember to set the default value after config*/
}Log_t;

typedef struct __attribute__((aligned(8)))
{
	uint32_t checksum;
	bool fwUModeActive;

	uint32_t activeTime;
	uint32_t periodicTau;
	uint32_t edrx;
	uint32_t pagingTime;
	uint16_t delayBetweenCSQ_s;
	uint16_t maximumCSQRetry;
	uint32_t restartDelay_ms;
	uint32_t attachBackoff_ms;
	uint8_t reserve[32];/*to add more param reduce this, thus no need to do backward compatible thing. remember to set the default value after config*/

	struct
	{
		uint32_t activeTime;
		uint32_t periodicTau;
		uint32_t edrx;
		uint32_t pagingTime;
		uint32_t transmitAttempted;/*to calculate power consumption*/
		uint32_t transmitFailed;/*to calculate power consumption*/
		uint32_t attachCount;
		uint32_t disattachCount;
		uint16_t maxUnknwonFailureAllowed;
		uint32_t simNotDetectedCount;
		uint8_t reserve[32];/*to add more param reduce this, thus no need to do backward compatible thing. remember to set the default value after config*/
	}status;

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

		struct{
			uint8_t reserve[32];/*to add more param reduce this, thus no need to do backward compatible thing. remember to set the default value after config*/
		}status;
	}gkcoap;

	struct
	{
		bool enabled;
		uint8_t reserve[512];/*to add more param reduce this, thus no need to do backward compatible thing. remember to set the default value after config*/
		struct{
			uint8_t reserve[32];/*to add more param reduce this, thus no need to do backward compatible thing. remember to set the default value after config*/
		}status;
	}dlms;

	struct
	{
		bool enabled;
		bool enableBootstrap;
		char serverIP[150];/*max 150 bytes*/
		uint16_t serverPort;
		uint8_t endpointName[150];/*max 150 bytes*/
		uint16_t lifetime;
		BC66LINK_LWM2M_Security_Mode_t securityMode;
		uint8_t pskId[150];/*max 150 bytes*/
		uint8_t psk[256];/*max 256 bytes, must be even and hex string*/

		IPSOOBJ_Object_t obj[IPSOOBJ_TYPE_MAX];
		LWOBJ_Obj_t lwObj[LWOBJ_OBJ_NAME_MAX];

		uint8_t reserve[32];/*to add more param reduce this, thus no need to do backward compatible thing. remember to set the default value after config*/

		struct{
			uint8_t reserve[32];/*to add more param reduce this, thus no need to do backward compatible thing. remember to set the default value after config*/
		}status;
	}lwm2m;

}Nbiot_t;

typedef struct __attribute__((aligned(8)))
{
	uint32_t checksum;
	uint16_t mcuHardfaultRebootCount;
	uint16_t mcuFailsafeRebootCount;
	uint16_t mcuShutdownCount;
	uint16_t mcuRebootCount;
	uint16_t vRefDippedCount;
	uint16_t nbiotSelfResetCount;
	uint16_t mcuPVDRebootCount;
	uint16_t mcuBORCount;
	/*reserve*/
	uint8_t reserve[128];/*to add more param reduce this, thus no need to do backward compatible thing. remember to set the default value after config*/
}Diagnostic_t;

typedef struct __attribute__((aligned(8)))
{
	uint32_t checksum;
	/*reserve*/
	uint8_t reserve[128];/*to add more param reduce this, thus no need to do backward compatible thing. remember to set the default value after config*/
}Failsafe_t;

typedef struct
{
	System_t system;
	Info_t info;
	Log_t log;
	Nbiot_t nbiot;
	PulseCntr_t pulseCntr;
	Sensors_t sensors;
	Diagnostic_t diagnostic;
	Failsafe_t failsafe;
}Config_t;

extern Config_t config;

uint32_t CFG_GetChecksum(uint8_t *_ptr, uint32_t _length);
uint32_t CFG_GetFWUChecksum(uint16_t _crc, uint8_t *_buf, uint32_t _len); /*TODO: change this to hardware checksum(faster)*/
ErrorStatus CFG_WriteProgram(uint32_t _address, uint8_t *_writeBuffer, uint16_t _length);
ErrorStatus CFG_EraseConfigSector(void);
ErrorStatus CFG_EraseProgramSector(uint32_t _sectorStartAddress);
ErrorStatus CFG_Store(Config_t *_cfg);
ErrorStatus CFG_Load(Config_t *_cfg);
ErrorStatus CFG_LoadSystem(Config_t *_cfg);

#endif /* INC_CONFIGURATION_H_ */
