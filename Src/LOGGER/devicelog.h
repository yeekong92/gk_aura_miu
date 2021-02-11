/*
 * meterlog.h
 *
 *  Created on: 13 Jan 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#ifndef LOGGER_DEVICELOG_H_
#define LOGGER_DEVICELOG_H_

#include "main.h"
#include "m95m01.h"
#include "rtc.h"

/*NOTE: Bare in mind our strategy of implementing eeprom is to write page by page basis, cos page write(256 bytes) is equal to byte write which is 5ms.
 * Thus, before writing to eeprom, the logger(both Meter/Radio logs) has to accumulate 256 bytes in RAM first.
 * As a result, log size has to be divisible by 256(1, 2, 4, 8, 16, 32, 64, 128, 256)*/

typedef struct
{
	uint32_t nextTick;
	uint32_t currentEEPROMAddress;
	uint32_t logsInEEPROMFloorIndex;
	uint32_t logsInEEPROMCeilingIndex;
	uint32_t logCount;
	uint32_t periodicLogCount;
	uint32_t tamperLogCount;
}DEVICELOG_Rte_t;

typedef struct __attribute__((aligned(4)))
{
	uint8_t hours;
	uint8_t minutes;
	uint8_t seconds;
	uint8_t date;
	uint8_t month;
	uint8_t year;
	float meterReading;/*liter*/
	float backflowReading;/*liter*/
	uint8_t tamperCount;
	uint8_t magnetTamperCount;
	uint8_t positionX;
	uint8_t positionY;
	uint8_t positionZ;
	uint16_t IntVoltage;/*milivolt*/
	uint8_t IntTemperature;/*celcius*/
	uint16_t ExtVoltage;/*milivolt*/
	uint8_t ExtTemperature;/*celcius*/
	uint32_t cellCapacity;/*Ah unit*/
	uint32_t aveCurrent;/*uA*/
//	uint8_t hours;
//	uint8_t minutes;
//	uint8_t seconds;
//	uint8_t date;
//	uint8_t month;
//	uint8_t year;
//	uint8_t meterReading[4];
//	uint8_t statusCode;
//	uint8_t reserved;
//	uint8_t adcVoltage[4];
} DEVICELOG_Log_t;

#define DEVICELOG_CFG_EEPROM_TIMEOUT 		1000

#define DEVICELOG_CFG_MAX_RETRY_COUNT		0x03 /*try 3 times*/
#define DEVICELOG_CFG_WRITE_BUFF_SIZE		(1* sizeof(DEVICELOG_Log_t))
#define DEVICELOG_CFG_MAX_LOGS_IN_EEPROM	(M95M01_CFG_PARTITION_1_SIZE/ sizeof(DEVICELOG_Log_t))

void DEVICELOG_AppWrite_Callback(void);
ErrorStatus DEVICELOG_WriteLog(M95M01_Transaction_t *_trx, DEVICELOG_Log_t _log);
ErrorStatus DEVICELOG_WriteLogs(M95M01_Transaction_t *_trx, DEVICELOG_Log_t _log[], uint16_t _logCount);
ErrorStatus DEVICELOG_ReadLogs(M95M01_Transaction_t *_trx, uint32_t _logIndex, uint32_t _logCount, DEVICELOG_Log_t *_logBuf);
void DEVICELOG_EnablePeriodicLog(bool _enable);
void DEVICELOG_EnableTamperLog(bool _enable);
void DEVICELOG_StartLog(RTC_TickType_t _tickType, uint32_t _tickSize, RTC_AlarmStartMarker_t _startTime);
void DEVICELOG_Init(void);
void DEVICELOG_Task(void);
uint8_t DEVICELOG_TaskState(void);

#endif /* LOGGER_DEVICELOG_H_ */
