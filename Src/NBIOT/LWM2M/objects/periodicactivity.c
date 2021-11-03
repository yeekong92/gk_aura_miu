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
		case TEMPERATURE_PractInstance:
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
	for(int i= 0; i< MAX_PractInstance; i++)
	{
		/*read only*/
		pLwObj->resource[NAME_PractResource].value.string= (char *)PRACT_TEXT[i][0];
		pLwObj->resource[NAME_PractResource].valueLen= sizeof(PRACT_TEXT[i][0]);
		pLwObj->resource[DESC_PractResource].value.string= (char *)PRACT_TEXT[i][1];
		pLwObj->resource[DESC_PractResource].valueLen= sizeof(PRACT_TEXT[i][1]);
		/*read write*/
		pLwObj->resource[SETTINGS_PractResource].value.string= pLwObj->placeHolder.prAct.settings;
		pLwObj->resource[SETTINGS_PractResource].valueMaxLen= PRACT_CFG_SETTINGS_RESOURCE_MAX_LEN;
		pLwObj->resource[RUN_MASK_PractResource].value.string= pLwObj->placeHolder.prAct.runMask;
		pLwObj->resource[RUN_MASK_PractResource].valueMaxLen= PRACT_CFG_MASK_RESOURCE_LEN;
		pLwObj->resource[STOP_MASK_PractResource].value.string= pLwObj->placeHolder.prAct.stopMask;
		pLwObj->resource[STOP_MASK_PractResource].valueMaxLen= PRACT_CFG_MASK_RESOURCE_LEN;
		pLwObj->resource[ALERT_MASK_PractResource].value.string= pLwObj->placeHolder.prAct.alertMask;
		pLwObj->resource[ALERT_MASK_PractResource].valueMaxLen= PRACT_CFG_MASK_RESOURCE_LEN;

		QUEUE_FIFO_Init(&(pLwObj->rte.prAct.queue), (uint8_t *)(pLwObj->rte.prAct.records),
				sizeof(PRACT_Record_t), PRACT_CFG_RECORD_RESOURCE_MAX_COUNT);
	}
}

void PRACT_Task(LWOBJ_Obj_t *pLwObj)
{
	if(true== pLwObj->rte.prAct.refresh)
	{
		pLwObj->rte.prAct.refresh= false;
		PRACT_DecodeSettings(pLwObj->resource[SETTINGS_PractResource].value.string, &(pLwObj->rte.prAct.settings));
		MASK_Decode(pLwObj->resource[RUN_MASK_PractResource].value.string, &(pLwObj->rte.prAct.runMask));
		MASK_Decode(pLwObj->resource[STOP_MASK_PractResource].value.string, &(pLwObj->rte.prAct.stopMask));
		MASK_Decode(pLwObj->resource[ALERT_MASK_PractResource].value.string, &(pLwObj->rte.prAct.alertMask));
	}

	switch(pLwObj->rte.prAct.state)
	{
		case DISABLED_PractState:
			if(true== pLwObj->rte.prAct.enabled)
			{
				pLwObj->rte.prAct.refresh= true;
				pLwObj->rte.prAct.state= ENABLED_PractState;
			}
			break;
		case ENABLED_PractState:
			{
				pLwObj->rte.prAct.state= RUNNING_PractState;
			}
		case RUNNING_PractState:
			{
				int64_t _currTime= (int64_t)time(NULL);
				int64_t _timeUntilRun_s= MASK_GetRemainingTime(_currTime, pLwObj->rte.prAct.runMask);
				int64_t _timeUntilStop_s= MASK_GetRemainingTime(_currTime, pLwObj->rte.prAct.stopMask);
				int64_t _timeUntilAlert_s= MASK_GetRemainingTime(_currTime, pLwObj->rte.prAct.alertMask);

				if(0== _timeUntilRun_s)
				{
					if(0!= _timeUntilStop_s)
					{
						/*append record*/
						PRACT_Record_t _record= {time(NULL), PRACT_RunActivity(pLwObj)};
						QUEUE_FIFO_Push(&(pLwObj->rte.prAct.queue), (void *)&_record);
						pLwObj->resource[RECORD_HEAD_PractResource].value.integer++;
						uint32_t _diff= pLwObj->resource[RECORD_HEAD_PractResource].value.integer- pLwObj->resource[RECORD_TAIL_PractResource].value.integer;
						if(PRACT_CFG_RECORD_RESOURCE_MAX_COUNT< _diff)
						{
							pLwObj->resource[RECORD_TAIL_PractResource].value.integer++;
						}
					}
				}

				if(0== _timeUntilStop_s)
				{
					PRACT_StopActivity(pLwObj);
				}

				if(0== _timeUntilAlert_s)
				{
					pLwObj->resource[STATUS_PractResource].value.integer|= 0b1;/*alert flag*/
				}
			}
			break;
		default:
			break;
	}
}


