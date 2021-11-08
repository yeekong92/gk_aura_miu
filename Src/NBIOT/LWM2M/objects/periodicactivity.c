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
	pLwObj->resource[RUN_MASK_PractResource].value.string= pLwObj->placeHolder.prAct.runMask;
	pLwObj->resource[RUN_MASK_PractResource].valueMaxLen= PRACT_CFG_MASK_RESOURCE_LEN;
	pLwObj->resource[STOP_MASK_PractResource].value.string= pLwObj->placeHolder.prAct.stopMask;
	pLwObj->resource[STOP_MASK_PractResource].valueMaxLen= PRACT_CFG_MASK_RESOURCE_LEN;
	pLwObj->resource[ALERT_MASK_PractResource].value.string= pLwObj->placeHolder.prAct.alertMask;
	pLwObj->resource[ALERT_MASK_PractResource].valueMaxLen= PRACT_CFG_MASK_RESOURCE_LEN;
	pLwObj->resource[CLEAR_MASK_PractResource].value.string= pLwObj->placeHolder.prAct.clearMask;
	pLwObj->resource[CLEAR_MASK_PractResource].valueMaxLen= PRACT_CFG_MASK_RESOURCE_LEN;

	QUEUE_FIFO_Init(&(pLwObj->rte.prAct.queue), (uint8_t *)(pLwObj->rte.prAct.records),
			sizeof(PRACT_Record_t), PRACT_CFG_RECORD_RESOURCE_MAX_COUNT);
}

void PRACT_Task(LWOBJ_Obj_t *pLwObj)
{
	int64_t _currTime= (int64_t)time(NULL);

	if(true== pLwObj->written)
	{
		pLwObj->written= false;
		PRACT_DecodeSettings(pLwObj->resource[SETTINGS_PractResource].value.string, &(pLwObj->rte.prAct.settings));
		MASK_Decode(pLwObj->resource[RUN_MASK_PractResource].value.string, &(pLwObj->rte.prAct.runMask));
		MASK_Decode(pLwObj->resource[STOP_MASK_PractResource].value.string, &(pLwObj->rte.prAct.stopMask));
		MASK_Decode(pLwObj->resource[ALERT_MASK_PractResource].value.string, &(pLwObj->rte.prAct.alertMask));
		MASK_Decode(pLwObj->resource[CLEAR_MASK_PractResource].value.string, &(pLwObj->rte.prAct.clearMask));

		int64_t _maskTime;

		_maskTime= (int64_t)MASK_DecodeTime(pLwObj->rte.prAct.runMask);
		pLwObj->rte.prAct.runTime= (_maskTime>= _currTime)? _maskTime: (int64_t)MASK_DecodeNextTime(pLwObj->rte.prAct.runMask);
		_maskTime= (int64_t)MASK_DecodeTime(pLwObj->rte.prAct.stopMask);
		pLwObj->rte.prAct.stopTime= (_maskTime>= _currTime)? _maskTime: (int64_t)MASK_DecodeNextTime(pLwObj->rte.prAct.stopMask);
		_maskTime= (int64_t)MASK_DecodeTime(pLwObj->rte.prAct.alertMask);
		pLwObj->rte.prAct.alertTime= (_maskTime>= _currTime)? _maskTime: (int64_t)MASK_DecodeNextTime(pLwObj->rte.prAct.alertMask);
		_maskTime= (int64_t)MASK_DecodeTime(pLwObj->rte.prAct.clearMask);
		pLwObj->rte.prAct.clearTime= (_maskTime>= _currTime)? _maskTime: (int64_t)MASK_DecodeNextTime(pLwObj->rte.prAct.clearMask);
	}

	switch(pLwObj->rte.prAct.state)
	{
		case DISABLED_PractState:
			if(true== pLwObj->rte.prAct.enabled)
			{
				pLwObj->rte.prAct.state= ENABLED_PractState;
			}
			break;
		case ENABLED_PractState:
			{
				pLwObj->rte.prAct.state= RUNNING_PractState;
				pLwObj->written= true;/*to update the settings and mask*/
			}
		case RUNNING_PractState:
			{
				if(_currTime>= pLwObj->rte.prAct.runTime)
				{
					DBG_Print("PrAct Run\r\n");
					pLwObj->rte.prAct.runTime= (int64_t)MASK_DecodeNextTime(pLwObj->rte.prAct.runMask);

					if(_currTime>= pLwObj->rte.prAct.stopTime)/*if runTime and stopTime coincide, stopTime take precedent*/
					{
					}
					else
					{
						/*append record*/
						PRACT_Record_t _record= {(uint32_t) _currTime, PRACT_RunActivity(pLwObj)};
						QUEUE_FIFO_Push(&(pLwObj->rte.prAct.queue), (void *)&_record);
						pLwObj->resource[RECORD_HEAD_PractResource].value.integer++;
						uint32_t _diff= pLwObj->resource[RECORD_HEAD_PractResource].value.integer- pLwObj->resource[RECORD_TAIL_PractResource].value.integer;
						if(PRACT_CFG_RECORD_RESOURCE_MAX_COUNT< _diff)
						{
							pLwObj->resource[RECORD_TAIL_PractResource].value.integer++;
						}
					}
				}

				if(_currTime>= pLwObj->rte.prAct.stopTime)
				{
					DBG_Print("PrAct Stop\r\n");
					pLwObj->rte.prAct.stopTime= (int64_t)MASK_DecodeNextTime(pLwObj->rte.prAct.stopMask);
					PRACT_StopActivity(pLwObj);
				}

				if(_currTime>= pLwObj->rte.prAct.alertTime)
				{
					DBG_Print("PrAct Alert\r\n");
					pLwObj->rte.prAct.alertTime= (int64_t)MASK_DecodeNextTime(pLwObj->rte.prAct.alertMask);
					pLwObj->resource[STATUS_PractResource].value.integer|= 0b1;/*alert flag*/
				}

				if(_currTime>= pLwObj->rte.prAct.clearTime)
				{
					DBG_Print("PrAct Clear\r\n");
					pLwObj->rte.prAct.clearTime= (int64_t)MASK_DecodeNextTime(pLwObj->rte.prAct.clearMask);
					pLwObj->resource[STATUS_PractResource].value.integer= 0x0;/*clear status*/
				}
			}
			break;
		default:
			break;
	}
}


