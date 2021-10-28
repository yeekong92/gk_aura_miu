/*
 * periodicactivity.c
 *
 *  Created on: 28 Oct 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#include "common.h"
#include "lwobject.h"
#include "sensor.h"
#include "periodicactivity.h"

void PRACT_GetSettings(char *_resource, PRACT_Settings_t * _settings)
{
	if(NULL!= strstr(_resource, "-m3"))
	{
		_settings->mtrReadingType= M3_MeterReadingType;
	}
	else if(NULL!= strstr(_resource, "-pulser"))
	{
		_settings->mtrReadingType= PULSER_COUNT_MeterReadingType;
	}
	else
	{
		_settings->mtrReadingType= LITER_MeterReadingType;
	}
}

void PRACT_GetMask(char *_resource, PRACT_Mask_t *_mask)
{
	_mask->year= (uint16_t)UTILI_DecimalStringToBCD(strtok(_resource, "/"), 4);
	_mask->month= (uint8_t)UTILI_DecimalStringToBCD(strtok(NULL, "/"), 2);
	_mask->date= (uint8_t)UTILI_DecimalStringToBCD(strtok(NULL, " "), 2);
	_mask->hour= (uint8_t)UTILI_DecimalStringToBCD(strtok(NULL, ":"), 2);
	_mask->minute= (uint8_t)UTILI_DecimalStringToBCD(strtok(NULL, ":"), 2);
	_mask->second= (uint8_t)UTILI_DecimalStringToBCD(strtok(NULL, "."), 2);
	_mask->milisecond= (uint16_t)UTILI_DecimalStringToBCD(strtok(NULL, ""), 3);
}

bool PRACT_IsBCDMatched(uint16_t _a, uint16_t _b, uint8_t _len)
{
	for(int i= 0; i< (_len* 2); i++)
	{
		uint8_t __a= _a& (0xF<< (i* 4));
		uint8_t __b= _b& (0xF<< (i* 4));
		if(__a!= __b)
		{
			if((0xF!= __a)|| (0xF!= __b))
			{
				return false;
			}
		}
	}

	return true;
}

bool PRACT_TimeIsMacthed(PRACT_Mask_t _mask)
{
	uint8_t _date, _month, _year, _hour, _minute, _second;
	RTC_DateTime_GetBCD(&_date, &_month, &_year, &_hour, &_minute, &_second);

	return PRACT_IsBCDMatched(_mask.year, 2000+ _year, 2)
			&& PRACT_IsBCDMatched(_mask.month, _month, 1)
			&& PRACT_IsBCDMatched(_mask.date, _date, 1)
			&& PRACT_IsBCDMatched(_mask.hour, _hour, 1)
			&& PRACT_IsBCDMatched(_mask.minute, _minute, 1)
			&& PRACT_IsBCDMatched(_mask.second, _second, 1);
}

void PRACT_SubstituteMask(uint8_t *_mask, uint8_t *_subs, uint8_t _len)
{
	for(int i= 0; i< _len; i++)
	{
		if(0x0F== (0x0F& _mask[i]))
		{
			_mask[i]&= 0xF0;
			_mask[i]|= (0x0F& _subs[i]);
		}

		if(0xF0== (0xF0& _mask[i]))
		{
			_mask[i]&= 0x0F;
			_mask[i]|= (0xF0& _subs[i]);
		}
	}
}

time_t PRACT_GetTime(PRACT_Mask_t _timeMask)
{
	struct tm _timeinfo;
	uint8_t _date, _month, _year, _hour, _minute, _second;
	uint16_t _fullYear;
	RTC_DateTime_GetBCD(&_date, &_month, &_year, &_hour, &_minute, &_second);
	_fullYear+= 2000;

	PRACT_SubstituteMask(&(_timeMask.month), &_month, 1);
	PRACT_SubstituteMask(&(_timeMask.date), &_date, 1);
	PRACT_SubstituteMask((uint8_t *)&(_timeMask.year), (uint8_t *)&_fullYear, 2);
	PRACT_SubstituteMask(&(_timeMask.hour), &_hour, 1);
	PRACT_SubstituteMask(&(_timeMask.minute), &_minute, 1);
	PRACT_SubstituteMask(&(_timeMask.second), &_second, 1);

	_timeinfo.tm_mon= _timeMask.month- 1;   // check assumption here Jan = 0 in tm
	_timeinfo.tm_mday= _timeMask.date;
	_timeinfo.tm_year= _timeMask.year- 1900;  // check assumption here years start from 1900 in tm
	_timeinfo.tm_hour= _timeMask.hour;
	_timeinfo.tm_min= _timeMask.minute;
	_timeinfo.tm_sec= _timeMask.second;

	return mktime(&_timeinfo);// Convert to timestamp
}

time_t PRACT_GetNextTime(PRACT_Mask_t _timeMask)
{
	time_t _time= PRACT_GetTime(_timeMask);
	time_t _additionalTime= 0;

	if(0x0F== (0x0F& _timeMask.second))
	{
		_additionalTime= 1;
	}
	else if(0xF0== (0xF0& _timeMask.second))
	{
		_additionalTime= 10;
	}
	else if(0x0F== (0x0F& _timeMask.minute))
	{
		_additionalTime= 60;
	}
	else if(0xF0== (0xF0& _timeMask.minute))
	{
		_additionalTime= 600;
	}
	else if(0x0F== (0x0F& _timeMask.hour))
	{
		_additionalTime= 3600;
	}
	else if(0xF0== (0xF0& _timeMask.hour))
	{
		_additionalTime= 36000;
	}
	else if(0x0F== (0x0F& _timeMask.date))
	{
		_additionalTime= 86400;
	}
	else if(0xF0== (0xF0& _timeMask.date))
	{
		_additionalTime= 864000;
	}
	else
	{
		struct tm _timeinfo= *(localtime(&_time));
		if((0x0F== (0x0F& _timeMask.date))|| (0xF0== (0xF0& _timeMask.date)))
		{
			if(_timeinfo.tm_mon< 12)
			{
				_timeinfo.tm_mon++;
			}
			else
			{
				_timeinfo.tm_mon= 0;
				_timeinfo.tm_year++;
			}

			_additionalTime=  mktime(&_timeinfo)- _time;
		}
		else if(0x0F== (0x0F& _timeMask.year))
		{
			_timeinfo.tm_year++;
			_additionalTime=  mktime(&_timeinfo)- _time;
		}
		else if(0xF0== (0xF0& _timeMask.year))
		{
			_timeinfo.tm_year+= 10;
			_additionalTime=  mktime(&_timeinfo)- _time;
		}
		else if(0xF00== (0xF00& _timeMask.year))
		{
			_timeinfo.tm_year+= 100;
			_additionalTime=  mktime(&_timeinfo)- _time;
		}
		else if(0xF000== (0xF000& _timeMask.year))
		{
			_timeinfo.tm_year+= 1000;
			_additionalTime=  mktime(&_timeinfo)- _time;
		}
	}

	return _time+ _additionalTime;
}

double PRACT_SecondsUntilMatched(PRACT_Mask_t _timeMask)
{
	double _currTime= (double)time(NULL);
	double _time= (double)PRACT_GetTime(_timeMask);
	if(_currTime> _time)
	{
		_time= (double)PRACT_GetNextTime(_timeMask);
	}

	return _time- _currTime;
}

void PRACT_Task(LWOBJ_Obj_t *pLwObj)
{
	float _physicalResource= LWOBJ_SEW_GetPhysicalResourceValue(pLwObj->id);
	uint32_t *_period= (uint32_t *)LWOBJ_GetResourceValueReference(pLwObj, 6000);
	uint32_t *_startOffset= (uint32_t *)LWOBJ_GetResourceValueReference(pLwObj, 6001);
	uint8_t **_utcOffset= (uint8_t *)LWOBJ_GetResourceValueReference(pLwObj, 6002);
	uint32_t _collectionStartTime= (uint32_t *)LWOBJ_GetResourceValueReference(pLwObj, 6003);
	uint32_t _oldestRecorded= (uint32_t *)LWOBJ_GetResourceValueReference(pLwObj, 6004);
	uint32_t _lastDelivered= (uint32_t *)LWOBJ_GetResourceValueReference(pLwObj, 6005);
	uint32_t _latestRecorded= (uint32_t *)LWOBJ_GetResourceValueReference(pLwObj, 6006);
	bool _midnightAligned= (bool *)LWOBJ_GetResourceValueReference(pLwObj, 6007);
	///interval historical read 6008 (exe)
	///interval historical read payload 6009 (opaque)
	///interval change configuration 6010 (exe)
	///start 6026 (exe)
	///stop 6027 (exe)
	uint32_t *_status= (uint32_t *)LWOBJ_GetResourceValueReference(pLwObj, 6028);/*logstatus: 0b1 running, 0b0 stopped, 0b10 contain valid data, 0b00 no valid data, 0b100 error during data collection, 0b000 no error.*/
	///latest payload 6029 (opaque)

	switch(pLwObj->state)
	{
		case 0:/*not enabled*/
			break;
		case 1:
			pLwObj->state= 2;
			*_status= 0b1;/*running*/
		case 2:/*enabled but waiting to start*/
			if(UTILI_secondsSinceMidnight()== *_startOffset)
			{
				pLwObj->state= 3;
			}
			else
			{
				break;
			}
		case 3:/*started*/
			*_status|= 0b10;/*contains valid data*/
			break;
		default:
			break;
	}
}


