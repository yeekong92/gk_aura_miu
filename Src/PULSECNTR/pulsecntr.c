/*
 * pulsecntr.c
 *
 *  Created on: 13 Jan 2021
 *      Author: muhammad.ahamd@georgekent.net
 */

#include "common.h"
#include "pulsecntr.h"
#include "tracsens.h"

static PULSECNTR_Mode_t ePulsecntrMode= TRACSENS;

void PULSECNTR_Init(PULSECNTR_Mode_t _mode)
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

		case TRACSENSw/*TRACSENSw and TRACSENS are exactly the same*/:
		case TRACSENS:
			ePulsecntrMode= TRACSENS;
			TRACSENS_Init(Normal);
			break;

		case TRACSENSi:
			ePulsecntrMode= TRACSENSi;
			TRACSENS_Init(Invert);
			break;

		case MAGSENSE1:
			ePulsecntrMode= MAGSENSE1;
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
		case REED_SW:
			break;

		case ELSTER_PR6:
		case ELSTER_PR7:
			break;

		case LCSENSE:
			//LCSENSE_StartCounting();
			break;

		case TRACSENSw:
		case TRACSENS:
		case TRACSENSi:
			TRACSENS_StartCounting();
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
		case REED_SW:
			break;

		case ELSTER_PR6:
		case ELSTER_PR7:
			break;

		case LCSENSE:
			break;

		case TRACSENSw:
		case TRACSENS:
		case TRACSENSi:
			break;

		case MAGSENSE1:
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
		case REED_SW:
			break;

		case ELSTER_PR6:
		case ELSTER_PR7:
			break;

		case LCSENSE:
			break;

		case TRACSENSw:
		case TRACSENS:
		case TRACSENSi:
			_pulseValue= TRACSENS_GetValue();
			break;

		case MAGSENSE1:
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

uint32_t PULSECNTR_BackflowValue(void)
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

		case TRACSENSw:
		case TRACSENS:
		case TRACSENSi:
			_backflowValue= TRACSENS_GetBackflowValue();
			break;

		case MAGSENSE1:
			break;

		default:
			break;
	}

	return _backflowValue;
}

float PULSECNTR_BackflowValueInLiter(void)
{
	return PULSECNTR_ConvertToMeterReading(PULSECNTR_BackflowValue);
}

float PULSECNTR_ConvertToMeterReading(uint32_t _pulseValue)
{
	int32_t _pulse= (int32_t)(_pulseValue);
	float _readingInLiter = _pulse* config.pulseCntr.literPerPulse;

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
		case REED_SW:
			break;

		case ELSTER_PR6:
		case ELSTER_PR7:
			break;

		case LCSENSE:
			break;

		case TRACSENSw:
		case TRACSENS:
		case TRACSENSi:
			break;

		case MAGSENSE1:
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
