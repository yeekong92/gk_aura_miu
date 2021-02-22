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

#define CFG_MCU_FLASH_SIZE				(FLASH_BANK_SIZE)/*256K bytes, 127 pages*/
#define CFG_CONFIG_SECTOR_SIZE			(2* FLASH_PAGE_SIZE)/*4096 bytes, 2 pages*/
#define CFG_PROGRAM_SECTOR_SIZE			((CFG_MCU_FLASH_SIZE- CFG_CONFIG_SECTOR_SIZE)/ 2)
#define CFG_PROGRAM_SECTOR_1_ADDR  		(FLASH_BASE)/*start of flash address*/	 				/*ORIGIN = 0x8000000, LENGTH = 126K*/
#define CFG_PROGRAM_SECTOR_2_ADDR 		(CFG_PROGRAM_SECTOR_1_ADDR+ CFG_PROGRAM_SECTOR_SIZE)	/*ORIGIN = 0x801F800, LENGTH = 126K*/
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

typedef struct __attribute__((aligned(8)))
{
	uint32_t checksum;
	uint16_t configVersion;
	/*operational parameters*/
	uint32_t programStartAddress;/*indicate which sector should we run the mcu program from*/
	uint32_t programLength;
	uint32_t programChecksum;
	bool inhibitStopMode;
	bool isReboot;
	bool powerEnabled;
	bool isNFCEHMode;
	/*encryption keys*/
	uint8_t key0[16];
	uint8_t key1[16];/*key 0 is master key to read other key*/
	uint8_t key2[16];
	uint8_t key3[16];
	/*default date and time*/
	uint8_t hours;
	uint8_t minutes;
	uint8_t seconds;
	uint8_t day;
	uint8_t month;
	uint8_t year;
	/*reserve*/
	uint8_t reserve[64];/*to add more param reduce this, thus no need to do backward compatible thing. remember to set the default value after config*/
}System_t;

typedef struct __attribute__((aligned(8)))
{
	/*+1 byte null terminator fro string*/
	uint32_t checksum;
	/*pcb/electronics info*/
	char fwVersion[CFG_FW_VERSION_LEN+ 1];
	char hwVersion[CFG_HW_VERSION_LEN+ 1];
	char mfcDate[CFG_MFC_DATE_LEN+ 1];
	char serialNo[CFG_SERIAL_NO_LEN+ 1];
	char name[CFG_NAME_LEN+ 1];
	char address[CFG_ADDRESS_LEN+ 1];
	char ndefUrl[CFG_NDEF_URL_LEN+ 1];
	char note[CFG_NOTE_LEN+ 1];
	/*mechanical meter info*/
	char meterSerialNo[CFG_SERIAL_NO_LEN+ 1];
	/*nbiot info*/
	char imei[CFG_NBIOT_IMEI_LEN+ 1];
	char imsi[CFG_NBIOT_IMSI_LEN+ 1];
	char iccid[CFG_NBIOT_ICCID_LEN+ 1];
	char pdpAddress[CFG_NBIOT_PDP_ADDR_LEN+ 1];
	char cdpIP[CFG_NBIOT_IP_LEN+ 1];
	char coapIP[CFG_NBIOT_IP_LEN+ 1];
	char coapPort[CFG_NBIOT_PORT_LEN+ 1];
	char coapRegisterURI[CFG_NBIOT_URI_LEN+ 1];
	char coapReportingURI[CFG_NBIOT_URI_LEN+ 1];
	char coapFOTAURI[CFG_NBIOT_URI_LEN+ 1];
	char apn[CFG_NBIOT_APN_LEN+ 1];
	char coapIP2[CFG_NBIOT_IP_LEN+ 1];
	char coapPort2[CFG_NBIOT_PORT_LEN+ 1];
	char coapKeyExchangeURI[CFG_NBIOT_URI_LEN+ 1];
	char coapMsgReplyURI[CFG_NBIOT_URI_LEN+ 1];
	/*wmbus*/
	char uid[CFG_RF_UID_LEN+ 1];
	/*other info*/
	float latitude;
	float longitude;
	uint32_t meterModel;
	float initialMeterReading;
	uint32_t initialPulseReading;
	/*reserve*/
	uint8_t reserve[128];/*to add more param reduce this, thus no need to do backward compatible thing. remember to set the default value after config*/
}Info_t;

typedef struct __attribute__((aligned(8)))
{
	uint32_t checksum;
	float lowVBattThreshold;
	uint8_t statusEnabledMask;
	uint32_t minADCSensorsBackOffPeriod;/*miminum time between consecutive adc scanning(to mimimize power consumption) in milisecond*/
	uint16_t lowVBattDebounceValue;/*basically times minADCSensorsBackOffPeriod*/
	uint8_t acceleroRWRegisters[23];
	uint16_t tiltAutoClearBackOffPeriod;/*in 15 min interval*/
	uint16_t magnetAutoClearBackOffPeriod;/*in 15 min interval*/
	uint16_t backFlowAutoClearBackOffPeriod;/*in 15 min interval*/
	uint16_t lowBattAutoClearBackOffPeriod;/*in 15 min interval*/
	uint16_t tamperAutoClearBackOffPeriod;/*in 15 min interval*/
	uint16_t burstAutoClearBackOffPeriod;/*in 15 min interval*/
	uint16_t noConsumptionAutoClearBackOffPeriod;/*in 15 min interval*/
	uint16_t leakageAutoClearBackOffPeriod;/*in 15 min interval*/
	uint8_t acceleroMode;
	bool useAcceleroTempSensor;
	int8_t temperatureOffset;
	uint8_t accelero6DThreshold;/*region of which 6D interrupt is generated*/
	uint8_t accelero6DThresClearance;/*clearance from threshold of which 6d interrupt of the axis need to be disabled*/
	struct
	{
		float RSense;/*in ohm*/
		float designCapacity;/*in Ah*/
	}battery;
	struct
	{
		float burstThreshold;/*in m3*/
		uint32_t burstSamplingInterval;/*in seconds*/
		uint32_t noConsumpSamplingInterval;/*in seconds*/
		float leakageThreshold;/*in m3*/
		uint32_t leakageSamplingInterval;/*in seconds*/
		uint32_t backflowThreshold;
		float rate;
		float slowRate;
		uint32_t rateSeconds;
		float minRate;
		float maxRate;
		int32_t backwardPulse;
	}pipe;
	uint8_t reserve[20];/*to add more param reduce this, thus no need to do backward compatible thing. remember to set the default value after config*/
}Sensors_t;

typedef struct __attribute__((aligned(8)))
{
	uint32_t checksum;
	PULSECNTR_Mode_t mode;
	int32_t offsetPulse;
	int32_t lastPulse;
	float literPerPulse;
	bool contextSaved;
	/*reserve*/
	uint8_t reserve[64];/*to add more param reduce this, thus no need to do backward compatible thing. remember to set the default value after config*/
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
		RTC_AlarmStartMarker_t tickMarker;
		uint32_t tickSize;
		DEVICELOG_Rte_t rte;
	}device;

	struct
	{
		bool contextSaved;
		bool logEnabled;
		struct
		{
			uint32_t currentEEPROMAddress;
			uint32_t logsInEEPROMFloorIndex;
			uint32_t logsInEEPROMCeilingIndex;
			uint32_t logCount;
		}rte;
	}radio;

	/*reserve*/
	uint8_t reserve[64];/*to add more param reduce this, thus no need to do backward compatible thing. remember to set the default value after config*/
}Log_t;

typedef struct __attribute__((aligned(8)))
{
	uint32_t checksum;
	uint32_t transmissionTickValue;
	uint32_t nextTransmissionTick;
	uint32_t transmitIndex;
	uint32_t transmittedLogs;
	uint16_t transmissionTimeout;
	uint32_t transmitAttempted;/*to calculate power consumption*/
	uint32_t transmitFailed;/*to calculate power consumption*/
	uint32_t activeTime;
	uint32_t periodicTau;
	uint32_t edrx;
	uint32_t pagingTime;
	uint8_t activeIPPortSet;
	uint32_t attachBackoffPeriod;/*in minutes*/
	uint32_t radioTxTimeOffset;
	uint32_t radioRxTimeOffset;
	uint32_t blerTotalTxBytesOffset;
	uint32_t blerTotalRxBytesOffset;
	uint32_t blerTotalTxBlocksOffset;
	uint32_t blerTotalRxBlocksOffset;
	uint32_t blerTotalRtxBlocksOffset;
	uint32_t blerTotalAckNackRxOffset;
	bool contextSaved;
	bool useStartTime;
	uint32_t startTime;
	uint32_t idlePeriod;/*in minutes*/
	uint8_t packetType;
	uint32_t attachCount;
	uint32_t disattachCount;
	bool transmitAdHocMeterAlarm;/*immedietly send report when alarm detected*/
	uint32_t minRetryDelay;
	uint32_t maxRetryDelay;
	bool waitCereg2;
	bool waitCereg4;
	uint16_t lateReplyTimeout;
	uint16_t maximumCSQRetry;
	uint16_t delayBetweenCSQ;
	uint16_t rrcDroppedDelay;
	/*reserve*/

	struct
	{
		bool enableBootstrap;
		uint8_t serverIP[150];/*max 150 bytes*/
		uint16_t port;
		uint8_t endpointName[150];/*max 150 bytes*/
		uint16_t lifetime;
		BC66LINK_LWM2M_Security_Mode_t securityMode;
		uint8_t pskId[150];/*max 150 bytes*/
		uint8_t psk[256];/*max 256 bytes, must be even and hex string*/
	}lwm2m;

	uint8_t reserve[64];/*to add more param reduce this, thus no need to do backward compatible thing. remember to set the default value after config*/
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
	/*reserve*/
	uint8_t reserve[64];/*to add more param reduce this, thus no need to do backward compatible thing. remember to set the default value after config*/
}Diagnostic_t;

typedef struct __attribute__((aligned(8)))
{
	uint32_t checksum;
	/*reserve*/
	uint8_t reserve[64];/*to add more param reduce this, thus no need to do backward compatible thing. remember to set the default value after config*/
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
ErrorStatus CFG_WriteProgram(uint32_t _address, uint8_t *_writeBuffer, uint16_t _length);
ErrorStatus CFG_EraseConfigSector(void);
ErrorStatus CFG_EraseProgramSector(uint8_t _sectorNo);
ErrorStatus CFG_Store(Config_t *_cfg);
ErrorStatus CFG_Load(Config_t *_cfg);
ErrorStatus CFG_LoadSystem(Config_t *_cfg);

#endif /* INC_CONFIGURATION_H_ */
