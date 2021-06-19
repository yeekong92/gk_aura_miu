/*
 * gkcoaputil.c
 *
 *  Created on: 18 Jun 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#include "common.h"
#include "gkcoaputil.h"
#include "gkcoappacket.h"
#include "pulsecntr.h"
#include <time.h>

void GKCOAPUTIL_ConvertToGKCOAPLogs(DEVICELOG_Log_t _inDeviceLogs[], GKCOAP_Log_t _outGKCOPLogs[], uint16_t _noOfLogs)
{
	for(uint16_t i= 0; i< _noOfLogs; i++)
	{
	    time_t _time= _inDeviceLogs[i].timestamp;
	    struct tm _timeinfo= *localtime(&_time);
	    uint32_t _uint32;

		_outGKCOPLogs[i].hours= UTILI_BinToBCD(_timeinfo.tm_hour);
		_outGKCOPLogs[i].minutes= UTILI_BinToBCD(_timeinfo.tm_min);
		_outGKCOPLogs[i].seconds= UTILI_BinToBCD(_timeinfo.tm_sec);
		_outGKCOPLogs[i].date= UTILI_BinToBCD(_timeinfo.tm_mday);
		_outGKCOPLogs[i].month= UTILI_BinToBCD(_timeinfo.tm_mon+ 1);
		_outGKCOPLogs[i].year= UTILI_BinToBCD(_timeinfo.tm_year- 100);
		_uint32= PULSECNTR_ConvertToPulseValue(_inDeviceLogs[i].meterReading);
		_uint32= sBC66Link.status.rssi;/*TODO: populate accordingly*///_inDeviceLogs[i].;
		memcpy(&_outGKCOPLogs[i].meterPulse, &_uint32, 4);
		_outGKCOPLogs[i].statusCode= 0;/*TODO: populate accordingly*///_inDeviceLogs[i].;
		_outGKCOPLogs[i].temperature= _inDeviceLogs[i].temperature;
		_uint32= _inDeviceLogs[i].voltage;
		memcpy(&_outGKCOPLogs[i].adcVoltage, &_uint32, 4);
	}
}
