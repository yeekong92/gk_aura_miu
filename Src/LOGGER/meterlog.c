/*
 * meterlog.c
 *
 *  Created on: 13 Jan 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#include "common.h"
#include "meterlog.h"
#include "sensor.h"
#include "pulsecntr.h"

static __IO uint8_t 				pucEEPROMBuf[METERLOG_CFG_MAX_LOGS_IN_RAM_SIZE];/*Logs are stored in RAM for faster access. When overflowed logs are pushed to EEPROM*/
static __IO METERLOG_LogTypeDef 	*ulLogsInRAM= (METERLOG_LogTypeDef*)pucEEPROMBuf;

void METERLOG_Construct(METERLOG_LogTypeDef *_log)
{
	UTILI_WaitRTCSync();/*wait for sync*/
	_log->hours= 	LL_RTC_TIME_GetHour(RTC);/* 5 bit */
	_log->minutes= 	LL_RTC_TIME_GetMinute(RTC);/* 6 bit */
	_log->seconds= 	LL_RTC_TIME_GetSecond(RTC);/* 6 bit */
	_log->date= 	LL_RTC_DATE_GetDay(RTC);/* 5 bit */
	_log->month= 	LL_RTC_DATE_GetMonth(RTC);/* 4 bit */
	_log->year= 	LL_RTC_DATE_GetYear(RTC);/* 7 bit (0-99years) */
//	_log->meterReading= PULSECNTR_Value();
//	_log->backflowReading= PULSECNTR_BackflowValue();
//	_log->temperature= SENSOR_GetValue(Temperature);
//	_log->voltage= SENSOR_GetValue(BatteryVoltage);
//	_log->coulomb= SENSOR_GetValue(CoulombCounter);
//	_log->tamper= (SENSOR_GetValue(Tamper)> 0xFF? 0xFF: SENSOR_GetValue(Tamper));
//	_log->magnetTamper= (SENSOR_GetValue(MagnetTamper)> 0xFF? 0xFF: SENSOR_GetValue(MagnetTamper));
//	_log->positionX= SENSOR_GetValue(PositionX);
//	_log->positionY= SENSOR_GetValue(PositionY);
//	_log->positionZ= SENSOR_GetValue(PositionZ);
}

void METERLOG_Write(METERLOG_LogTypeDef _log)
{
	ulLogsInRAM[config.log.meter.logsInRamCount++]= _log;
	if(METERLOG_CFG_MAX_LOGS_IN_RAM== config.log.meter.logsInRamCount)
	{
		/* flush the logs into eeprom*/
		M95M01_WriteTask(
	    		M95M01_PARTITION_METERLOG,
				(uint8_t*)pucEEPROMBuf, (uint16_t)METERLOG_CFG_MAX_LOGS_IN_RAM_SIZE, config.log.meter.currentEEPROMAddress, METERLOG_CFG_EEPROM_TIMEOUT);
        config.log.meter.logsInEEPROMCeilingIndex+= METERLOG_CFG_MAX_LOGS_IN_RAM;//(EEPROM_PAGE_SIZE/ sizeof(METER_LOG_LogTypeDef));
        config.log.meter.logsInEEPROMFloorIndex= ((config.log.meter.logsInEEPROMCeilingIndex> METERLOG_CFG_MAX_LOGS_IN_EEPROM)? config.log.meter.logsInEEPROMCeilingIndex- METERLOG_CFG_MAX_LOGS_IN_EEPROM: 0);
        config.log.meter.currentEEPROMAddress= (config.log.meter.currentEEPROMAddress+ METERLOG_CFG_MAX_LOGS_IN_RAM_SIZE); /*overflow is automatically rollover in eeprom job*/
        config.log.meter.logsInRamCount= 0;
	}
}

void METERLOG_ReadLog(uint32_t _logIndex, uint32_t _logCount, METERLOG_LogTypeDef *_logBuf)
{
	if(_logIndex>= config.log.meter.logsInEEPROMCeilingIndex)/* logs still in RAM */
	{
		for(int i= 0; i< _logCount; i++)
		{
			_logBuf[i]= ulLogsInRAM[(_logIndex- config.log.meter.logsInEEPROMCeilingIndex)+ i];
		}
	}
	else /* some logs already in EEPROM */
	{
		uint32_t _noOfLogsInRAM= 0;
		uint32_t _index= 0;
		if((_logIndex+ _logCount)> config.log.meter.logsInEEPROMCeilingIndex)/* this logs portion is still in RAM */
		{
			_noOfLogsInRAM= ((_logIndex+ _logCount)- config.log.meter.logsInEEPROMCeilingIndex);
			_index= _logCount- _noOfLogsInRAM;
			for(int i= 0; i< _noOfLogsInRAM; i++)
			{
				_logBuf[i+ _index]= ulLogsInRAM[i];
			}
		}

		/* fetch the logs from eeprom*/
		M95M01_ReadTask(
				M95M01_PARTITION_METERLOG,
        		(uint8_t *) _logBuf,
				(_logCount- _noOfLogsInRAM)* sizeof(METERLOG_LogTypeDef),
				(_logIndex* sizeof(METERLOG_LogTypeDef)), /*overflow is automatically rollover in eeprom job*/
				METERLOG_CFG_EEPROM_TIMEOUT);//TODO: scrutinize this timeout value
	}
}
