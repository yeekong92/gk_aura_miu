/*
 * meterlog.c
 *
 *  Created on: 13 Jan 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#include "common.h"
#include "devicelog.h"
#include "sensor.h"
#include "pulsecntr.h"

static __IO uint8_t 				pucEEPROMBuf[DEVICELOG_CFG_MAX_LOGS_IN_RAM_SIZE];/*Logs are stored in RAM for faster access. When overflowed logs are pushed to EEPROM*/
static __IO DEVICELOG_Log_t 	*ulLogsInRAM= (DEVICELOG_Log_t*)pucEEPROMBuf;

void DEVICELOG_Construct(DEVICELOG_Log_t *_log)
{
	RTC_DateTime_GetBCD(
			&(_log->date),/* 5 bit */
			&(_log->month),/* 4 bit */
			&(_log->year),/* 7 bit (0-99years) */
			&(_log->hours),/* 5 bit */
			&(_log->minutes),/* 6 bit */
			&(_log->seconds)/* 6 bit */
			);
	_log->meterReading= PULSECNTR_ValueInLiter();
	_log->backflowReading= PULSECNTR_BackflowValueInLiter();
	_log->tamperCount= (SENSOR_GetValue(TamperCount)> 0xFF? 0xFF: SENSOR_GetValue(TamperCount));
	_log->magnetTamperCount= (SENSOR_GetValue(MagnetTamperCount)> 0xFF? 0xFF: SENSOR_GetValue(MagnetTamperCount));
	_log->IntVoltage= SENSOR_GetValue(IntVoltage);
	_log->IntTemperature= SENSOR_GetValue(IntTemperature);
	_log->cellCapacity= SENSOR_GetValue(CellCapacity);
	_log->aveCurrent= SENSOR_GetValue(AveCurrent);
	_log->positionX= SENSOR_GetValue(PositionX);
	_log->positionY= SENSOR_GetValue(PositionY);
	_log->positionZ= SENSOR_GetValue(PositionZ);
}

void DEVICELOG_Write(DEVICELOG_Log_t _log)
{
	ulLogsInRAM[config.log.device.logsInRamCount++]= _log;
	if(DEVICELOG_CFG_MAX_LOGS_IN_RAM== config.log.device.logsInRamCount)
	{
		/* flush the logs into eeprom*/
		M95M01_WriteTask(
	    		M95M01_PARTITION_METERLOG,
				(uint8_t*)pucEEPROMBuf, (uint16_t)DEVICELOG_CFG_MAX_LOGS_IN_RAM_SIZE, config.log.device.currentEEPROMAddress, DEVICELOG_CFG_EEPROM_TIMEOUT);
        config.log.device.logsInEEPROMCeilingIndex+= DEVICELOG_CFG_MAX_LOGS_IN_RAM;//(EEPROM_PAGE_SIZE/ sizeof(METER_LOG_Log_t));
        config.log.device.logsInEEPROMFloorIndex= ((config.log.device.logsInEEPROMCeilingIndex> DEVICELOG_CFG_MAX_LOGS_IN_EEPROM)? config.log.device.logsInEEPROMCeilingIndex- DEVICELOG_CFG_MAX_LOGS_IN_EEPROM: 0);
        config.log.device.currentEEPROMAddress= (config.log.device.currentEEPROMAddress+ DEVICELOG_CFG_MAX_LOGS_IN_RAM_SIZE); /*overflow is automatically rollover in eeprom job*/
        config.log.device.logsInRamCount= 0;
	}
}

void DEVICELOG_ReadLog(uint32_t _logIndex, uint32_t _logCount, DEVICELOG_Log_t *_logBuf)
{
	if(_logIndex>= config.log.device.logsInEEPROMCeilingIndex)/* logs still in RAM */
	{
		for(int i= 0; i< _logCount; i++)
		{
			_logBuf[i]= ulLogsInRAM[(_logIndex- config.log.device.logsInEEPROMCeilingIndex)+ i];
		}
	}
	else /* some logs already in EEPROM */
	{
		uint32_t _noOfLogsInRAM= 0;
		uint32_t _index= 0;
		if((_logIndex+ _logCount)> config.log.device.logsInEEPROMCeilingIndex)/* this logs portion is still in RAM */
		{
			_noOfLogsInRAM= ((_logIndex+ _logCount)- config.log.device.logsInEEPROMCeilingIndex);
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
				(_logCount- _noOfLogsInRAM)* sizeof(DEVICELOG_Log_t),
				(_logIndex* sizeof(DEVICELOG_Log_t)), /*overflow is automatically rollover in eeprom job*/
				DEVICELOG_CFG_EEPROM_TIMEOUT);//TODO: scrutinize this timeout value
	}
}
