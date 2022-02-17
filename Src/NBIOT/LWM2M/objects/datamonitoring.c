/*
 * datamonitoring.c
 *
 *  Created on: 2 Nov 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#include "common.h"
#include "lwm2m.h"
#include "lwobject.h"
#include "sensor.h"
#include "datamonitoring.h"
#include "cbor.h"

void DTMON_DecodeSettings(char *_stringResource, DTMON_Settings_t * _settings)
{
}

float DTMON_DecodeCBORResource(uint8_t *_cborResource, uint16_t _cborResourceLen)
{
	float _data;
	cbor_stream_t _stream= {_cborResource, _cborResourceLen, 0};

	cbor_deserialize_float(&_stream, 0, &_data);

	return _data;
}

uint16_t DTMON_EncodeCBORResource(float _data, uint8_t *_cborBuffer)
{
	cbor_stream_t _stream;
	uint8_t *_buf= _cborBuffer;
	uint16_t _size= DTMON_CFG_DATA_REF_RESOURCE_LEN;

	cbor_init(&_stream, _buf, _size+ 1);/*+1, might be  a bug on cbor lib*/

	return cbor_serialize_float(&_stream, _data);
}

float DTMON_SampleData(LWOBJ_Obj_t *pLwObj)
{
	float _data= -1;
	switch(pLwObj->instance)
	{
		case TAMPER_DtmonInstance:
			_data= SENSOR_GetValue(TAMPERINCOUNT_Sensor);
			break;
		case BATTERY_CAPACITY_DtmonInstance:
			_data= SENSOR_GetValue(VCELL_Sensor);
			break;
		case LOW_FLOW_DtmonInstance:
			_data= SENSOR_GetValue(PIPE_SLOWFLOWRATE_Sensor);
			break;
		case REVERSE_FLOW_DtmonInstance:
			_data= SENSOR_GetValue(PIPE_BACKFLOW_Sensor);
			break;
		default:
			break;
	}
	return _data;
}

bool DTMON_CompareData(float _data, float _reference, DTMON_DtmonComparison_t _comparison)
{
	switch(_comparison)
	{
		case NONE_DtmonComparison:
			return false;

		case DATA_GREATER_THAN_REF_DtmonComparison:
			return (_data> _reference)? true: false;

		case DATA_GREATER_THAN_OR_EQUAL_TO_REF_DtmonComparison:
			return (_data>= _reference)? true: false;

		case DATA_LESS_THAN_REF_DtmonComparison:
			return (_data< _reference)? true: false;

		case DATA_LESS_THAN_OR_EQUAL_TO_REF_DtmonComparison:
			return (_data<= _reference)? true: false;

		case DATA_EQUALS_TO_REF_DtmonComparison:
			return (_data= _reference)? true: false;

		case DATA_NOT_EQUAL_TO_REF_DtmonComparison:
			return (_data!= _reference)? true: false;

		default:
			return false;
	}
}

void DTMON_RefreshResources(LWOBJ_Obj_t *pLwObj)
{
	DTMON_DecodeSettings(pLwObj->resource[SETTINGS_DtmonResource].value.string, &(pLwObj->rte.dtMon->settings));
	pLwObj->rte.dtMon->samplingStartMask= OBJUTIL_Mask_Decode(pLwObj->resource[SAMPLING_START_MASK_DtmonResource].value.string);

	if(WAIT_START_DtmonState< pLwObj->rte.dtMon->state)
	{
		/*already running, we need to adjust nextSample time*/
		pLwObj->rte.dtMon->nextSamplingTime= OBJUTIL_ComputeNextTime(SYS_GetTimestamp_s(), pLwObj->rte.dtMon->startSamplingTime, pLwObj->resource[SAMPLING_INTERVAL_DtmonResource].value.integer);
	}
	else
	{
		/*re-start*/
		pLwObj->rte.dtMon->state= STOPPED_DtmonState;
	}

	if(STOPPED_DtmonState== pLwObj->rte.dtMon->state)
	{
		/*fill initial data*/
		float _data= DTMON_SampleData(pLwObj);
		pLwObj->resource[DATA_DtmonResource].valueLen= DTMON_EncodeCBORResource(_data, pLwObj->resource[DATA_DtmonResource].value.opaque);
		pLwObj->rte.dtMon->prevData= _data;
	}
}

void DTMON_NotifyResource(LWOBJ_Obj_t *pLwObj, uint8_t _resourceNo, bool _force)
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

void DTMON_Init(LWOBJ_Obj_t *pLwObj)
{
	int i= pLwObj->instance;

	/*read only*/
	pLwObj->resource[NAME_DtmonResource].value.string= (char *)DTMON_TEXT[i][0];
	pLwObj->resource[NAME_DtmonResource].valueLen= 	sizeof(DTMON_TEXT[i][0]);
	pLwObj->resource[DESC_DtmonResource].value.string= (char *)DTMON_TEXT[i][1];
	pLwObj->resource[DESC_DtmonResource].valueLen= sizeof(DTMON_TEXT[i][1]);
	/*read write*/
//	pLwObj->resource[SETTINGS_DtmonResource].value.string= pLwObj->placeHolder.dtMon.settings;
//	pLwObj->resource[SETTINGS_DtmonResource].valueLen= strlen(pLwObj->placeHolder.dtMon.settings);
//	pLwObj->resource[SETTINGS_DtmonResource].valueMaxLen= DTMON_CFG_SETTINGS_RESOURCE_MAX_LEN;
//	pLwObj->resource[SAMPLING_START_MASK_DtmonResource].value.string= pLwObj->placeHolder.dtMon.samplingStartMask;
	pLwObj->resource[SAMPLING_START_MASK_DtmonResource].valueLen= strlen(pLwObj->resource[SAMPLING_START_MASK_DtmonResource].value.string);
//	pLwObj->resource[SAMPLING_START_MASK_DtmonResource].valueMaxLen= DTMON_CFG_MASK_RESOURCE_LEN;
//	pLwObj->resource[DATA_DtmonResource].value.opaque= pLwObj->placeHolder.dtMon.data;
//	pLwObj->resource[DATA_DtmonResource].valueLen= DTMON_CFG_DATA_REF_RESOURCE_LEN;
//	pLwObj->resource[DATA_DtmonResource].valueMaxLen= DTMON_CFG_DATA_REF_RESOURCE_LEN;
//	pLwObj->resource[REFERENCE_A_DtmonResource].value.opaque= pLwObj->placeHolder.dtMon.referenceA;
//	pLwObj->resource[REFERENCE_A_DtmonResource].valueLen= DTMON_CFG_DATA_REF_RESOURCE_LEN;
//	pLwObj->resource[REFERENCE_A_DtmonResource].valueMaxLen= DTMON_CFG_DATA_REF_RESOURCE_LEN;
//	pLwObj->resource[REFERENCE_B_DtmonResource].value.opaque= pLwObj->placeHolder.dtMon.referenceB;
//	pLwObj->resource[REFERENCE_B_DtmonResource].valueLen= DTMON_CFG_DATA_REF_RESOURCE_LEN;
//	pLwObj->resource[REFERENCE_B_DtmonResource].valueMaxLen= DTMON_CFG_DATA_REF_RESOURCE_LEN;
//	pLwObj->resource[REFERENCE_C_DtmonResource].value.opaque= pLwObj->placeHolder.dtMon.referenceC;
//	pLwObj->resource[REFERENCE_C_DtmonResource].valueLen= DTMON_CFG_DATA_REF_RESOURCE_LEN;
//	pLwObj->resource[REFERENCE_C_DtmonResource].valueMaxLen= DTMON_CFG_DATA_REF_RESOURCE_LEN;

	DTMON_RefreshResources(pLwObj);
}

time_t DTMON_Task(LWOBJ_Obj_t *pLwObj, time_t _currTime, uint64_t _currMask)
{
	time_t _sleepTime= OBJUTIL_CFG_MAX_SLEEP_TIME_S;

	if(pLwObj->written)
	{
		pLwObj->written= false;
		DTMON_RefreshResources(pLwObj);
	}

	switch(pLwObj->rte.dtMon->state)
	{
		case STOPPED_DtmonState:
			pLwObj->rte.dtMon->startSamplingTime= OBJUTIL_Mask_GetMatchedTime(_currTime, _currMask, pLwObj->rte.dtMon->samplingStartMask);
			pLwObj->rte.dtMon->state= WAIT_START_DtmonState;
			//DBG_Print("dtMon.startSamplingTime: %s\r\n", asctime(localtime(&(pLwObj->rte.dtMon->startSamplingTime))));

		case WAIT_START_DtmonState:
			if(_currTime< pLwObj->rte.dtMon->startSamplingTime)
			{
				_sleepTime=	OBJUTIL_GetSmallerTime(_sleepTime, _currTime, pLwObj->rte.dtMon->startSamplingTime);
				break;
			}
			pLwObj->rte.dtMon->nextSamplingTime= pLwObj->rte.dtMon->startSamplingTime;
			pLwObj->rte.dtMon->stopSamplingTime= pLwObj->rte.dtMon->startSamplingTime+ pLwObj->resource[SAMPLING_RUN_PERIOD_DtmonResource].value.integer;
			pLwObj->rte.dtMon->state= STARTED_DtmonState;

		case STARTED_DtmonState:
			if(_currTime>= pLwObj->rte.dtMon->nextSamplingTime)
			{
				pLwObj->rte.dtMon->nextSamplingTime= OBJUTIL_ComputeNextTime(_currTime, pLwObj->rte.dtMon->startSamplingTime, pLwObj->resource[SAMPLING_INTERVAL_DtmonResource].value.integer);
				DBG_Print("Dtmon Sampled\r\n");// currTime: %llu _currMask: %llu\r\n", _currTime, _currMask);

				float _data= DTMON_SampleData(pLwObj);
				float _refA= DTMON_DecodeCBORResource(pLwObj->resource[REFERENCE_A_DtmonResource].value.opaque, pLwObj->resource[REFERENCE_A_DtmonResource].valueLen);
				float _refB= DTMON_DecodeCBORResource(pLwObj->resource[REFERENCE_B_DtmonResource].value.opaque, pLwObj->resource[REFERENCE_B_DtmonResource].valueLen);
				float _refC= DTMON_DecodeCBORResource(pLwObj->resource[REFERENCE_C_DtmonResource].value.opaque, pLwObj->resource[REFERENCE_C_DtmonResource].valueLen);

				pLwObj->resource[DATA_DtmonResource].valueLen= DTMON_EncodeCBORResource(_data, pLwObj->resource[DATA_DtmonResource].value.opaque);

				if(_data!= pLwObj->rte.dtMon->prevData)
				{
					pLwObj->rte.dtMon->prevData= _data;
					DTMON_NotifyResource(pLwObj, DATA_DtmonResource, false);
				}

				int _currResult= 0;
				if(true== DTMON_CompareData(_data, _refA, pLwObj->resource[COMPARISON_A_DtmonResource].value.integer))
				{
					_currResult|= 0b1;
				}

				if(true== DTMON_CompareData(_data, _refB, pLwObj->resource[COMPARISON_B_DtmonResource].value.integer))
				{
					_currResult|= 0b10;
				}

				if(true== DTMON_CompareData(_data, _refC, pLwObj->resource[COMPARISON_C_DtmonResource].value.integer))
				{
					_currResult|= 0b100;
				}

				if(_currResult!= pLwObj->rte.dtMon->prevResultValue)
				{
					pLwObj->rte.dtMon->prevResultValue= _currResult;
					/*append result*/
					DTMON_Result_t _result=  {pLwObj->rte.dtMon->resultIndex, (uint32_t) SYS_GetTimestamp_s(), _currResult};
					LOGGER_WriteSync(&(pLwObj->rte.dtMon->log), (void *)&_result);
					pLwObj->rte.dtMon->resultIndex++;
					DTMON_NotifyResource(pLwObj, RESULTS_DtmonResource, false);
				}
			}
			_sleepTime= OBJUTIL_GetSmallerTime(_sleepTime, _currTime, pLwObj->rte.dtMon->nextSamplingTime);


			if(_currTime>= pLwObj->rte.dtMon->stopSamplingTime)
			{
				DBG_Print("Dtmon Stop. \r\n");
				pLwObj->rte.dtMon->state= STOPPED_DtmonState;
				_sleepTime= OBJUTIL_CFG_MIN_SLEEP_TIME_S;/*to immediately start next cycle to check for start condition*/
			}
			_sleepTime= OBJUTIL_GetSmallerTime(_sleepTime, _currTime, pLwObj->rte.dtMon->stopSamplingTime);

			break;
		default:
			break;
	}

	return _sleepTime;
}

