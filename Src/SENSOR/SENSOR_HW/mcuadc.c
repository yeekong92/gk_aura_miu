/*
 * mcuadc.c
 *
 *  Created on: 16 Jan 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#include "common.h"
#include "mcuadc.h"

static bool  bKeepAwake= true;
static uint8_t ucState;

#define ADC_CONVERTED_DATA_BUFFER_SIZE   ((uint32_t)   2)/*for now just internal vref and temp sensor*/
__IO uint16_t aADC1ConvertedData[ADC_CONVERTED_DATA_BUFFER_SIZE];
uint32_t uwVRef= 3600;
int32_t ucTemperature= 28;
bool bVRefIsLow= false;
uint16_t uwVRefLowDebounceCounter= 0;

void MCUADC_Init(void)
{
	uint32_t _ulTimeoutCounter_ms;

	/*the internal temperature sensor is mapped to GPIO pin PA.04, so the pin need to be set as analog(bummer) */
	LL_AHB2_GRP1_EnableClock(LL_AHB2_GRP1_PERIPH_GPIOA);
	LL_GPIO_SetPinMode(GPIOA, LL_GPIO_PIN_4, LL_GPIO_MODE_ANALOG);

	LL_AHB2_GRP1_EnableClock(LL_AHB2_GRP1_PERIPH_ADC);

	if(0== __LL_ADC_IS_ENABLED_ALL_COMMON_INSTANCE())/*shared ADC need to disable before setting*/
	{
		LL_ADC_SetCommonClock(__LL_ADC_COMMON_INSTANCE(ADC1), LL_ADC_CLOCK_ASYNC_DIV2);
		LL_ADC_SetCommonPathInternalCh(__LL_ADC_COMMON_INSTANCE(ADC1), (LL_ADC_PATH_INTERNAL_TEMPSENSOR/*| LL_ADC_PATH_INTERNAL_TEMPSENSOR*/));
		UTILI_usDelay(LL_ADC_DELAY_TEMPSENSOR_STAB_US);/*Delay for vref/temp stabilization time*/
	    MGT_Delay(1000);

		LL_ADC_REG_SetTriggerSource(ADC1, LL_ADC_REG_TRIG_SOFTWARE);
		LL_ADC_REG_SetContinuousMode(ADC1, LL_ADC_REG_CONV_SINGLE);
		LL_ADC_REG_SetOverrun(ADC1, LL_ADC_REG_OVR_DATA_OVERWRITTEN);
		LL_ADC_REG_SetSequencerLength(ADC1, LL_ADC_REG_SEQ_SCAN_DISABLE);
		LL_ADC_REG_SetSequencerRanks(ADC1, LL_ADC_REG_RANK_1, LL_ADC_CHANNEL_TEMPSENSOR);
		LL_ADC_SetChannelSamplingTime(ADC1, LL_ADC_CHANNEL_TEMPSENSOR, LL_ADC_SAMPLINGTIME_247CYCLES_5);

		NVIC_SetPriority(ADC1_2_IRQn, MGT_CFG_SENSOR_PRIORITY);
		NVIC_EnableIRQ(ADC1_2_IRQn);

		LL_ADC_EnableIT_OVR(ADC1);

	    LL_ADC_DisableDeepPowerDown(ADC1);/* Disable ADC deep power down (enabled by default after reset state) */
	    LL_ADC_EnableInternalRegulator(ADC1);
	    UTILI_usDelay(LL_ADC_DELAY_INTERNAL_REGUL_STAB_US);
	    MGT_Delay(1000);

	    //LL_ADC_StartCalibration(ADC1, LL_ADC_DIFFERENTIAL_ENDED);
	    _ulTimeoutCounter_ms= MCUADC_CFG_CALIBRATION_TIMEOUT_MS;
		while(0!= LL_ADC_IsCalibrationOnGoing(ADC1))
		{
			if(1== LL_SYSTICK_IsActiveCounterFlag())
			{
				if(0== _ulTimeoutCounter_ms--)
				{
					/*TODO: handling for calibration timeout*/
					break;
				}
			 }
		}

	    UTILI_usDelay(LL_ADC_DELAY_CALIB_ENABLE_ADC_CYCLES* 32); /* Delay between ADC end of calibration and ADC enable. */
	    MGT_Delay(1000);
	    /* Use a higher delay if ratio (CPU clock / ADC clock) is above 32.  */
	    LL_ADC_ClearFlag_ADRDY(ADC1);
	    LL_ADC_Enable(ADC1);

	    _ulTimeoutCounter_ms= MCUADC_CFG_ENABLE_TIMEOUT_MS* 10000;
		while(0== LL_ADC_IsActiveFlag_ADRDY(ADC1))
		{
			if(1== LL_SYSTICK_IsActiveCounterFlag())
			{
				if(0== _ulTimeoutCounter_ms--)
				{
					/*TODO: handling for calibration timeout*/
					break;
				}
			 }
		}
	}
}

uint32_t MCUADC_VRef_GetValue(void)
{
	return uwVRef;
}

bool MCUADC_VRef_IsLow(void)
{
	return bVRefIsLow;
}

int32_t MCUADC_Temperature_GetValue(void)
{
	return ucTemperature;
}

void MCUADC_Task(void)
{
	static uint32_t _ulTimeoutCounter_ms;
	static uint32_t _ulBackOffTimestamp_s;

	switch(ucState)
	{
		case INIT_COUNTER:
			ucState= WAIT_VREFINTRDY;

		case WAIT_VREFINTRDY:
			ucState= START_CONVERSION;

		case START_CONVERSION:
			LL_ADC_REG_StartConversion(ADC1);
			_ulTimeoutCounter_ms= 1000;//MCUADC_CFG_UNITARY_CONVERSION_TIMEOUT_MS;
			ucState= WAIT_CONVERSION_FINISH;

		case WAIT_CONVERSION_FINISH:
			if(0== LL_ADC_IsActiveFlag_EOC(ADC1))
			{
				if(1== LL_SYSTICK_IsActiveCounterFlag())
				{
					if(0== _ulTimeoutCounter_ms--)
					{
						/*TODO: handling for calibration timeout*/
						break;
					}
				 }
				break;
			}

			ucTemperature= LL_ADC_REG_ReadConversionData12(ADC1);
			ucTemperature= __LL_ADC_CALC_TEMPERATURE(3600, ucTemperature, LL_ADC_RESOLUTION_12B);
			ucState= BACK_OFF;
			bKeepAwake= false;
			break;

		case BACK_OFF:
			MGT_Sleep(McuAdc_TaskId, config.sensors.minADCSensorsBackOffPeriod);
			ucState= WAIT_BACK_OFF;
			break;

		case WAIT_BACK_OFF:
			if(MGT_IsAwake(McuAdc_TaskId))
			{
				ucState= INIT_COUNTER;
				bKeepAwake= true;
			}
			break;
	}
}

bool MCUADC_KeepAwake(void)
{
	return bKeepAwake;
}
