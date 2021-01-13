/*
 * pulsecntr.c
 *
 *  Created on: 13 Jan 2021
 *      Author: muhammad.ahamd@georgekent.net
 */

#include "pulsecntr.h"

static PULSECNTR_Mode ePulsecntrMode= PULSECNTR_MODE_UNSUPPORTED;
static int32_t ulPreviousPulse= 0;

void PULSE_CNTR_Init(PULSECNTR_Mode _mode)
{
	switch(_mode)
	{
		case REED_SW:
			ePulsecntrMode= REED_SW;
			break;

		case ELSTER_PR6:
		case ELSTER_PR7:
			ePulsecntrMode= ELSTER_PR6;
			break;

		case LCSENSE:
			ePulsecntrMode= LCSENSE;
			break;

		case MAGSENSE2w/*MAGSENSE2w and MAGSENSE2 are exactly the same*/:
		case MAGSENSE2:
			ePulsecntrMode= MAGSENSE2;
			break;

		case MAGSENSE2i:
			ePulsecntrMode= MAGSENSE2i;
			break;

		case MAGSENSE1:
			ePulsecntrMode= MAGSENSE1;
			break;

		default:
			break;
	}
}

void PULSE_CNTR_SaveContext(void)
{
}

void PULSE_CNTR_Start(void)
{
	switch(ePulsecntrMode)
	{
		case REED_SW:
			break;
		case ELSTER_PR6:
		case ELSTER_PR7:
			break;
		case LCSENSE:
#if ENABLE_LCSENSE != 0
			LCSENSE_StartCounting();
#endif
			break;
		case MAGSENSE2w:
		case MAGSENSE2:
			break;

		case MAGSENSE2i:
			break;

		case MAGSENSE1:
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
//		_pulseValueToSet-= PULSE_CNTR_Value();
//		config.pulseCntr.offsetPulse+= _pulseValueToSet;
//
//		ulPreviousPulse= PULSE_CNTR_Value();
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

void PULSE_CNTR_Stop(void)
{
	switch(ePulsecntrMode)
	{
		case REED_SW:
			break;

		case ELSTER_PR6:
		case ELSTER_PR7:
			break;

		case LCSENSE:
			break;

		case MAGSENSE2w:
		case MAGSENSE2:
		case MAGSENSE2i:
			break;

		case MAGSENSE1:
			break;

		default:
			break;
	}
}

uint32_t PULSE_CNTR_Value(void)
{
	uint32_t _pulseValue= 0;

	switch(ePulsecntrMode)
	{
		case REED_SW:
#if ENABLE_REED_SW != 0
			_pulseValue= REED_SW_GetValue();
#endif
			break;

		case ELSTER_PR6:
		case ELSTER_PR7:
			break;

		case LCSENSE:
			break;

		case MAGSENSE2w:
		case MAGSENSE2:
		case MAGSENSE2i:
			break;

		case MAGSENSE1:
			break;

		default:
			break;
	}

	return _pulseValue;
}

float PULSE_CNTR_ConvertToMeterReading(uint32_t _pulseValue)
{
	int32_t _pulse= (int32_t)(_pulseValue);
	float _readingInLiter = _pulse* config.pulseCntr.literPerPulse;
	return _readingInLiter;
}

uint32_t PULSE_CNTR_BackflowValue(void)
{
	uint32_t _backflowValue= 0;

	switch(ePulsecntrMode)
	{
		case REED_SW:
			break;

		case ELSTER_PR6:
		case ELSTER_PR7:
			break;
		case LCSENSE:
			break;

		case MAGSENSE2w:
		case MAGSENSE2:
		case MAGSENSE2i:
#if ENABLE_MAGSENSE2 != 0
			_backflowValue= MAGSENSE2_GetBackflowValue();
#endif
			break;

		case MAGSENSE1:
			break;

		default:
			break;
	}

	return _backflowValue;
}

void PULSE_CNTR_Task(void)
{
	switch(ePulsecntrMode)
	{
		case REED_SW:
			break;

		case ELSTER_PR6:
		case ELSTER_PR7:
			break;

		case LCSENSE:
			break;

		case MAGSENSE2w:
		case MAGSENSE2:
		case MAGSENSE2i:
			break;

		case MAGSENSE1:
			break;

		default:
			break;
	}

}
