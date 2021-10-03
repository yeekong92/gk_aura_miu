/*
 * pulsecntr.c
 *
 *  Created on: 13 Jan 2021
 *      Author: muhammad.ahamd@georgekent.net
 */

#include "common.h"
#include "pulsecntr.h"
#include "tracsens.h"

static PULSECNTR_Mode_t ePulsecntrMode= TRACSENS_Mode;

void PULSECNTR_Init(PULSECNTR_Mode_t _mode)
{
	switch(_mode)
	{
		case REED_SW_Mode:
			ePulsecntrMode= REED_SW_Mode;
			break;

		case ELSTER_PR6_Mode:
		case ELSTER_PR7_Mode:
			ePulsecntrMode= ELSTER_PR6_Mode;
			break;

		case LCSENSE_Mode:
			ePulsecntrMode= LCSENSE_Mode;
			break;

		case TRACSENSw_Mode/*TRACSENSw and TRACSENS are exactly the same*/:
		case TRACSENS_Mode:
			ePulsecntrMode= TRACSENS_Mode;
			TRACSENS_Init(NORMAL_CounterMode);
			break;

		case TRACSENSi_Mode:
			ePulsecntrMode= TRACSENSi_Mode;
			TRACSENS_Init(INVERT_CounterMode);
			break;

		case MAGSENSE1_Mode:
			ePulsecntrMode= MAGSENSE1_Mode;
			break;

		default:
			break;
	}
}

void PULSECNTR_SaveContext(void)
{
}

void PULSECNTR_Start(void)
{
	switch(ePulsecntrMode)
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

	if(true== config.pulseCntr.contextSaved)
	{
//		/*TODO: revisit this*/
//		config.pulseCntr.contextSaved= false;
//
//		int32_t _pulseValueToSet;
//		if(0!= LL_RTC_BAK_GetRegister(RTC, CONFIG_BKP_REG_PULSECNTR))
//		{
//			_pulseValueToSet= LL_RTC_BAK_GetRegister(RTC, CONFIG_BKP_REG_PULSECNTR);
//			LL_RTC_BAK_SetRegister(RTC,CONFIG_BKP_REG_PULSECNTR, 0);
//		}
//		else
//		{
//			_pulseValueToSet= config.pulseCntr.lastPulse;
//		}
//		config.pulseCntr.lastPulse= 0;
//		_pulseValueToSet-= PULSECNTR_Value();
//		config.pulseCntr.offsetPulse+= _pulseValueToSet;
//
//		ulPreviousPulse= PULSECNTR_Value();
	}
	else
	{
//		config.misc.initialMeterReading= 0;/*since we sync pulse value with meter reading, initial meter&pulse reading should be zero*/
//		config.misc.initialPulseReading= 0;
//		config.pulseCntr.offsetPulse= 0;
//		config.pulseCntr.lastPulse= 0;
//		config.pulseCntr.rate= 0;
//		config.pulseCntr.slowRate= 0;
//		config.pulseCntr.minRate= 0;
//		config.pulseCntr.maxRate= 0;
//		config.pulseCntr.backwardPulse= 0;
//		ulPreviousPulse= 0;
	}
}

void PULSECNTR_Stop(void)
{
	switch(ePulsecntrMode)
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

uint32_t PULSECNTR_Value(void)
{
	uint32_t _pulseValue= 0;

	switch(ePulsecntrMode)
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

float PULSECNTR_ValueInLiter(void)
{
	return PULSECNTR_ConvertToMeterReading(PULSECNTR_Value());
}

PULSECNTR_CounterDirection_t PULSECNTR_Direction(void)
{
	PULSECNTR_CounterDirection_t _dir= FORWARD_CounterDirection;

	switch(ePulsecntrMode)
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

float PULSECNTR_ConvertToMeterReading(uint32_t _pulseValue)
{
	int32_t _pulse= (int32_t)(_pulseValue);
	float _readingInLiter= _pulse* config.pulseCntr.literPerPulse;

	return _readingInLiter;
}

int32_t PULSECNTR_ConvertToPulseValue(float _meterReading)
{
	int32_t _pulseValue= (int32_t)(_meterReading/ config.pulseCntr.literPerPulse);

	return _pulseValue;
}

void PULSECNTR_Task(void)
{
	switch(ePulsecntrMode)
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
//		DBG_Print("-------------- Pulse: %d .\r\n", PULSECNTR_Value());
//		DBG_Print("------------------------------------\r\n");
//		MGT_Sleep(Pulse_Cntr_TaskId, 3000);
//	}

}

uint8_t PULSECNTR_TaskState(void)
{
	return false;
}
