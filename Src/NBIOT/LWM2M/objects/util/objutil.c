/*
 * mask.c
 *
 *  Created on: 2 Nov 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#include "common.h"
#include "objutil.h"

uint64_t OBJUTIL_Mask_Decode(char *_stringMask)
{
	uint64_t _datetime;
	uint8_t *_pDateTime= (uint8_t *)(&_datetime);

	_pDateTime[7]= (uint8_t)UTILI_DecimalStringToBCD(_stringMask+ 0, 2);
	_pDateTime[6]= (uint8_t)UTILI_DecimalStringToBCD(_stringMask+ 2, 2);
	_pDateTime[5]= (uint8_t)UTILI_DecimalStringToBCD(_stringMask+ 4, 2);
	_pDateTime[4]= (uint8_t)UTILI_DecimalStringToBCD(_stringMask+ 6, 2);
	_pDateTime[3]= (uint8_t)UTILI_DecimalStringToBCD(_stringMask+ 8, 2);
	_pDateTime[2]= (uint8_t)UTILI_DecimalStringToBCD(_stringMask+ 10, 2);
	_pDateTime[1]= 0x00;
	_pDateTime[0]= 0x00;

	return _datetime;
}

uint64_t OBJUTIL_Mask_Convert(time_t _time)
{
	uint64_t _mask;
	uint8_t *_pMask= (uint8_t *)(&_mask);
	struct tm _timeinfo= *(localtime(&_time));

	_pMask[YEAR_MaskIndex]= UTILI_BinToBCD(_timeinfo.tm_year- 100);
	_pMask[MONTH_MaskIndex]= UTILI_BinToBCD(_timeinfo.tm_mon+ 1);
	_pMask[DATE_MaskIndex]= UTILI_BinToBCD(_timeinfo.tm_mday);
	_pMask[HOUR_MaskIndex]= UTILI_BinToBCD(_timeinfo.tm_hour);
	_pMask[MINUTE_MaskIndex]= UTILI_BinToBCD(_timeinfo.tm_min);
	_pMask[SECOND_MaskIndex]= UTILI_BinToBCD(_timeinfo.tm_sec);
	_pMask[MILISEC2_MaskIndex]= 0x00;
	_pMask[MILISEC1_MaskIndex]= 0x00;

	return _mask;
}

time_t OBJUTIL_Mask_GetMatchedTime(time_t _currTime, uint64_t _currMask, uint64_t _mask)
{
	uint8_t *_pCurr= (uint8_t *)&_currMask;
	uint8_t *_pMask= (uint8_t *)&_mask;
	__IO bool _setMin= false;
	__IO time_t _nextTime= 0;
	__IO int16_t _add[MAX_MaskIndex+ 1]= {0};
	__IO uint8_t _curr_;
	__IO uint8_t _mask_;

	for(int i= YEAR_MaskIndex; i>= SECOND_MaskIndex; i--)
	{
		_curr_= ((0xF0& _pCurr[i])>> 4);
		_mask_= ((0xF0& _pMask[i])>> 4);
		if(0x0F== _mask_)
		{
			_add[i]= (true== _setMin)?0: _curr_* 10;
		}
		else //(0x0F!= _mask_)
		{
			if(_mask_> _curr_)
			{
				_add[i]+= (true== _setMin)?0: _curr_* 10;
				_add[i]+= (true== _setMin)?0: ((_mask_- _curr_)* 10);
				_setMin= true;
			}
			else if(_mask_< _curr_)
			{
				_add[i]+= (true== _setMin)?0: _mask_* 10;
				_add[i+ 1]+= (true== _setMin)?0: 1;
				_setMin= true;
			}
			else
			{
				_add[i]+= (true== _setMin)?0: _mask_* 10;
			}
		}

		_curr_= (0x0F& _pCurr[i]);
		_mask_= (0x0F& _pMask[i]);
		if(0x0F== _mask_)
		{
			_add[i]+= (true== _setMin)?0: _curr_;
		}
		else //(0x0F!= _mask_)
		{
			if(_mask_> _curr_)
			{
				_add[i]+= (true== _setMin)?0: _curr_;
				_add[i]+= (true== _setMin)?0: (_mask_- _curr_);
				_setMin= true;
			}
			else if(_mask_< _curr_)
			{
				_add[i]+= (true== _setMin)?0: _mask_;
				_add[i]+= (true== _setMin)?0: 10;
				_setMin= true;
			}
			else
			{
				_add[i]+= (true== _setMin)?0: _mask_* 10;
			}
		}
	}

	if(false== _setMin)
	{
		return _currTime;
	}

	_add[YEAR_MaskIndex]+= (_add[YEAR_MaskIndex+ 1]* 100);
	_add[YEAR_MaskIndex]+= (_add[MONTH_MaskIndex]/ 13);
	_add[MONTH_MaskIndex]%= 13;

	_nextTime= 0;
	_nextTime+= _add[SECOND_MaskIndex];
	_nextTime+= (_add[MINUTE_MaskIndex]* 60);
	_nextTime+= (_add[HOUR_MaskIndex]* 3600);
	_nextTime+= (_add[DATE_MaskIndex]* 86400);
	_nextTime+= (UTILI_daysInYear(0, _add[MONTH_MaskIndex], 2000+ _add[YEAR_MaskIndex])* 86400);

	struct tm _timeinfo;
	_timeinfo.tm_year= _add[YEAR_MaskIndex]+ 100;  // check assumption here years start from 1900 in tm
	_timeinfo.tm_mon= 0;   // check assumption here Jan = 0 in tm
	_timeinfo.tm_mday= 1;
	_timeinfo.tm_hour= 0 ;
	_timeinfo.tm_min= 0;
	_timeinfo.tm_sec= 0;

	_nextTime+= (mktime(&_timeinfo)- 86400);

	return _nextTime;
}

time_t OBJUTIL_ComputeNextTime(time_t _currTime, time_t _referenceTime, time_t _interval)
{
	time_t _nextTime= _referenceTime;
	while(_nextTime<= _currTime)
	{
		_nextTime+= _interval;
	}

	return _nextTime;
}

time_t OBJUTIL_GetSmallerTime(time_t _comparedTime, time_t _currTime, time_t _nextTime)
{
	time_t _diff= _nextTime- _currTime;
	return (_diff< _comparedTime)? _diff: _comparedTime;
}
