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
	cbor_stream_t _stream= {_cborBuffer, 0, 0};

	return cbor_serialize_float(&_stream, _data);
}

float DTMON_SampleData(LWOBJ_Obj_t *pLwObj)
{
	float _data= -1;
	switch(pLwObj->instance)
	{
		case BATTERY_DtmonInstance:
			_data= SENSOR_GetValue(VCELL_Sensor);
			break;
//		case TILT_DtmonInstance:
//			_data= SENSOR_GetValue(TILTCOUNT_Sensor);
//			break;
//		case MAGNET_TAMPER_DtmonInstance:
//			_data= SENSOR_GetValue(RSTAMPERCOUNT_Sensor);
//			break;
//		case TAMPER_DtmonInstance:
//			_data= SENSOR_GetValue(TAMPERINCOUNT_Sensor);
//			break;
//		case REVERSE_FLOW_DtmonInstance:
//			_data= SENSOR_GetValue(PIPE_BACKFLOW_Sensor);
//			break;
//		case LARGE_FLOW_DtmonInstance:
//			_data= SENSOR_GetValue(PIPE_FLOWRATE_Sensor);
//			break;
//		case NO_FLOW_DtmonInstance:
//			_data= SENSOR_GetValue(PIPE_FLOWRATE_Sensor);
//			break;
		case LOW_FLOW_DtmonInstance:
			_data= SENSOR_GetValue(PIPE_SLOWFLOWRATE_Sensor);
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

void DTMON_Init(LWOBJ_Obj_t *pLwObj)
{
	for(int i= 0; i< MAX_DtmonInstance; i++)
	{
		/*read only*/
		pLwObj->resource[NAME_DtmonResource].value.string= (char *)DTMON_TEXT[i][0];
		pLwObj->resource[NAME_DtmonResource].valueLen= 	sizeof(DTMON_TEXT[i][0]);
		pLwObj->resource[DESC_DtmonResource].value.string= (char *)DTMON_TEXT[i][1];
		pLwObj->resource[DESC_DtmonResource].valueLen= sizeof(DTMON_TEXT[i][1]);
		/*read write*/
		pLwObj->resource[SETTINGS_DtmonResource].value.string= pLwObj->placeHolder.dtMon.settings;
		pLwObj->resource[SETTINGS_DtmonResource].valueMaxLen= DTMON_CFG_SETTINGS_RESOURCE_MAX_LEN;
		pLwObj->resource[SAMPLING_MASK_DtmonResource].value.string= pLwObj->placeHolder.dtMon.samplingMask;
		pLwObj->resource[SAMPLING_MASK_DtmonResource].valueMaxLen= DTMON_CFG_MASK_RESOURCE_LEN;
		pLwObj->resource[DATA_DtmonResource].value.opaque= pLwObj->placeHolder.dtMon.data;
		pLwObj->resource[DATA_DtmonResource].valueMaxLen= DTMON_CFG_DATA_RESOURCE_LEN;
		pLwObj->resource[REFERENCE_A_DtmonResource].value.opaque= pLwObj->placeHolder.dtMon.referenceA;
		pLwObj->resource[REFERENCE_A_DtmonResource].valueMaxLen= DTMON_CFG_DATA_RESOURCE_LEN;
		pLwObj->resource[REFERENCE_B_DtmonResource].value.opaque= pLwObj->placeHolder.dtMon.referenceB;
		pLwObj->resource[REFERENCE_B_DtmonResource].valueMaxLen= DTMON_CFG_DATA_RESOURCE_LEN;
		pLwObj->resource[REFERENCE_C_DtmonResource].value.opaque= pLwObj->placeHolder.dtMon.referenceC;
		pLwObj->resource[REFERENCE_C_DtmonResource].valueMaxLen= DTMON_CFG_DATA_RESOURCE_LEN;
	}
}

void DTMON_Task(LWOBJ_Obj_t *pLwObj)
{
	if(pLwObj->rte.dtMon.refresh)
	{
		pLwObj->rte.dtMon.refresh= false;
		DTMON_DecodeSettings(pLwObj->resource[SETTINGS_DtmonResource].value.string, &(pLwObj->rte.dtMon.settings));
		MASK_Decode(pLwObj->resource[SAMPLING_MASK_DtmonResource].value.string, &(pLwObj->rte.dtMon.samplingMask));
	}

	switch(pLwObj->rte.dtMon.state)
	{
		case DISABLED_DtmonState:
			if(true== pLwObj->rte.dtMon.enabled)
			{
				pLwObj->rte.dtMon.refresh= true;
				pLwObj->rte.dtMon.state= ENABLED_DtmonState;
			}
			break;
		case ENABLED_DtmonState:
			{
				pLwObj->rte.dtMon.state= RUNNING_DtmonState;
			}
		case RUNNING_DtmonState:
			{
				int64_t _currTime= (int64_t)time(NULL);
				int64_t _timeUntilSample_s= MASK_GetRemainingTime(_currTime, pLwObj->rte.dtMon.samplingMask);

				if(0== _timeUntilSample_s)
				{
					float _data= DTMON_SampleData(pLwObj);
					float _refA= DTMON_DecodeCBORResource(pLwObj->resource[REFERENCE_A_DtmonResource].value.opaque, pLwObj->resource[REFERENCE_A_DtmonResource].valueLen);
					float _refB= DTMON_DecodeCBORResource(pLwObj->resource[REFERENCE_B_DtmonResource].value.opaque, pLwObj->resource[REFERENCE_B_DtmonResource].valueLen);
					float _refC= DTMON_DecodeCBORResource(pLwObj->resource[REFERENCE_C_DtmonResource].value.opaque, pLwObj->resource[REFERENCE_C_DtmonResource].valueLen);

					pLwObj->resource[DATA_DtmonResource].valueLen= DTMON_EncodeCBORResource(_data, pLwObj->resource[DATA_DtmonResource].value.opaque);

					if(true== DTMON_CompareData(_data, _refA, pLwObj->resource[COMPARISON_A_DtmonResource].value.integer))
					{
						pLwObj->resource[STATUS_DtmonResource].value.integer|= 0b1;
					}

					if(true== DTMON_CompareData(_data, _refB, pLwObj->resource[COMPARISON_B_DtmonResource].value.integer))
					{
						pLwObj->resource[STATUS_DtmonResource].value.integer|= 0b10;
					}

					if(true== DTMON_CompareData(_data, _refC, pLwObj->resource[COMPARISON_C_DtmonResource].value.integer))
					{
						pLwObj->resource[STATUS_DtmonResource].value.integer|= 0b100;
					}
				}
			}
			break;
		default:
			break;
	}
}

