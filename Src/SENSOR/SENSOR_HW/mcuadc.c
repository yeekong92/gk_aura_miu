/*
 * mcuadc.c
 *
 *  Created on: 16 Jan 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#include "common.h"
#include "mcuadc.h"

static SYS_TaskState_t  _taskState= SLEEP_TaskState;
static uint8_t ucState= INIT_COUNTER;

#define ADC_CONVERTED_DATA_BUFFER_SIZE   ((uint32_t)   2)/*for now just internal vref and temp sensor*/
__IO uint16_t aADC1ConvertedData[ADC_CONVERTED_DATA_BUFFER_SIZE];
uint32_t ulVRefInt= 3600;
uint32_t ulVRefIntMin= 0xFFFFFFFF;
uint32_t ulVRefIntMax= 0;
int32_t lTemperature= 28;
int32_t lTemperatureMin= 0x7FFFFFFF;
int32_t lTemperatureMax= 0xFFFFFFFF;
bool bVRefIsLow= false;
uint16_t uwVRefLowDebounceCounter= 0;

void MCUADC_ErrorHandler(MCUADC_Error_t _type)
{
	switch(_type)
	{
		case MCUADC_Error_Calibration_Timeout:
			break;

		case MCUADC_Error_ARDY_Timeout:
			break;

		case MCUADC_Error_Conversion_Timeout:
			break;

		case MCUADC_Error_ADC_Overrun:
			break;

		case MCUADC_Error_DMA_TE:
			break;

		default:
			break;
	}
}


void MCUADC_Init(void)
{
	uint32_t _ulTimeoutCounter_ms;

	LL_AHB2_GRP1_EnableClock(LL_AHB2_GRP1_PERIPH_ADC);

	if(1== LL_ADC_IsEnabled(ADC1))/*shared ADC need to disable before setting*/
	{
		LL_ADC_Disable(ADC1);
		_ulTimeoutCounter_ms= 2000;
		while(LL_ADC_IsDisableOngoing(ADC1))
		{
			if(1== LL_SYSTICK_IsActiveCounterFlag())
			{
				if(0== _ulTimeoutCounter_ms--)
				{
					/*TODO: handling for ADC disable timeout*/
					DIAG_Code(DISABLE_TIMEOUT_MCUADCDCode, 0);
					break;
				}
			 }
		}
	}
	LL_ADC_SetCommonClock(__LL_ADC_COMMON_INSTANCE(ADC1), LL_ADC_CLOCK_SYNC_PCLK_DIV2);
	LL_ADC_SetCommonPathInternalCh(__LL_ADC_COMMON_INSTANCE(ADC1), (LL_ADC_PATH_INTERNAL_VREFINT| LL_ADC_PATH_INTERNAL_TEMPSENSOR));
	UTILI_usDelay(LL_ADC_DELAY_TEMPSENSOR_STAB_US);/*Delay for vref/temp stabilization time*/

	LL_ADC_REG_SetTriggerSource(ADC1, LL_ADC_REG_TRIG_SOFTWARE);
	LL_ADC_REG_SetContinuousMode(ADC1, LL_ADC_REG_CONV_SINGLE);
	LL_ADC_REG_SetDMATransfer(ADC1, LL_ADC_REG_DMA_TRANSFER_UNLIMITED);
	LL_ADC_REG_SetOverrun(ADC1, LL_ADC_REG_OVR_DATA_OVERWRITTEN);
	LL_ADC_REG_SetSequencerLength(ADC1, LL_ADC_REG_SEQ_SCAN_ENABLE_2RANKS);
	LL_ADC_REG_SetSequencerRanks(ADC1, LL_ADC_REG_RANK_1, LL_ADC_CHANNEL_VREFINT);
	LL_ADC_REG_SetSequencerRanks(ADC1, LL_ADC_REG_RANK_2, LL_ADC_CHANNEL_TEMPSENSOR);
	LL_ADC_SetChannelSamplingTime(ADC1, LL_ADC_CHANNEL_VREFINT, LL_ADC_SAMPLINGTIME_247CYCLES_5);
	LL_ADC_SetChannelSamplingTime(ADC1, LL_ADC_CHANNEL_TEMPSENSOR, LL_ADC_SAMPLINGTIME_247CYCLES_5);

	NVIC_SetPriority(ADC1_2_IRQn, SYS_CFG_SENSOR_PRIORITY);
	NVIC_EnableIRQ(ADC1_2_IRQn);

	LL_ADC_EnableIT_OVR(ADC1);

	NVIC_SetPriority(DMA1_Channel1_IRQn, SYS_CFG_SENSOR_DMA_PRIORITY); /* DMA IRQ lower priority than ADC IRQ */
	NVIC_EnableIRQ(DMA1_Channel1_IRQn);

	LL_AHB1_GRP1_EnableClock(LL_AHB1_GRP1_PERIPH_DMA1);

	LL_DMA_ConfigTransfer(DMA1,
					LL_DMA_CHANNEL_1,
					LL_DMA_DIRECTION_PERIPH_TO_MEMORY |
					LL_DMA_MODE_CIRCULAR              |
					LL_DMA_PERIPH_NOINCREMENT         |
					LL_DMA_MEMORY_INCREMENT           |
					LL_DMA_PDATAALIGN_HALFWORD        |
					LL_DMA_MDATAALIGN_HALFWORD        |
					LL_DMA_PRIORITY_HIGH               );

	LL_DMA_SetPeriphRequest(DMA1, LL_DMA_CHANNEL_1, LL_DMA_REQUEST_0);

	/* Set DMA transfer addresses of source and destination */
	LL_DMA_ConfigAddresses(DMA1,
					 LL_DMA_CHANNEL_1,
					 LL_ADC_DMA_GetRegAddr(ADC1, LL_ADC_DMA_REG_REGULAR_DATA),
					 (uint32_t)&aADC1ConvertedData,
					 LL_DMA_DIRECTION_PERIPH_TO_MEMORY);

	/* Set DMA transfer size */
	LL_DMA_SetDataLength(DMA1,
				   LL_DMA_CHANNEL_1,
				   ADC_CONVERTED_DATA_BUFFER_SIZE);


	LL_DMA_EnableIT_TC(DMA1, LL_DMA_CHANNEL_1);/* Enable DMA transfer interruption: transfer complete */

	LL_DMA_EnableIT_TE(DMA1, LL_DMA_CHANNEL_1);/* Enable DMA transfer interruption: transfer error */

	/*## Activation of DMA #####################################################*/
	/* Enable the DMA transfer */
	LL_DMA_EnableChannel(DMA1, LL_DMA_CHANNEL_1);

	LL_ADC_DisableDeepPowerDown(ADC1);/* Disable ADC deep power down (enabled by default after reset state) */
	LL_ADC_EnableInternalRegulator(ADC1);
	UTILI_usDelay(LL_ADC_DELAY_INTERNAL_REGUL_STAB_US);

	LL_ADC_StartCalibration(ADC1, LL_ADC_SINGLE_ENDED);
	_ulTimeoutCounter_ms= MCUADC_CFG_CALIBRATION_TIMEOUT_MS* 1000;
	while(0!= LL_ADC_IsCalibrationOnGoing(ADC1))
	{
		if(1== LL_SYSTICK_IsActiveCounterFlag())
		{
			if(0== _ulTimeoutCounter_ms--)
			{
				/*TODO: handling for calibration timeout*/
				DIAG_Code(CALIBRATION_TIMEOUT_MCUADCDCode, 0);
				break;
			}
		 }
	}

	UTILI_usDelay(LL_ADC_DELAY_CALIB_ENABLE_ADC_CYCLES* 32); /* Delay between ADC end of calibration and ADC enable. */
	/* Use a higher delay if ratio (CPU clock / ADC clock) is above 32.  */
	LL_ADC_ClearFlag_ADRDY(ADC1);
	LL_ADC_Enable(ADC1);

	_ulTimeoutCounter_ms= MCUADC_CFG_ENABLE_TIMEOUT_MS* 1000;
	while(0== LL_ADC_IsActiveFlag_ADRDY(ADC1))
	{
		if(1== LL_SYSTICK_IsActiveCounterFlag())
		{
			if(0== _ulTimeoutCounter_ms--)
			{
				/*TODO: handling for adready timeout*/
				DIAG_Code(AD_READY_TIMEOUT_MCUADCDCode, 0);
				break;
			}
		 }
	}

	/*run one time to kickstart sampling and for other task to initial value*/
	MCUADC_Task();
}

uint32_t MCUADC_VRef_GetValue(void)
{
	return ulVRefInt;
}

uint32_t MCUADC_VRef_GetValueMin(void)
{
	return ulVRefIntMin;
}

uint32_t MCUADC_VRef_GetValueMax(void)
{
	return ulVRefIntMax;
}

bool MCUADC_VRef_IsLow(void)
{
	return bVRefIsLow;
}

int32_t MCUADC_Temperature_GetValue(void)
{
	return lTemperature;
}

int32_t MCUADC_Temperature_GetValueMin(void)
{
	return lTemperatureMin;
}

int32_t MCUADC_Temperature_GetValueMax(void)
{
	return lTemperatureMax;
}

void MCUADC_Task(void)
{
	static uint32_t _ulTimeoutCounter_ms;
	static uint8_t _numOfRetry= 0;

	switch(ucState)
	{
		case INIT_COUNTER:
			ucState= WAIT_VREFINTRDY;

		case WAIT_VREFINTRDY:
			_taskState= RUN_TaskState;
			ucState= START_CONVERSION;

		case START_CONVERSION:
			LL_ADC_ClearFlag_EOS(ADC1);
			LL_ADC_REG_StartConversion(ADC1);
			_ulTimeoutCounter_ms= MCUADC_CFG_UNITARY_CONVERSION_TIMEOUT_MS;
			ucState= WAIT_CONVERSION_1_FINISH;

		case WAIT_CONVERSION_1_FINISH:
			if(0== LL_ADC_IsActiveFlag_EOS(ADC1))
			{
				if(1== LL_SYSTICK_IsActiveCounterFlag())
				{
					if(0== _ulTimeoutCounter_ms--)
					{
						//DBG_Print("MCUADC_Timeout !!\r\n");
						if(MCUADC_CFG_MAX_RETRY> _numOfRetry++)
						{
							ucState= INIT_COUNTER;
						}
						else
						{
							ucState= BACK_OFF;
						}
						break;
					}
				 }
				break;
			}

			LL_ADC_ClearFlag_EOS(ADC1);
			ulVRefInt= (__LL_ADC_CALC_VREFANALOG_VOLTAGE(aADC1ConvertedData[0], LL_ADC_RESOLUTION_12B));
			lTemperature= __LL_ADC_CALC_TEMPERATURE( ulVRefInt, aADC1ConvertedData[1], LL_ADC_RESOLUTION_12B);

			if(ulVRefIntMin> ulVRefInt)
			{
				ulVRefIntMin= ulVRefInt;
			}

			if(ulVRefIntMax< ulVRefInt)
			{
				ulVRefIntMax= ulVRefInt;
			}

			if(lTemperatureMin> lTemperature)
			{
				lTemperatureMin= lTemperature;
			}

			if(lTemperatureMax< lTemperature)
			{
				lTemperatureMax= lTemperature;
			}

			//DBG_Print("------------------>lTemperature %d\r\n", lTemperature);
			ucState= BACK_OFF;
			break;

		case BACK_OFF:
			SYS_Sleep(MCUADC_TaskId, config.sensors.ADCSensorsSamplingInterval_ms);
			ucState= WAIT_BACK_OFF;
			_numOfRetry= 0;
			_taskState= SLEEP_TaskState;
			break;

		case WAIT_BACK_OFF:
			if(true== SYS_IsAwake(MCUADC_TaskId))
			{
				ucState= INIT_COUNTER;
				_taskState= RUN_TaskState;
			}
			break;
	}
}

uint8_t MCUADC_TaskState(void)
{
	return _taskState;
}
