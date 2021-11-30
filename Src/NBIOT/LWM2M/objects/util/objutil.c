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

bool OBJUTIL_Mask_IsMatched(uint64_t *_currMask, uint64_t *_mask)
{
	uint8_t *_pCurr= (uint8_t *)_currMask;
	uint8_t *_pMask= (uint8_t *)_mask;

	for(int i= 0; i< 8; i++)
	{
		if(0x0F!= (_pMask[i]& 0x0F))
		{
			if((_pCurr[i]& 0x0F)!= (_pMask[i]& 0x0F))
			{
				return false;
			}
		}

		if(0xF0!= (_pMask[i]& 0xF0))
		{
			if((_pCurr[i]& 0xF0)!= (_pMask[i]& 0xF0))
			{
				return false;
			}
		}
	}

	return true;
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

time_t OBJUTIL_Mask_GetRemainingTime(time_t _currTime, uint64_t _currMask, uint64_t _mask)
{
	uint8_t *_pCurr= (uint8_t *)&_currMask;
	uint8_t *_pMask= (uint8_t *)&_mask;
	__IO bool _setMin= false;
	__IO time_t _nextTime= 0;
	__IO uint8_t _addYear= 0;
	__IO uint8_t _addMonth= 0;
	__IO uint8_t _addDay= 0;
	__IO uint8_t _addHour= 0;
	__IO uint8_t _addMin= 0;
	__IO uint8_t _addSec= 0;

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
		return 0;
	}

	_add[YEAR_MaskIndex]+= (_add[YEAR_MaskIndex+ 1]* 100);
	_add[YEAR_MaskIndex]+= (_add[MONTH_MaskIndex]/ 12);
	_add[MONTH_MaskIndex]%= 12;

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

//	struct tm _timeinfo= *(localtime(&_nextTime));
//	_timeinfo.tm_year+= (_addYear+ 100);
//	_timeinfo.tm_mon+= (_addMonth- 1);
//	//			_additionalTime=  mktime(&_timeinfo)- _time;
//
	return  _nextTime- _currTime;

//	_curr_= ((0xF0& _pCurr[YEAR_MaskIndex])>> 4);
//	_mask_= ((0xF0& _pMask[YEAR_MaskIndex])>> 4);
//	_addYear= _curr_* 10;
//	if(0x0F!= _mask_)
//	{
//		if(_mask_> _curr_)
//		{
//			_addYear+= ((_mask_- _curr_)* 10);
//			_skip= true;
//		}
//		else if(_mask_< _curr_)
//		{
//			_addYear+= 100;
//			_skip= true;
//		}
//	}
//
//	_curr_= (0x0F& _pCurr[YEAR_MaskIndex]);
//	_mask_= (0x0F& _pMask[YEAR_MaskIndex]);
//	if(true== _skip)
//	{
//		if(0x0F!= _mask_)
//		{
//			_addYear+= _mask_;
//		}
//	}
//	else
//	{
//		_addYear+= _curr_;
//		if(0x0F!= _mask_)
//		{
//			if(_mask_> _curr_)
//			{
//				_addYear+= (_mask_- _curr_);
//				_skip= true;
//			}
//			else if(_mask_< _curr_)
//			{
//				_addYear+= 10;
//				_skip= true;
//			}
//		}
//	}
//
//	_curr_= ((0xF0& _pCurr[MONTH_MaskIndex])>> 4);
//	_mask_= ((0xF0& _pMask[MONTH_MaskIndex])>> 4);
//	if(true== _skip)
//	{
//		if(0x0F!= _mask_)
//		{
//			_addMonth+= _mask_;
//		}
//	}
//	else
//	{
//		_addMonth= _curr_* 10;
//		if(0x0F!= _mask_)
//		{
//			if(_mask_> _curr_)
//			{
//				_addMonth+= ((_mask_- _curr_)* 10);
//				_skip= true;
//			}
//			else if(_mask_< _curr_)
//			{
//				_addYear+= 1;
//				_skip= true;
//			}
//		}
//	}
//
//	_curr_= (0x0F& _pCurr[MONTH_MaskIndex]);
//	_mask_= (0x0F& _pMask[MONTH_MaskIndex]);
//	if(true== _skip)
//	{
//		if(0x0F!= _mask_)
//		{
//			_addMonth+= _mask_;
//		}
//	}
//	else
//	{
//		_addMonth+= _curr_;
//		if(0x0F!= _mask_)
//		{
//			if(_mask_> _curr_)
//			{
//				_addMonth+= (_mask_- _curr_);
//				_skip= true;
//			}
//			else if(_mask_< _curr_)
//			{
//				_addMonth+= 10;
//				_skip= true;
//			}
//		}
//	}
//
//	_curr_= ((0xF0& _pCurr[DATE_MaskIndex])>> 4);
//	_mask_= ((0xF0& _pMask[DATE_MaskIndex])>> 4);
//	if(true== _skip)
//	{
//		if(0x0F!= _mask_)
//		{
//			_addDay+= _mask_;
//		}
//	}
//	else
//	{
//		_addDay= _curr_* 10;
//		if(0x0F!= _mask_)
//		{
//			if(_mask_> _curr_)
//			{
//				_addDay+= ((_mask_- _curr_)* 10);
//				_skip= true;
//			}
//			else if(_mask_< _curr_)
//			{
//				_addMonth+= 1;
//				_skip= true;
//			}
//		}
//	}
//
//	_curr_= (0x0F& _pCurr[DATE_MaskIndex]);
//	_mask_= (0x0F& _pMask[DATE_MaskIndex]);
//	if(true== _skip)
//	{
//		if(0x0F!= _mask_)
//		{
//			_addDay+= _mask_;
//		}
//	}
//	else
//	{
//		_addDay+= _curr_;
//		if(0x0F!= _mask_)
//		{
//			if(_mask_> _curr_)
//			{
//				_addDay+= (_mask_- _curr_);
//				_skip= true;
//			}
//			else if(_mask_< _curr_)
//			{
//				_addDay+= 10;
//				_skip= true;
//			}
//		}
//	}
//
//	_curr_= ((0xF0& _pCurr[HOUR_MaskIndex])>> 4);
//	_mask_= ((0xF0& _pMask[HOUR_MaskIndex])>> 4);
//	if(true== _skip)
//	{
//		if(0x0F!= _mask_)
//		{
//			_addHour+= _mask_;
//		}
//	}
//	else
//	{
//		_addHour= _curr_* 10;
//		if(0x0F!= _mask_)
//		{
//			if(_mask_> _curr_)
//			{
//				_addHour+= ((_mask_- _curr_)* 10);
//				_skip= true;
//			}
//			else if(_mask_< _curr_)
//			{
//				_addDay+= 1;
//				_skip= true;
//			}
//		}
//	}
//
//	_curr_= (0x0F& _pCurr[HOUR_MaskIndex]);
//	_mask_= (0x0F& _pMask[HOUR_MaskIndex]);
//	if(true== _skip)
//	{
//		if(0x0F!= _mask_)
//		{
//			_addHour+= _mask_;
//		}
//	}
//	else
//	{
//		_addHour+= _curr_;
//		if(0x0F!= _mask_)
//		{
//			if(_mask_> _curr_)
//			{
//				_addHour+= (_mask_- _curr_);
//				_skip= true;
//			}
//			else if(_mask_< _curr_)
//			{
//				_addHour+= 10;
//				_skip= true;
//			}
//		}
//	}
//
//	_curr_= ((0xF0& _pCurr[MINUTE_MaskIndex])>> 4);
//	_mask_= ((0xF0& _pMask[MINUTE_MaskIndex])>> 4);
//	if(true== _skip)
//	{
//		if(0x0F!= _mask_)
//		{
//			_addMin+= _mask_;
//		}
//	}
//	else
//	{
//		_addMin= _curr_* 10;
//		if(0x0F!= _mask_)
//		{
//			if(_mask_> _curr_)
//			{
//				_addMin+= ((_mask_- _curr_)* 10);
//				_skip= true;
//			}
//			else if(_mask_< _curr_)
//			{
//				_addHour+= 1;
//				_skip= true;
//			}
//		}
//	}
//
//	_curr_= (0x0F& _pCurr[MINUTE_MaskIndex]);
//	_mask_= (0x0F& _pMask[MINUTE_MaskIndex]);
//	if(true== _skip)
//	{
//		if(0x0F!= _mask_)
//		{
//			_addMin+= _mask_;
//		}
//	}
//	else
//	{
//		_addMin+= _curr_;
//		if(0x0F!= _mask_)
//		{
//			if(_mask_> _curr_)
//			{
//				_addMin+= (_mask_- _curr_);
//				_skip= true;
//			}
//			else if(_mask_< _curr_)
//			{
//				_addMin+= 10;
//				_skip= true;
//			}
//		}
//	}
//
//	_curr_= ((0xF0& _pCurr[SECOND_MaskIndex])>> 4);
//	_mask_= ((0xF0& _pMask[SECOND_MaskIndex])>> 4);
//	if(true== _skip)
//	{
//		if(0x0F!= _mask_)
//		{
//			_addSec+= _mask_;
//		}
//	}
//	else
//	{
//		_addSec= _curr_* 10;
//		if(0x0F!= _mask_)
//		{
//			if(_mask_> _curr_)
//			{
//				_addSec+= ((_mask_- _curr_)* 10);
//				_skip= true;
//			}
//			else if(_mask_< _curr_)
//			{
//				_addMin+= 1;
//				_skip= true;
//			}
//		}
//	}
//
//	_curr_= (0x0F& _pCurr[SECOND_MaskIndex]);
//	_mask_= (0x0F& _pMask[SECOND_MaskIndex]);
//	if(true== _skip)
//	{
//		if(0x0F!= _mask_)
//		{
//			_addSec+= _mask_;
//		}
//	}
//	else
//	{
//		_addSec+= _curr_;
//		if(0x0F!= _mask_)
//		{
//			if(_mask_> _curr_)
//			{
//				_addSec+= (_mask_- _curr_);
//				_skip= true;
//			}
//			else if(_mask_< _curr_)
//			{
//				_addSec+= 10;
//				_skip= true;
//			}
//		}
//	}
//
//	_addYear+= (_addMonth/ 12);
//	_addMonth%= 12;
//
//	_nextTime= 0;
//	_nextTime+= _addSec;
//	_nextTime+= (_addMin* 60);
//	_nextTime+= (_addHour* 3600);
//	_nextTime+= (_addDay* 86400);
//	_nextTime+= (UTILI_daysInYear(0, _addMonth, 2000+ _addYear)* 86400);
//
//	struct tm _timeinfo;
//	_timeinfo.tm_year= _addYear+ 100;  // check assumption here years start from 1900 in tm
//	_timeinfo.tm_mon= 0;   // check assumption here Jan = 0 in tm
//	_timeinfo.tm_mday= 1;
//	_timeinfo.tm_hour= 0 ;
//	_timeinfo.tm_min= 0;
//	_timeinfo.tm_sec= 0;
//
//	_nextTime+= (mktime(&_timeinfo)- 86400);
//
////	struct tm _timeinfo= *(localtime(&_nextTime));
////	_timeinfo.tm_year+= (_addYear+ 100);
////	_timeinfo.tm_mon+= (_addMonth- 1);
////	//			_additionalTime=  mktime(&_timeinfo)- _time;
////
//	return  _nextTime- _currTime;
}

int64_t OBJUTIL_Mask_GetMatchedTime(int64_t _currTime, uint64_t *_currMask, uint64_t *_mask)
{
	uint8_t *_pCurr= (uint8_t *)_currMask;
	uint8_t *_pMask= (uint8_t *)_mask;
	uint64_t _modifiedMask= *_mask;
	uint8_t *_pModifiedMask= (uint8_t *)&_modifiedMask;
	bool _isMatched= true;

//	for(int i= 0; i< 8; i++)
//	{
//		if(0x0F!= (_pModifiedMask[i]& 0x0F))
//		{
//			if((_pCurr[i]& 0x0F)!= (_pModifiedMask[i]& 0x0F))
//			{
//				_isMatched= false;
//			}
//		}
//		else
//		{
//			/*replace 'don't care' with current time*/
//			_pModifiedMask[i]&= 0xF0;
//			_pModifiedMask[i]|= (0x0F& _pCurr[i]);
//		}
//
//		if(0xF0!= (_pModifiedMask[i]& 0xF0))
//		{
//			if((_pCurr[i]& 0xF0)!= (_pModifiedMask[i]& 0xF0))
//			{
//				_isMatched= false;
//			}
//		}
//		else
//		{
//			/*replace 'don't care' with current time*/
//			_pModifiedMask[i]&= 0x0F;
//			_pModifiedMask[i]|= (0xF0& _pCurr[i]);
//		}
//	}
//
//	if(true== _isMatched)
//	{
//		return 0;
//	}

	struct tm _timeinfo;

	_timeinfo.tm_year= UTILI_BCDToBin(_pModifiedMask[YEAR_MaskIndex])+ 100;  // check assumption here years start from 1900 in tm
	_timeinfo.tm_mon= UTILI_BCDToBin(_pModifiedMask[MONTH_MaskIndex])- 1;   // check assumption here Jan = 0 in tm
	_timeinfo.tm_mday= UTILI_BCDToBin(_pModifiedMask[DATE_MaskIndex]);
	_timeinfo.tm_hour= UTILI_BCDToBin(_pModifiedMask[HOUR_MaskIndex]);
	_timeinfo.tm_min= UTILI_BCDToBin(_pModifiedMask[MINUTE_MaskIndex]);
	_timeinfo.tm_sec= UTILI_BCDToBin(_pModifiedMask[SECOND_MaskIndex]);

	time_t _time= mktime(&_timeinfo);// Convert to timestamp
	time_t _additionalTime= 0;
	_timeinfo= *(localtime(&_time));

	for(int _index= 0; _index< 12; _index++)
	{
		switch(_index)
		{
		case 0:
			if(0x0F== (0x0F& _pMask[2]))
			{
				_additionalTime= 1;
			}
			break;
		case 1:
			if(0xF0== (0xF0& _pMask[2]))
			{
				_additionalTime= 10;
			}
			break;
		case 2:
			if(0x0F== (0x0F& _pMask[3]))
			{
				_additionalTime= 60;
			}
			break;
		case 3:
			if(0xF0== (0xF0& _pMask[3]))
			{
				_additionalTime= 600;
			}
			break;
		case 4:
			if(0x0F== (0x0F& _pMask[4]))
			{
				_additionalTime= 3600;
			}
			break;
		case 5:
			if(0xF0== (0xF0& _pMask[4]))
			{
				_additionalTime= 36000;
			}
			break;
		case 6:
			if(0x0F== (0x0F& _pMask[5]))
			{
				_additionalTime= 86400;
			}
			break;
		case 7:
			if(0xF0== (0xF0& _pMask[5]))
			{
				_additionalTime= 864000;
			}
			break;
		case 8:
			if(0x0F== (0x0F& _pMask[6]))/*this is the most tricky mask*/
			{
				_timeinfo.tm_mon++;

				if(0x00== (0xF0& _pMask[6]))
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
			break;
		case 9:
			if((0x0F== (0x0F& _pMask[6]))|| (0xF0== (0xF0& _pMask[6])))
			{
				_timeinfo.tm_mon++;

				if(12== _timeinfo.tm_mon)
				{
					_timeinfo.tm_mon= 0;
					_timeinfo.tm_year++;
				}

				_additionalTime=  mktime(&_timeinfo)- _time;
			}
			break;
		case 10:
			if(0x0F== (0x0F& _pMask[7]))
			{
				_timeinfo.tm_year++;
				_additionalTime=  mktime(&_timeinfo)- _time;
			}
			break;
		case 11:
			if(0xF0== (0xF0& _pMask[7]))
			{
				_timeinfo.tm_year+= 10;
				_additionalTime=  mktime(&_timeinfo)- _time;
			}
			break;
		}

		if((_time+ _additionalTime) >= _currTime)
		{
			return (_time+ _additionalTime);
		}
	}

	return 0;
}

bool OBJUTIL_Mask_BCDMatched(uint16_t _a, uint16_t _b, uint8_t _len)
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

//bool OBJUTIL_Mask_DateTimeMatched(OBJUTIL_Mask_DateTime_t _mask)
//{
//	uint8_t _date, _month, _year, _hour, _minute, _second;
//	RTC_DateTime_GetBCD(&_date, &_month, &_year, &_hour, &_minute, &_second);
//
//	return OBJUTIL_Mask_BCDMatched(_mask.year, 2000+ _year, 2)
//			&& OBJUTIL_Mask_BCDMatched(_mask.month, _month, 1)
//			&& OBJUTIL_Mask_BCDMatched(_mask.date, _date, 1)
//			&& OBJUTIL_Mask_BCDMatched(_mask.hour, _hour, 1)
//			&& OBJUTIL_Mask_BCDMatched(_mask.minute, _minute, 1)
//			&& OBJUTIL_Mask_BCDMatched(_mask.second, _second, 1);
//}

void OBJUTIL_Mask_SubstituteMask(uint8_t *_mask, uint8_t *_subs, uint8_t _len)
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
//
//time_t OBJUTIL_Mask_DecodeTime(uint64_t *_mask)
//{
//	uint8_t *_pMask= (uint8_t *)_mask;
//	struct tm _timeinfo;
//	uint8_t _date, _month, _year, _hour, _minute, _second;
//
//	RTC_DateTime_GetBCD(&_date, &_month, &_year, &_hour, &_minute, &_second);
//
//	OBJUTIL_Mask_SubstituteMask(&(_pMask[7]), &_year, 1);
//	OBJUTIL_Mask_SubstituteMask(&(_pMask[6]), &_month, 1);
//	OBJUTIL_Mask_SubstituteMask(&(_pMask[5]), &_date, 1);
//	OBJUTIL_Mask_SubstituteMask(&(_pMask[4]), &_hour, 1);
//	OBJUTIL_Mask_SubstituteMask(&(_pMask[3]), &_minute, 1);
//	OBJUTIL_Mask_SubstituteMask(&(_pMask[2]), &_second, 1);
//
//	_timeinfo.tm_year= UTILI_BCDToBin(_pMask[7])+ 100;  // check assumption here years start from 1900 in tm
//	_timeinfo.tm_mon= UTILI_BCDToBin(_pMask[6])- 1;   // check assumption here Jan = 0 in tm
//	_timeinfo.tm_mday= UTILI_BCDToBin(_pMask[5]);
//	_timeinfo.tm_hour= UTILI_BCDToBin(_pMask[4]);
//	_timeinfo.tm_min= UTILI_BCDToBin(_pMask[3]);
//	_timeinfo.tm_sec= UTILI_BCDToBin(_pMask[2]);
//
//	return mktime(&_timeinfo);// Convert to timestamp
//}
//
//time_t OBJUTIL_Mask_DecodeNextTime(uint64_t *_mask)
//{
//	uint8_t *_pMask= (uint8_t *)_mask;
//	time_t _time= OBJUTIL_Mask_DecodeTime(_mask);
//	time_t _additionalTime= 0;
//
//	if(0x0F== (0x0F& _pMask[2]))
//	{
//		_additionalTime= 1;
//	}
//	else if(0xF0== (0xF0& _pMask[2]))
//	{
//		_additionalTime= 10;
//	}
//	else if(0x0F== (0x0F& _pMask[3]))
//	{
//		_additionalTime= 60;
//	}
//	else if(0xF0== (0xF0& _pMask[3]))
//	{
//		_additionalTime= 600;
//	}
//	else if(0x0F== (0x0F& _pMask[4]))
//	{
//		_additionalTime= 3600;
//	}
//	else if(0xF0== (0xF0& _pMask[4]))
//	{
//		_additionalTime= 36000;
//	}
//	else if(0x0F== (0x0F& _pMask[5]))
//	{
//		_additionalTime= 86400;
//	}
//	else if(0xF0== (0xF0& _pMask[5]))
//	{
//		_additionalTime= 864000;
//	}
//	else
//	{
//		struct tm _timeinfo= *(localtime(&_time));
//
//		if(0x0F== (0x0F& _pMask[6]))/*this is the most tricky mask*/
//		{
//			_timeinfo.tm_mon++;
//
//			if(0x00== (0xF0& _pMask[6]))
//			{
//				if(9== _timeinfo.tm_mon)/*9 is october(10)*/
//				{
//					_timeinfo.tm_mon= 0;
//					_timeinfo.tm_year++;
//				}
//			}
//			else /*(0x10== (0xF0& _timeMask.date))*/
//			{
//				if(9< _timeinfo.tm_mon)/*9 is october(10)*/
//				{
//					_timeinfo.tm_mon= 9;
//				}
//				else if(12== _timeinfo.tm_mon)
//				{
//					_timeinfo.tm_mon= 9;
//					_timeinfo.tm_year++;
//				}
//			}
//
//			_additionalTime=  mktime(&_timeinfo)- _time;
//		}
//		else if((0x0F== (0x0F& _pMask[6]))|| (0xF0== (0xF0& _pMask[6])))
//		{
//			_timeinfo.tm_mon++;
//
//			if(12== _timeinfo.tm_mon)
//			{
//				_timeinfo.tm_mon= 0;
//				_timeinfo.tm_year++;
//			}
//
//			_additionalTime=  mktime(&_timeinfo)- _time;
//		}
//		else if(0x0F== (0x0F& _pMask[7]))
//		{
//			_timeinfo.tm_year++;
//			_additionalTime=  mktime(&_timeinfo)- _time;
//		}
//		else if(0xF0== (0xF0& _pMask[7]))
//		{
//			_timeinfo.tm_year+= 10;
//			_additionalTime=  mktime(&_timeinfo)- _time;
//		}
//	}
//
//	return _time+ _additionalTime;
//}
//
//int64_t OBJUTIL_Mask_GetRemainingTime(int64_t _currTime, OBJUTIL_Mask_DateTime_t _mask)
//{
//	int64_t _time= (int64_t)OBJUTIL_Mask_DecodeTime(_mask);
//	if(_currTime> _time)
//	{
//		_time= (int64_t)OBJUTIL_Mask_DecodeNextTime(_mask);
//	}
//
//	return _time- _currTime;
//}

int64_t OBJUTIL_ComputeNextTime(int64_t _currTime, uint32_t _interval)
{
	int64_t _multiplier= (_currTime/ _interval);
	_multiplier+= (0== (_currTime% _interval))? 1: 2;
	return _multiplier* _interval;
}

int64_t OBJUTIL_GetSmallerTime(int64_t _comparedTime, int64_t _currTime, int64_t _nextTime)
{
	int64_t _diff= _nextTime- _currTime;
	return (_diff< _comparedTime)? _diff: _comparedTime;
}

//int64_t OBJUTIL_GetSmallerTimeFromMask(int64_t _comparedTime, int64_t _currTime, uint64_t _mask)
//{
//	OBJUTIL_Mask_DateTime_t _tempMask= {0};
//	_tempMask.
//	int64_t _diff= OBJUTIL_Mask_GetRemainingTime(_currTime, _mask);
//	return (_diff< _comparedTime)? _diff: _comparedTime;
//}
