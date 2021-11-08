/*
 * mask.c
 *
 *  Created on: 2 Nov 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#include "common.h"
#include "mask.h"

uint64_t MASK_Decode(char *_stringMask)
{
	char _string[MASK_CFG_MASK_STRING_SIZE];
	uint64_t _datetime;
	uint8_t *_pDateTime= (uint8_t *)(&_datetime);

	memcpy(_string, _stringMask, MASK_CFG_MASK_STRING_SIZE);
	_pDateTime[0]= (uint16_t)UTILI_DecimalStringToBCD(strtok(_string, "/"), 2);
	_pDateTime[1]= (uint8_t)UTILI_DecimalStringToBCD(strtok(NULL, "/"), 2);
	_pDateTime[2]= (uint8_t)UTILI_DecimalStringToBCD(strtok(NULL, " "), 2);
	_pDateTime[3]= (uint8_t)UTILI_DecimalStringToBCD(strtok(NULL, ":"), 2);
	_pDateTime[4]= (uint8_t)UTILI_DecimalStringToBCD(strtok(NULL, ":"), 2);
	_pDateTime[5]= (uint8_t)UTILI_DecimalStringToBCD(strtok(NULL, "."), 2);
	//_pDateTime[6]= (uint16_t)UTILI_DecimalStringToBCD(strtok(NULL, ""), 3);
	_pDateTime[6]= 0x00;
	_pDateTime[7]= 0x00;

	return _datetime;
}

bool MASK_IsMatched(uint64_t *_data, uint64_t *_mask)
{
	uint8_t *_pData= (uint8_t *)_data;
	uint8_t *_pMask= (uint8_t *)_mask;

	for(int i= 0; i< 8; i++)
	{
		if(0x0F!= (_pMask[i]& 0x0F))
		{
			if((_pData[i]& 0x0F)!= (_pMask[i]& 0x0F))
			{
				return false;
			}
		}

		if(0xF0!= (_pMask[i]& 0xF0))
		{
			if((_pData[i]& 0xF0)!= (_pMask[i]& 0xF0))
			{
				return false;
			}
		}
	}

	return true;
}

bool MASK_BCDMatched(uint16_t _a, uint16_t _b, uint8_t _len)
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

bool MASK_DateTimeMatched(MASK_DateTime_t _mask)
{
	uint8_t _date, _month, _year, _hour, _minute, _second;
	RTC_DateTime_GetBCD(&_date, &_month, &_year, &_hour, &_minute, &_second);

	return MASK_BCDMatched(_mask.year, 2000+ _year, 2)
			&& MASK_BCDMatched(_mask.month, _month, 1)
			&& MASK_BCDMatched(_mask.date, _date, 1)
			&& MASK_BCDMatched(_mask.hour, _hour, 1)
			&& MASK_BCDMatched(_mask.minute, _minute, 1)
			&& MASK_BCDMatched(_mask.second, _second, 1);
}

void MASK_SubstituteMask(uint8_t *_mask, uint8_t *_subs, uint8_t _len)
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

time_t MASK_DecodeTime(MASK_DateTime_t _mask)
{
	struct tm _timeinfo;
	uint8_t _date, _month, _year, _hour, _minute, _second;
	uint16_t _fullYear;
	RTC_DateTime_GetBCD(&_date, &_month, &_year, &_hour, &_minute, &_second);
	_fullYear= (_year+ 0x2000);

	MASK_SubstituteMask(&(_mask.month), &_month, 1);
	MASK_SubstituteMask(&(_mask.date), &_date, 1);
	MASK_SubstituteMask((uint8_t *)&(_mask.year), (uint8_t *)&_fullYear, 2);
	MASK_SubstituteMask(&(_mask.hour), &_hour, 1);
	MASK_SubstituteMask(&(_mask.minute), &_minute, 1);
	MASK_SubstituteMask(&(_mask.second), &_second, 1);

	_timeinfo.tm_mon= UTILI_BCDToBin(_mask.month)- 1;   // check assumption here Jan = 0 in tm
	_timeinfo.tm_mday= UTILI_BCDToBin(_mask.date);
	_timeinfo.tm_year= ((UTILI_BCDToBin(_mask.year>> 8)* 100)+ UTILI_BCDToBin(_mask.year))- 1900;  // check assumption here years start from 1900 in tm
	_timeinfo.tm_hour= UTILI_BCDToBin(_mask.hour);
	_timeinfo.tm_min= UTILI_BCDToBin(_mask.minute);
	_timeinfo.tm_sec= UTILI_BCDToBin(_mask.second);

	return mktime(&_timeinfo);// Convert to timestamp
}

time_t MASK_DecodeNextTime(MASK_DateTime_t _mask)
{
	time_t _time= MASK_DecodeTime(_mask);
	time_t _additionalTime= 0;

	if(0x0F== (0x0F& _mask.second))
	{
		_additionalTime= 1;
	}
	else if(0xF0== (0xF0& _mask.second))
	{
		_additionalTime= 10;
	}
	else if(0x0F== (0x0F& _mask.minute))
	{
		_additionalTime= 60;
	}
	else if(0xF0== (0xF0& _mask.minute))
	{
		_additionalTime= 600;
	}
	else if(0x0F== (0x0F& _mask.hour))
	{
		_additionalTime= 3600;
	}
	else if(0xF0== (0xF0& _mask.hour))
	{
		_additionalTime= 36000;
	}
	else if(0x0F== (0x0F& _mask.date))
	{
		_additionalTime= 86400;
	}
	else if(0xF0== (0xF0& _mask.date))
	{
		_additionalTime= 864000;
	}
	else
	{
		struct tm _timeinfo= *(localtime(&_time));

		if(0x0F== (0x0F& _mask.date))/*this is the most tricky mask*/
		{
			_timeinfo.tm_mon++;

			if(0x00== (0xF0& _mask.date))
			{
				if(9== _timeinfo.tm_mon)/*9 is october(10)*/
				{
					_timeinfo.tm_mon= 0;
					_timeinfo.tm_year++;
				}
			}
			else /*(0x10== (0xF0& _timeMask.date))*/
			{
				if(9< _timeinfo.tm_mon)/*9 is october(10)*/
				{
					_timeinfo.tm_mon= 9;
				}
				else if(12== _timeinfo.tm_mon)
				{
					_timeinfo.tm_mon= 9;
					_timeinfo.tm_year++;
				}
			}

			_additionalTime=  mktime(&_timeinfo)- _time;
		}
		else if((0x0F== (0x0F& _mask.date))|| (0xF0== (0xF0& _mask.date)))
		{
			_timeinfo.tm_mon++;

			if(12== _timeinfo.tm_mon)
			{
				_timeinfo.tm_mon= 0;
				_timeinfo.tm_year++;
			}

			_additionalTime=  mktime(&_timeinfo)- _time;
		}
		else if(0x0F== (0x0F& _mask.year))
		{
			_timeinfo.tm_year++;
			_additionalTime=  mktime(&_timeinfo)- _time;
		}
		else if(0xF0== (0xF0& _mask.year))
		{
			_timeinfo.tm_year+= 10;
			_additionalTime=  mktime(&_timeinfo)- _time;
		}
		else if(0xF00== (0xF00& _mask.year))
		{
			_timeinfo.tm_year+= 100;
			_additionalTime=  mktime(&_timeinfo)- _time;
		}
		else if(0xF000== (0xF000& _mask.year))
		{
			_timeinfo.tm_year+= 1000;
			_additionalTime=  mktime(&_timeinfo)- _time;
		}
	}

	return _time+ _additionalTime;
}

int64_t MASK_GetRemainingTime(int64_t _currTime, MASK_DateTime_t _mask)
{
	int64_t _time= (int64_t)MASK_DecodeTime(_mask);
	if(_currTime> _time)
	{
		_time= (int64_t)MASK_DecodeNextTime(_mask);
	}

	return _time- _currTime;
}
