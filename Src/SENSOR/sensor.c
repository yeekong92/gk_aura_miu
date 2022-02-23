/*
 * sensor.c
 *
 *  Created on: 18 Jan 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#include "common.h"
#include "sensor.h"
#include "internalsensor.h"
#include "positionsensor.h"
#include "digitalsensor.h"
#include "batterysensor.h"
#include "flowsensor.h"

static SENSOR_t *pConfig;

float SENSOR_GetValue(SENSOR_Sensor_t _sensorType)
{
	float _value= -1;

	switch(_sensorType)
	{
		case PBMAGCOUNT_Sensor:
			_value= DIGISENSOR_PBMag_GetCount();
			break;
		case TAMPERINCOUNT_Sensor:
			_value= DIGISENSOR_TamperIN_GetCount();
			break;
		case RSTAMPERCOUNT_Sensor:
			_value= DIGISENSOR_RSTamper_GetCount();
			break;
		case INTERNAL_VOLTAGE_Sensor:
			_value= INTSENSOR_Voltage_Get();
			break;
		case INTERNAL_MINVOLTAGE_Sensor:
			_value= INTSENSOR_Voltage_GetMin();
			break;
		case INTERNAL_MAXVOLTAGE_Sensor:
			_value= INTSENSOR_Voltage_GetMax();
			break;
		case INTERNAL_TEMPERATURE_Sensor:
			_value= INTSENSOR_Temperature_Get();
			break;
		case INTERNAL_MINTEMPERATURE_Sensor:
			_value= INTSENSOR_Temperature_GetMin();
			break;
		case INTERNAL_MAXTEMPERATURE_Sensor:
			_value= INTSENSOR_Temperature_GetMax();
			break;
		case CELLCAPACITY_Sensor:
			_value= BATTSENSOR_GetCapacity();
			break;
		case AVECURRENT_Sensor:
			_value= BATTSENSOR_GetAvgCurrent();
			break;
		case VCELL_Sensor:
			_value= BATTSENSOR_GetVCell();
			break;
		case VCELLAVG_Sensor:
			_value= BATTSENSOR_GetAvgVCell();
			break;
		case POSITION_X_Sensor:
			_value= POSSENSOR_X_Get();
			break;
		case POSITION_Y_Sensor:
			_value= POSSENSOR_Y_Get();
			break;
		case POSITION_Z_Sensor:
			_value= POSSENSOR_Z_Get();
			break;
		case TILTCOUNT_Sensor:
			_value= POSSENSOR_Tilt_GetCount();
			break;
		case PIPE_FLOWRATE_Sensor:
			_value= FLOWSENSOR_Get(FLOWRATE_FlowStats);
			break;
		case PIPE_MINFLOWRATE_Sensor:
			_value= FLOWSENSOR_Get(FLOWRATEMIN_FlowStats);
			break;
		case PIPE_MAXFLOWRATE_Sensor:
			_value= FLOWSENSOR_Get(FLOWRATEMAX_FlowStats);
			break;
		case PIPE_SLOWFLOWRATE_Sensor:
			_value= FLOWSENSOR_Get(FLOWRATESLOW_FlowStats);
			break;
		case PIPE_BACKFLOW_Sensor:
			_value= FLOWSENSOR_Get(BACKFLOW_FlowStats);
			break;
		case PIPE_MAXBACKFLOW_Sensor:
			_value= FLOWSENSOR_Get(BACKFLOWMAX_FlowStats);
			break;
		default:
			break;
	}

	//DBG_Print("sensor %d, value:%u.\r\n", (uint32_t)_sensorType, (uint32_t)_value);
	return _value;
}

void SENSOR_ClearValue(SENSOR_Sensor_t _sensorType)
{
	switch(_sensorType)
	{
		case PBMAGCOUNT_Sensor:
			DIGISENSOR_PBMag_ClearCount();
			DIGISENSOR_PBMag_SetFlag(false);
			break;
		case TAMPERINCOUNT_Sensor:
			DIGISENSOR_TamperIN_ClearCount();
			DIGISENSOR_TamperIN_SetFlag(false);
			break;
		case RSTAMPERCOUNT_Sensor:
			DIGISENSOR_RSTamper_ClearCount();
			DIGISENSOR_RSTamper_SetFlag(false);
			break;
		case TILTCOUNT_Sensor:
			POSSENSOR_Tilt_ClearCount();
			POSSENSOR_Tilt_SetFlag(false);
			break;
		default:
			break;
	}
}

uint8_t SENSORS_GetStatusCode(void)
{
	/* 0: tilt
	 * 1: magnet tamper
	 * 2: backflow
	 * 3: low battery
	 * 4: normal tamper
	 * 5: burst pipe
	 * 6: empty pipe
	 * 7: leak
	 * */
	uint8_t _statusCode= 0;

	_statusCode|= (true== POSSENSOR_Tilt_GetFlag())? 1<< 0: 0;
	_statusCode|= ((true== DIGISENSOR_RSTamper_GetFlag())||(true== DIGISENSOR_PBMag_GetFlag()))? 1<< 1: 0;
	//_statusCode|= (true== FLOWSENSOR_BackFlow_GetFlag())? 1<< 2: 0;
	_statusCode|= (true== INTSENSOR_Voltage_GetFlag())? 1<< 3: 0;
	_statusCode|= (true== DIGISENSOR_TamperIN_GetFlag())? 1<< 4: 0;
	//_statusCode|= (true== FLOWSENSOR_Burst_GetFlag())? 1<< 5: 0;
	//_statusCode|= (true== FLOWSENSOR_NoConsumption_GetFlag())? 1<< 6: 0;
	//_statusCode|= (true== FLOWSENSOR_Leakage_GetFlag())? 1<< 7: 0;

	return _statusCode;//(_statusCode& pConfig->statusEnabledMask);
}

void SENSORS_SetStatusCode(uint8_t _value)
{
	POSSENSOR_Tilt_SetFlag((0b00000001& _value)? true: false);
	DIGISENSOR_RSTamper_SetFlag((0b00000010& _value)? true: false);
	DIGISENSOR_PBMag_SetFlag((0b00000010& _value)? true: false);
	//FLOWSENSOR_BackFlow_SetFlag((0b00000100& _value)? true: false);
	INTSENSOR_Voltage_SetFlag((0b00001000& _value)? true: false);
	DIGISENSOR_TamperIN_SetFlag((0b00010000& _value)? true: false);
	//FLOWSENSOR_Burst_SetFlag((0b00100000& _value)? true: false);
	//FLOWSENSOR_NoConsumption_SetFlag((0b01000000& _value)? true: false);
	//FLOWSENSOR_Leakage_SetFlag((0b10000000& _value)? true: false);
}

void SENSOR_HibernateBattSensor(bool _true)
{
	BATTSENSOR_Hibernate(_true, (true== _true)? LOW_BattSensorGain: HIGH_BattSensorGain);
}

void SENSOR_TLVRequest(TLV_t *_tlv)
{
	_tlv->rv[0]= SUCCESS;
	_tlv->rl= 1;

	switch(_tlv->t)
	{
		case GET_VALUE_SensorTLVTag:
			{
				_tlv->rv[_tlv->rl++]= _tlv->v[0];

				float _value= SENSOR_GetValue(_tlv->v[0]);
				memcpy(_tlv->rv+ _tlv->rl, (uint8_t *)&_value, 4);
				_tlv->rl+= sizeof(float);
			}
			break;

		case GET_ALL_VALUES_SensorTLVTag:
			{
				for(int i= 0; i< MAX_Sensor; i++)
				{
					float _value= SENSOR_GetValue(i);
					memcpy(_tlv->rv+ _tlv->rl+ (i* 4), (uint8_t *)&_value, 4);
					_tlv->rl+= sizeof(float);
				}
			}
			break;

		case CLEAR_VALUE_SensorTLVTag:
			{
				SENSOR_ClearValue(_tlv->v[0]);
			}
			break;

		default:
			_tlv->rv[0]= ERROR;
			break;
	}
}

void SENSOR_Init(SENSOR_t *_config)
{
	pConfig= _config;

	if(ERROR== CFG_ReadSingleStruct((uint8_t *)pConfig, sizeof(SENSOR_t), CFG_CONFIG_ADDRESS_SENSOR))
	{
		pConfig->minADCSensorsBackOffPeriod= 30000;
		pConfig->battery.RSense= 0.1;/*in ohm*/
		pConfig->battery.designCapacity= 19.0;/*in Ah*/
		//pConfig->lowThreshold=
		//pConfig->lowDebounce=
		pConfig->flow.samplingPeriod_s= 5;
		pConfig->flow.burstThreshold_m3=(3500/3600.0);
		pConfig->flow.burstSamplingInterval_s= 604800;
		pConfig->flow.noConsumpSamplingInterval_s= 604800;
		pConfig->flow.leakageThreshold_m3= (16/ 3600.0);
		pConfig->flow.leakageSamplingInterval_s= 604800;
		pConfig->flow.backflowThreshold= 60;
		pConfig->position.intArmedThreshold= 0x36;//0x3E/*80 degree*//*region of which 6D interrupt is generated*/
		pConfig->position.intDisarmedThreshold= 0x1F;/*30 degree*//*clearance from threshold of which 6d interrupt of the axis need to be disabled*/
	}

	switch(pConfig->version)/*config migration*/
	{
		case 0x01:
		/*no break in-between*/
		default:
			pConfig->version= CFG_CONFIG_ADDRESS_SENSOR;
			break;
	}

	POSSENSOR_Init();
	DIGISENSOR_Init();
	INTSENSOR_Init();
	BATTSENSOR_Init();
	FLOWSENSOR_Init();
}

void SENSOR_Task(void)
{
	POSSENSOR_Task();
	DIGISENSOR_Task();
	INTSENSOR_Task();
	BATTSENSOR_Task();
	FLOWSENSOR_Task();

//	if(true== SYS_IsAwake(SENSOR_TaskId))
//	{
//		uint16_t _x, _y, _z;
//		POSSENSOR_XYZ_Get(&_x, &_y, &_z);
//		DBG_Print("\r\n------------------------------------\r\n");
//		DBG_Print("-------------- Counter: %u, CurrentConsumed: %u mA.\r\n", BATTSENSOR_GetQH(), (uint32_t)(BATTSENSOR_GetCurrentUsed()* 1000));
//		DBG_Print("-------------- RepCap: %u, RepSOC: %u %.\r\n", BATTSENSOR_GetRepSOC(), BATTSENSOR_GetRepCap());
//		DBG_Print("-------------- VCell: %u mV, AvgVCell: %u mV.\r\n", (int32_t)BATTSENSOR_GetVCell(), (int32_t)BATTSENSOR_GetAvgVCell());
//		DBG_Print("-------------- Current: %d uA, AvgCurrent: %d uA.\r\n", (int32_t)BATTSENSOR_GetCurrent(), (int32_t)BATTSENSOR_GetAvgCurrent());
//		DBG_Print("-------------- BTemp: %d C, BAvgTemp: %d C.\r\n", (int32_t)BATTSENSOR_GetTemperature(), (int32_t)BATTSENSOR_GetAvgTemperature());
//		DBG_Print("-------------- IntTemp: %d C.\r\n", (int32_t)INTSENSOR_Temperature_Get());
//		DBG_Print("-------------- X: %u , Y: %u , Z: %u .\r\n", _x, _y, _z);
//		DBG_Print("------------------------------------\r\n");
//		SYS_Sleep(SENSOR_TaskId, 20000);
//	}
}

uint8_t SENSOR_TaskState(void)
{
	return (POSSENSOR_TaskState()| DIGISENSOR_TaskState()| INTSENSOR_TaskState()| BATTSENSOR_TaskState()| FLOWSENSOR_TaskState());
}
