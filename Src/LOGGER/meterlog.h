/*
 * meterlog.h
 *
 *  Created on: 13 Jan 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#ifndef LOGGER_METERLOG_H_
#define LOGGER_METERLOG_H_

#include "main.h"
#include "m95m01.h"
#include "rtc.h"

/*NOTE: Bare in mind our strategy of implementing eeprom is to write page by page basis, cos page write(256 bytes) is equal to byte write which is 5ms.
 * Thus, before writing to eeprom, the logger(both Meter/Radio logs) has to accumulate 256 bytes in RAM first.
 * As a result, log size has to be divisible by 256(1, 2, 4, 8, 16, 32, 64, 128, 256)*/
typedef struct __attribute__((aligned(4)))
{
//	uint8_t hours;
//	uint8_t minutes;
//	uint8_t seconds;
//	uint8_t date;
//	uint8_t month;
//	uint8_t year;
//	float meterReading;/*liter*/
//	float backflowReading;/*liter*/
//	uint8_t temperature;/*celcius*/
//	uint16_t voltage;/*milivolt*/
//	uint32_t coulomb;
//	uint8_t tamper;
//	uint8_t magnetTamper;
//	uint8_t positionX;
//	uint8_t positionY;
//	uint8_t positionZ;
	uint8_t hours;
	uint8_t minutes;
	uint8_t seconds;
	uint8_t date;
	uint8_t month;
	uint8_t year;
	uint8_t meterReading[4];
	uint8_t statusCode;
	uint8_t reserved;
	uint8_t adcVoltage[4];
} METERLOG_LogTypeDef;

#define METERLOG_CFG_EEPROM_TIMEOUT 1000

#define METERLOG_CFG_MAX_LOGS_IN_RAM  		1//(M95M01_CFG_PAGE_SIZE/ sizeof(METERLOG_LogTypeDef)) /*for now calculate in such away that total bytes not exceed 256*/
#define METERLOG_CFG_MAX_LOGS_IN_RAM_SIZE	(METERLOG_CFG_MAX_LOGS_IN_RAM* sizeof(METERLOG_LogTypeDef))
#define METERLOG_CFG_MAX_LOGS_IN_EEPROM		(M95M01_CFG_PARTITION_1_SIZE/ sizeof(METERLOG_LogTypeDef))

void METERLOG_Construct(METERLOG_LogTypeDef *_log);
void METERLOG_Write(METERLOG_LogTypeDef _log);
void METERLOG_ReadLog(uint32_t _logIndex, uint32_t _logCount, METERLOG_LogTypeDef *_logBuf);

#endif /* LOGGER_METERLOG_H_ */
