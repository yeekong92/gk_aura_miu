/*
 * periodicactivity.c
 *
 *  Created on: 28 Oct 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#include "common.h"
#include "lwm2m.h"
#include "cbor.h"
#include "lwobject.h"
#include "sensor.h"
#include "periodicactivity.h"

void PRACT_DecodeSettings(char *_stringResource, PRACT_Settings_t * _settings)
{
	if(NULL!= strstr(_stringResource, "-m3"))
	{
		_settings->mtrReadingType= M3_MeterReadingType;
	}
	else if(NULL!= strstr(_stringResource, "-pulser"))
	{
		_settings->mtrReadingType= PULSER_COUNT_MeterReadingType;
	}
	else
	{
		_settings->mtrReadingType= LITER_MeterReadingType;
	}
}

float PRACT_RunActivity(LWOBJ_Obj_t *pLwObj)
{
	float _record= -1;
	switch(pLwObj->instance)
	{
		case METER_READING_PractInstance:
			_record= PULSER_Value_Get()/ 1.0;/*convert to float*/
			break;
		case BATTERY_LEVEL_PractInstance:
			_record= SENSOR_GetValue(VCELL_Sensor);
			break;
		case NETWORK_STATUS_PractInstance:
			break;
		default:
			break;
	}
	return _record;
}

void PRACT_StopActivity(LWOBJ_Obj_t *pLwObj)
{
}

void PRACT_RefreshResources(LWOBJ_Obj_t *pLwObj)
{
	PRACT_DecodeSettings(pLwObj->resource[SETTINGS_PractResource].value.string, &(pLwObj->rte.prAct.settings));
	pLwObj->rte.prAct.startMask= MASK_Decode(pLwObj->resource[START_MASK_PractResource].value.string);
	pLwObj->rte.prAct.recordDispatchStartMask= MASK_Decode(pLwObj->resource[RECORD_DISPATCH_START_MASK_PractResource].value.string);

	if(STOPPED_PractState< pLwObj->rte.prAct.state)
	{
		/*already running, we need to adjust nextSample time*/

		/*complex calculation to cater for RTC changed*/
		int64_t _currTime= SYS_GetTimestamp_s();
		uint32_t _multiplier= (_currTime/ pLwObj->resource[PERIODIC_INTERVAL_PractResource].value.integer);
		_multiplier+= (0== (_currTime% pLwObj->resource[PERIODIC_INTERVAL_PractResource].value.integer))? 1: 2;
		pLwObj->rte.prAct.nextRunTime= _multiplier* pLwObj->resource[PERIODIC_INTERVAL_PractResource].value.integer;
	}
}

void PRACT_NotifyResource(LWOBJ_Obj_t *pLwObj, uint8_t _resourceNo, bool _force)
{
	if((false== _force) && (false== pLwObj->resource[_resourceNo].observe))
	{
		return;
	}
	else
	{
		pLwObj->resource[_resourceNo].notify= true;
	}
}

void PRACT_Init(LWOBJ_Obj_t *pLwObj)
{
	int i= pLwObj->instance;

	/*read only*/
	pLwObj->resource[NAME_PractResource].value.string= (char *)PRACT_TEXT[i][0];
	pLwObj->resource[NAME_PractResource].valueLen= sizeof(PRACT_TEXT[i][0]);
	pLwObj->resource[DESC_PractResource].value.string= (char *)PRACT_TEXT[i][1];
	pLwObj->resource[DESC_PractResource].valueLen= sizeof(PRACT_TEXT[i][1]);
	/*read write*/
	pLwObj->resource[SETTINGS_PractResource].value.string= pLwObj->placeHolder.prAct.settings;
	pLwObj->resource[SETTINGS_PractResource].valueMaxLen= PRACT_CFG_SETTINGS_RESOURCE_MAX_LEN;
	pLwObj->resource[START_MASK_PractResource].value.string= pLwObj->placeHolder.prAct.startMask;
	pLwObj->resource[START_MASK_PractResource].valueMaxLen= PRACT_CFG_MASK_RESOURCE_LEN;
	pLwObj->resource[RECORD_DISPATCH_START_MASK_PractResource].value.string= pLwObj->placeHolder.prAct.recordDispatchStartMask;
	pLwObj->resource[RECORD_DISPATCH_START_MASK_PractResource].valueMaxLen= PRACT_CFG_MASK_RESOURCE_LEN;

	PRACT_RefreshResources(pLwObj);
}

void PRACT_Task(LWOBJ_Obj_t *pLwObj)
{
	uint64_t _currMask= RTC_DateTime_GetBCDMask();
	int64_t _currTime= SYS_GetTimestamp_s();

	if(_currTime== pLwObj->rte.prAct.prevTime)
	{
		return;
	}
	else
	{
		pLwObj->rte.prAct.prevTime= _currTime;
	}

	if(true== pLwObj->written)
	{
		pLwObj->written= false;
		PRACT_RefreshResources(pLwObj);
	}

	switch(pLwObj->rte.prAct.state)
	{
		case STOPPED_PractState:
			if(true!= MASK_IsMatched(&_currMask, &(pLwObj->rte.prAct.startMask)))
			{
				break;
			}
			pLwObj->rte.prAct.startTime= pLwObj->rte.prAct.nextRunTime= _currTime;
			pLwObj->rte.prAct.stopTime= pLwObj->rte.prAct.startTime+ pLwObj->resource[RUN_PERIOD_PractResource].value.integer;
			pLwObj->rte.prAct.nextRecordDistpatchTime= 0;
			pLwObj->rte.prAct.state= STARTED_PractState;
		case STARTED_PractState:
			if(_currTime>= pLwObj->rte.prAct.nextRunTime)
			{
				DBG_Print("PrAct Run. \r\n");

				/*complex calculation to cater for RTC changed*/
				uint32_t _multiplier= (_currTime/ pLwObj->resource[PERIODIC_INTERVAL_PractResource].value.integer);
				_multiplier+= (0== (_currTime% pLwObj->resource[PERIODIC_INTERVAL_PractResource].value.integer))? 1: 2;
				pLwObj->rte.prAct.nextRunTime= _multiplier* pLwObj->resource[PERIODIC_INTERVAL_PractResource].value.integer;

				/*append record*/
				PRACT_Record_t _record= {(uint32_t) SYS_GetTimestamp_s(), PRACT_RunActivity(pLwObj)};
				LOGGER_WriteSync(&(pLwObj->rte.prAct.log), (void *)&_record);
				pLwObj->resource[RECORD_HEAD_PractResource].value.integer++;
				//PRACT_NotifyResource(pLwObj, RECORD_PractResource, false);
				PRACT_NotifyResource(pLwObj, RECORD_HEAD_PractResource, false);

				uint32_t _diff= pLwObj->resource[RECORD_HEAD_PractResource].value.integer- pLwObj->resource[RECORD_TAIL_PractResource].value.integer;
				if(PRACT_CFG_RECORD_RESOURCE_MAX_COUNT< _diff)
				{
					pLwObj->resource[RECORD_TAIL_PractResource].value.integer++;
					PRACT_NotifyResource(pLwObj, RECORD_TAIL_PractResource, false);

					if(pLwObj->resource[RECORD_READ_PractResource].value.integer< pLwObj->resource[RECORD_TAIL_PractResource].value.integer)
					{
						pLwObj->resource[RECORD_READ_PractResource].value.integer= pLwObj->resource[RECORD_TAIL_PractResource].value.integer;
						PRACT_NotifyResource(pLwObj, RECORD_READ_PractResource, false);
					}
				}
			}

			if(_currTime>= pLwObj->rte.prAct.stopTime)
			{
				DBG_Print("PrAct Stop. \r\n");
				PRACT_StopActivity(pLwObj);
				pLwObj->rte.prAct.state= STOPPED_PractState;
			}
			break;

		default:
			break;
	}

	bool _dispatch= false;
	if(0== pLwObj->rte.prAct.nextRecordDistpatchTime)
	{
		if(true== MASK_IsMatched(&_currMask, &(pLwObj->rte.prAct.recordDispatchStartMask)))
		{
			_dispatch= true;
		}
	}
	else if(_currTime>= pLwObj->rte.prAct.nextRecordDistpatchTime)
	{
		_dispatch= true;
	}

	if(true== _dispatch)
	{
		DBG_Print("PrAct Dispatch. \r\n");

		/*complex calculation to cater for RTC changed*/
		uint32_t _multiplier= (_currTime/ pLwObj->resource[RECORD_DISPATCH_PERIODIC_INTERVAL_PractResource].value.integer);
		_multiplier+= (0== (_currTime% pLwObj->resource[RECORD_DISPATCH_PERIODIC_INTERVAL_PractResource].value.integer))? 1: 2;
		pLwObj->rte.prAct.nextRecordDistpatchTime= _multiplier* pLwObj->resource[RECORD_DISPATCH_PERIODIC_INTERVAL_PractResource].value.integer;

		PRACT_NotifyResource(pLwObj, RECORD_PractResource, true);/*force notify Record resource*/
	}
}


