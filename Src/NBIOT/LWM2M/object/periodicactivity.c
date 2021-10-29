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

void PRACT_DecodeSettings(char *_resource, PRACT_Settings_t * _settings)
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

void PRACT_DecodeMask(char *_resource, PRACT_Mask_t *_mask)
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

time_t PRACT_DecodeTime(PRACT_Mask_t _timeMask)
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

time_t PRACT_DecodeNextTime(PRACT_Mask_t _timeMask)
{
	time_t _time= PRACT_DecodeTime(_timeMask);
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

		if(0x0F== (0x0F& _timeMask.date))/*this is the most tricky mask*/
		{
			_timeinfo.tm_mon++;

			if(0x00== (0xF0& _timeMask.date))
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
		else if((0x0F== (0x0F& _timeMask.date))|| (0xF0== (0xF0& _timeMask.date)))
		{
			_timeinfo.tm_mon++;

			if(12== _timeinfo.tm_mon)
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

int64_t PRACT_SecondsUntilMatched(int64_t _currTime, PRACT_Mask_t _timeMask)
{
	int64_t _time= (int64_t)PRACT_DecodeTime(_timeMask);
	if(_currTime> _time)
	{
		_time= (int64_t)PRACT_DecodeNextTime(_timeMask);
	}

	return _time- _currTime;
}

float PRACT_RunActivity(LWOBJ_Obj_t *pLwObj)
{
	float _record= -1;
	switch(pLwObj->instance)
	{
		case METER_READING_Instance:
			_record= PULSER_Value_Get()/ 1.0;/*convert to float*/
			break;
		case TEMPERATURE_Instance:
			_record= SENSOR_GetValue(INTERNAL_MAXTEMPERATURE_Sensor);
			break;
		default:
			break;
	}
	return _record;
}

void PRACT_StopActivity(LWOBJ_Obj_t *pLwObj)
{
}

void PRACT_Init(LWOBJ_Obj_t *pLwObj)
{
	for(int i= 0; i< MAX_Instance; i++)
	{
		pLwObj->resource[NAME_Resource].value.s= PRACT_TEXT[i][0];
		pLwObj->resource[NAME_Resource].valueMaxLen= sizeof(PRACT_TEXT[i][0]);
		pLwObj->resource[DESC_Resource].value.s= PRACT_TEXT[i][1];
		pLwObj->resource[DESC_Resource].valueMaxLen= sizeof(PRACT_TEXT[i][1]);
		pLwObj->resource[SETTINGS_Resource].value.s= pLwObj->placeHolder.prAct.settings;
		pLwObj->resource[RUN_MASK_Resource].value.s= pLwObj->placeHolder.prAct.runMask;
		pLwObj->resource[STOP_MASK_Resource].value.s= pLwObj->placeHolder.prAct.stopMask;
		pLwObj->resource[ALERT_MASK_Resource].value.s= pLwObj->placeHolder.prAct.alertMask;

		QUEUE_FIFO_Init(&(pLwObj->rte.prAct.queue), (uint8_t *)(pLwObj->rte.prAct.records),
				sizeof(PRACT_Record_t), PRACT_CFG_RECORD_RESOURCE_MAX_COUNT);
	}
}

void PRACT_Task(LWOBJ_Obj_t *pLwObj)
{
	if(true== pLwObj->refreshRte)
	{
		pLwObj->refreshRte= false;
		PRACT_DecodeSettings(pLwObj->resource[SETTINGS_Resource].value.s, &(pLwObj->rte.prAct.settings));
		PRACT_DecodeMask(pLwObj->resource[RUN_MASK_Resource].value.s, &(pLwObj->rte.prAct.runMask));
		PRACT_DecodeMask(pLwObj->resource[STOP_MASK_Resource].value.s, &(pLwObj->rte.prAct.stopMask));
		PRACT_DecodeMask(pLwObj->resource[ALERT_MASK_Resource].value.s, &(pLwObj->rte.prAct.alertMask));
		pLwObj->rte.prAct.recordCurr= pLwObj->resource[ALERT_MASK_Resource].value.i;
	}

	switch(pLwObj->rte.prAct.state)
	{
		case 0:/*idle/ stopped*/
			if(true== pLwObj->rte.prAct.enabled)
			{
				pLwObj->refreshRte= true;
				pLwObj->rte.prAct.state= 1;
			}
			break;
		case 1:
			{
				pLwObj->rte.prAct.state= 2;
				pLwObj->resource[STATUS_Resource].value.i= 0b1;/*running*/
			}
		case 2:/*enabled but waiting to start*/
			{
				int64_t _currTime= (int64_t)time(NULL);
				int64_t _runIn_s= PRACT_SecondsUntilMatched(_currTime, pLwObj->rte.prAct.runMask);
				int64_t _stopIn_s= PRACT_SecondsUntilMatched(_currTime, pLwObj->rte.prAct.stopMask);
				int64_t _alertIn_s= PRACT_SecondsUntilMatched(_currTime, pLwObj->rte.prAct.alertMask);

				if(0== _runIn_s)
				{
					if(0!= _stopIn_s)
					{
						/*append record*/
						PRACT_Record_t _record= {time(NULL), PRACT_RunActivity(pLwObj)};
						QUEUE_FIFO_Push(&(pLwObj->log.queue), (void *)&_record);
						pLwObj->resource[RECORD_HEAD_Resource].value.i++;
						uint32_t _diff= pLwObj->resource[RECORD_HEAD_Resource].value.i- pLwObj->resource[RECORD_TAIL_Resource].value.i;
						if(PRACT_CFG_RECORD_RESOURCE_MAX_COUNT< _diff)
						{
							pLwObj->resource[RECORD_TAIL_Resource].value.i++;
						}
					}
				}

				if(0== _stopIn_s)
				{
					PRACT_StopActivity(pLwObj);
				}

				if(0== _alertIn_s)
				{
					pLwObj->resource[STATUS_Resource].value.i|= 0b10;/*alert flag*/
				}
			}
			break;
		default:
			break;
	}
}


