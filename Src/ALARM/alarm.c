/*
 * alarm.c
 *
 *  Created on: 4 Oct 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#include "common.h"
#include "alarm.h"

static ALARM_AlarmObject_t *pAlarm;
static MGT_TaskState_t eTaskState= TaskStateRun;
static ALARM_AlarmOpState_t eState= RUN_AlarmOpState;

static bool ALARM_Compare(ALARM_AlarmThreshold_t _thresholdType, float _value, float _threshold)
{
	bool _result;
	switch(_thresholdType)
	{
		case NONE_AlarmThreshold:
			_result= true;
			break;

		case ABOVE_AlarmThreshold:
			_result= (_value> _threshold)? true: false;
			break;

		case ABOVE_AND_EQUAL_AlarmThreshold:
			_result= (_value>= _threshold)? true: false;
			break;

		case UNDER_AlarmThreshold:
			_result= (_value< _threshold)? true: false;
			break;

		case UNDER_AND_EQUAL_AlarmThreshold:
			_result= (_value<= _threshold)? true: false;
			break;

		case EQUAL_AlarmThreshold:
			_result= (_value== _threshold)? true: false;
			break;

		case AND_AlarmThreshold:
			_result= (_value&& _threshold)? true: false;
			break;

		case OR_AlarmThreshold:
			_result= (_value|| _threshold)? true: false;
			break;

		default:
			_result= false;
			break;
	}

	return _result;
}

uint32_t ALARM_GetActiveBitmap(void)
{
	uint32_t _flag= 0;

	for(int i= 0; i< MAX_Alarm; i++)
	{
		if(true== pAlarm[i].isActive)
		{
			_flag|= (1UL<< i);
		}
	}
	return _flag;
}

ALARM_AlarmObject_t ALARM_Get(ALARM_Alarm_t _type)
{
	return pAlarm[_type];
}

void ALARM_Init(void)
{
	pAlarm= config.alarm.object;
}

void ALARM_Task(void)
{
	static int i= 0;

	if(RUN_AlarmOpState== eState)
	{
		for(; i< MAX_Alarm; )
		{
			if(true== pAlarm[i].enabled)
			{
				bool _result1= ALARM_Compare(pAlarm[i].threshold1Type, SENSOR_GetValue(pAlarm[i].sensor), pAlarm[i].threshold1);
				bool _result2= ALARM_Compare(pAlarm[i].threshold2Type, SENSOR_GetValue(pAlarm[i].sensor), pAlarm[i].threshold2);
				pAlarm[i].isArmed= ALARM_Compare(pAlarm[i].threshold12Type, _result1/ 1.0, _result2/ 1.0);

				switch(pAlarm[i].state)
				{
					case IDLE_AlarmObjectState:
						if(true== pAlarm[i].isArmed)
						{
							pAlarm[i].timestamp= MGT_GetTick();/*start sampling*/
							pAlarm[i].state= ARMED_AlarmObjectState;
						}
						break;

					case ARMED_AlarmObjectState:
						if(true== pAlarm[i].isArmed)/*if still, armed wait for debouncing*/
						{
							if((MGT_GetTick()- pAlarm[i].timestamp)>= pAlarm[i].debouncePeriod_ms)
							{
								pAlarm[i].isActive= true;
								pAlarm[i].timestamp= MGT_GetTick();
								pAlarm[i].state= ACTIVATED_AlarmObjectState;
								//DBG_Print("pAlarm[%d] activated. StatusCode:%d\r\n", i, SENSORS_GetStatusCode());
							}
						}
						else/*no longer armed, clear everything*/
						{
							pAlarm[i].state= IDLE_AlarmObjectState;
						}
						break;

					case ACTIVATED_AlarmObjectState:
						if((MGT_GetTick()- pAlarm[i].timestamp)>= pAlarm[i].stayActivePeriod_ms)/*check for stay active period*/
						{
							SENSOR_ClearValue(pAlarm[i].sensor);
							pAlarm[i].state= CLEARED_AlarmObjectState;
							//DBG_Print("pAlarm[%d] cleared. StatusCode:%d\r\n", i, SENSORS_GetStatusCode());
						}
						break;

					default:
						pAlarm[i].state= IDLE_AlarmObjectState;
						break;
				}
			}
			break;
		}

		if(i++== SENSOR_ALARM_MAX)
		{
			i= 0;
			MGT_Sleep(Alarm_TaskId, config.alarm.backOffPeriod_ms);
			eState= BACKOFF_AlarmOpState;
			eTaskState= TaskStateSleep;
		}
	}
	else if(BACKOFF_AlarmOpState== eState)
	{
		if(true== MGT_IsAwake(Alarm_TaskId))
		{
			eState= RUN_AlarmOpState;
			eTaskState= TaskStateRun;
		}
	}
}

uint8_t ALARM_TaskState(void)
{
	return eTaskState;
}
