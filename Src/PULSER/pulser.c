/*
 * pulsecntr.c
 *
 *  Created on: 13 Jan 2021
 *      Author: muhammad.ahamd@georgekent.net
 */

#include "common.h"
#include "pulser.h"
#include "tracsens.h"

static PULSER_Mode_t ePulserMode= TRACSENS_Mode;

void PULSER_SaveContext(void)
{
}

void PULSER_Start(void)
{
	switch(ePulserMode)
	{
		case REED_SW_Mode:
			break;

		case ELSTER_PR6_Mode:
		case ELSTER_PR7_Mode:
			break;

		case LCSENSE_Mode:
			//LCSENSE_StartCounting();
			break;

		case TRACSENSw_Mode:
		case TRACSENS_Mode:
		case TRACSENSi_Mode:
			TRACSENS_StartCounting();
			break;

		case MAGSENSE1_Mode:
			break;

		default:
			break;
	}

	if(true== config.pulser.contextSaved)
	{
//		/*TODO: revisit this*/
//		config.pulser.contextSaved= false;
//
//		int32_t _pulseValueToSet;
//		if(0!= LL_RTC_BAK_GetRegister(RTC, CONFIG_BKP_REG_PULSECNTR))
//		{
//			_pulseValueToSet= LL_RTC_BAK_GetRegister(RTC, CONFIG_BKP_REG_PULSECNTR);
//			LL_RTC_BAK_SetRegister(RTC,CONFIG_BKP_REG_PULSECNTR, 0);
//		}
//		else
//		{
//			_pulseValueToSet= config.pulser.lastPulse;
//		}
//		config.pulser.lastPulse= 0;
//		_pulseValueToSet-= PULSER_Value();
//		config.pulser.offsetPulse+= _pulseValueToSet;
//
//		ulPreviousPulse= PULSER_Value();
	}
	else
	{
//		config.misc.initialMeterReading= 0;/*since we sync pulse value with meter reading, initial meter&pulse reading should be zero*/
//		config.misc.initialPulseReading= 0;
//		config.pulser.offsetPulse= 0;
//		config.pulser.lastPulse= 0;
//		config.pulser.rate= 0;
//		config.pulser.slowRate= 0;
//		config.pulser.minRate= 0;
//		config.pulser.maxRate= 0;
//		config.pulser.backwardPulse= 0;
//		ulPreviousPulse= 0;
	}
}

void PULSER_Stop(void)
{
	switch(ePulserMode)
	{
		case REED_SW_Mode:
			break;

		case ELSTER_PR6_Mode:
		case ELSTER_PR7_Mode:
			break;

		case LCSENSE_Mode:
			break;

		case TRACSENSw_Mode:
		case TRACSENS_Mode:
		case TRACSENSi_Mode:
			break;

		case MAGSENSE1_Mode:
			break;

		default:
			break;
	}
}

uint32_t PULSER_Value_Get(void)
{
	uint32_t _pulseValue= 0;

	switch(ePulserMode)
	{
		case REED_SW_Mode:
			break;

		case ELSTER_PR6_Mode:
		case ELSTER_PR7_Mode:
			break;

		case LCSENSE_Mode:
			break;

		case TRACSENSw_Mode:
		case TRACSENS_Mode:
		case TRACSENSi_Mode:
			_pulseValue= TRACSENS_GetValue();
			break;

		case MAGSENSE1_Mode:
			break;

		default:
			break;
	}

	return _pulseValue;
}

void PULSER_Value_Set(int32_t _value)
{
	switch(ePulserMode)
	{
		case REED_SW_Mode:
			break;

		case ELSTER_PR6_Mode:
		case ELSTER_PR7_Mode:
			break;

		case LCSENSE_Mode:
			break;

		case TRACSENSw_Mode:
		case TRACSENS_Mode:
		case TRACSENSi_Mode:
			TRACSENS_SetValue(_value);
			break;

		case MAGSENSE1_Mode:
			break;

		default:
			break;
	}
}

float PULSER_ValueInLiter_Get(void)
{
	return PULSER_ConvertToMeterReading(PULSER_Value_Get());
}

void PULSER_ValueInLiter_Set(float _value)
{
	PULSER_Value_Set(PULSER_ConvertToPulseValue(_value));
}

PULSER_CounterDirection_t PULSER_Direction(void)
{
	PULSER_CounterDirection_t _dir= FORWARD_CounterDirection;

	switch(ePulserMode)
	{
		case REED_SW_Mode:
			break;

		case ELSTER_PR6_Mode:
		case ELSTER_PR7_Mode:
			break;

		case LCSENSE_Mode:
			break;

		case TRACSENSw_Mode:
		case TRACSENS_Mode:
		case TRACSENSi_Mode:
			_dir= TRACSENS_GetDirection();
			break;

		case MAGSENSE1_Mode:
			break;

		default:
			break;
	}

	return _dir;
}

float PULSER_ConvertToMeterReading(uint32_t _pulseValue)
{
	int32_t _pulse= (int32_t)(_pulseValue);
	float _readingInLiter= _pulse* config.pulser.literPerPulse;

	return _readingInLiter;
}

int32_t PULSER_ConvertToPulseValue(float _meterReading)
{
	int32_t _pulseValue= (int32_t)(_meterReading/ config.pulser.literPerPulse);

	return _pulseValue;
}

void PULSER_TLVRequest(TLV_t *_tlv)
{
	_tlv->rv[0]= SUCCESS;
	_tlv->rl= 1;

	switch(_tlv->t)
	{
		case GET_PARAMS_PulserTLVTag:
			{
				_tlv->rv[_tlv->rl++]= (uint8_t)config.pulser.mode;
				memcpy(_tlv->rv+ _tlv->rl, (uint8_t *)&(config.pulser.literPerPulse), 4);
				_tlv->rl+= 4;
			}
			break;

		case SET_PARAMS_PulserTLVTag:
			{
				config.pulser.mode= (PULSER_Mode_t)_tlv->v[0];
				memcpy((uint8_t *)&(config.pulser.literPerPulse), &( _tlv->v[1]), 4);
			}
			break;

		case GET_ERRPATT_PARAMS_PulserTLVTag:
			{
				_tlv->rv[_tlv->rl++]= (uint8_t)config.pulser.enableErrorPatternCheck;
				_tlv->rv[_tlv->rl++]= (uint8_t)config.pulser.useCompensatedValue;
				memcpy(_tlv->rv+ _tlv->rl, (uint8_t *)&(config.pulser.errorPatternConfirmationCount), 2);
				_tlv->rl+= 2;
			}
			break;

		case SET_ERRPATT_PARAMS_PulserTLVTag:
			{
				config.pulser.enableErrorPatternCheck= (bool)_tlv->v[0];
				config.pulser.useCompensatedValue= (bool)_tlv->v[1];
				memcpy((uint8_t *)&(config.pulser.errorPatternConfirmationCount), &( _tlv->v[2]), 2);
			}
			break;

		case GET_ERRPATT_COUNT_PulserTLVTag:
			{
				memcpy(_tlv->rv+ _tlv->rl, (uint8_t *)&(config.pulser.rteErrorPatternCount), 4);
				_tlv->rl+= 4;
			}
			break;

		case SET_ERRPATT_COUNT_PulserTLVTag:
			{
				memcpy((uint8_t *)&(config.pulser.rteErrorPatternCount), &( _tlv->v[0]), 4);
			}
			break;

		case SET_ERRPATT_USE_COMPENSATED_VALUE_PulserTLVTag:
			{
				config.pulser.useCompensatedValue= (bool)_tlv->v[0];
			}
			break;

		case GET_PULSE_PulserTLVTag:
		{
			_tlv->rv[_tlv->rl++]= _tlv->v[0];
			switch(_tlv->v[0])
			{
				case 0:
					{
						float _reading= PULSER_ValueInLiter_Get();
						memcpy(_tlv->rv+ _tlv->rl, (uint8_t *)&(_reading), 4);
						_tlv->rl+= 4;
					}
					break;
				case 1:
					{
						int32_t _counter= PULSER_Value_Get();
						memcpy(_tlv->rv+ _tlv->rl, (uint8_t *)&(_counter), 4);
						_tlv->rl+= 4;
					}
					break;
				default:
					_tlv->rv[0]= ERROR;
					break;
			}
		}
		break;

		case SET_PULSE_PulserTLVTag:
		{
			_tlv->rv[_tlv->rl++]= _tlv->v[0];
			switch(_tlv->v[0])
			{
				case 0:
					{
						float _reading;
						memcpy((uint8_t *)&(_reading), &( _tlv->v[1]), 4);
						PULSER_ValueInLiter_Set(_reading);
					}
					break;
				case 1:
					{
						float _adjustment;
						memcpy((uint8_t *)&(_adjustment), &( _tlv->v[1]), 4);
						PULSER_ValueInLiter_Set(PULSER_ValueInLiter_Get()+ _adjustment);
					}
					break;
				case 2:
					{
						int32_t _counter;
						memcpy((uint8_t *)&(_counter), &( _tlv->v[1]), 4);
						PULSER_Value_Set(_counter);
					}
					break;
				case 3:
					{
						int32_t _adjustment;
						memcpy((uint8_t *)&(_adjustment), &( _tlv->v[1]), 4);
						PULSER_Value_Set(PULSER_Value_Get()+ _adjustment);
					}
					break;
				default:
					_tlv->rv[0]= ERROR;
					break;
			}
		}
		break;

		default:
			_tlv->rv[0]= ERROR;
			break;
	}
}

void PULSER_Init(PULSER_Mode_t _mode)
{
	switch(_mode)
	{
		case REED_SW_Mode:
			ePulserMode= REED_SW_Mode;
			break;

		case ELSTER_PR6_Mode:
		case ELSTER_PR7_Mode:
			ePulserMode= ELSTER_PR6_Mode;
			break;

		case LCSENSE_Mode:
			ePulserMode= LCSENSE_Mode;
			break;

		case TRACSENSw_Mode/*TRACSENSw and TRACSENS are exactly the same*/:
		case TRACSENS_Mode:
			ePulserMode= TRACSENS_Mode;
			TRACSENS_Init(NORMAL_CounterMode);
			break;

		case TRACSENSi_Mode:
			ePulserMode= TRACSENSi_Mode;
			TRACSENS_Init(INVERT_CounterMode);
			break;

		case MAGSENSE1_Mode:
			ePulserMode= MAGSENSE1_Mode;
			break;

		default:
			break;
	}
}

void PULSER_Task(void)
{
	switch(ePulserMode)
	{
		case REED_SW_Mode:
			break;

		case ELSTER_PR6_Mode:
		case ELSTER_PR7_Mode:
			break;

		case LCSENSE_Mode:
			break;

		case TRACSENSw_Mode:
		case TRACSENS_Mode:
		case TRACSENSi_Mode:
			break;

		case MAGSENSE1_Mode:
			break;

		default:
			break;
	}

//	if(true== MGT_IsAwake(Pulse_Cntr_TaskId))
//	{
//		uint16_t _x, _y, _z;
//		DBG_Print("\r\n------------------------------------\r\n");
//		DBG_Print("-------------- Pulse: %d .\r\n", PULSER_Value_Get());
//		DBG_Print("------------------------------------\r\n");
//		MGT_Sleep(Pulse_Cntr_TaskId, 3000);
//	}

}

uint8_t PULSER_TaskState(void)
{
	return false;
}
