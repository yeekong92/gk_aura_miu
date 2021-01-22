/*
 * mcuadc.c
 *
 *  Created on: 16 Jan 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#include "common.h"
#include "mcuadc.h"

static bool  bKeepAwake= false;
static uint8_t ucState;

#define ADC_CONVERTED_DATA_BUFFER_SIZE   ((uint32_t)   2)/*for now just internal vref and temp sensor*/
__IO uint16_t aADC1ConvertedData[ADC_CONVERTED_DATA_BUFFER_SIZE];
uint32_t uwVRef= 3600;
int32_t ucTemperature= 28;
bool bVRefIsLow= false;
uint16_t uwVRefLowDebounceCounter= 0;

void MCUADC_Init(void)
{
	static bool isEnabled= false;
	uint32_t _usTimeoutCounter= 5000* (SystemCoreClock/ 1000000);/*assuming clock in Mhz range*/

	if(false== isEnabled)
	{
		isEnabled= true;

		LL_AHB2_GRP1_EnableClock(LL_AHB2_GRP1_PERIPH_ADC);

		LL_ADC_SetCommonClock(__LL_ADC_COMMON_INSTANCE(ADC1), LL_ADC_CLOCK_ASYNC_DIV2);
	    //LL_ADC_REG_SetSequencerChannels(ADC1, LL_ADC_CHANNEL_VREFINT| LL_ADC_CHANNEL_TEMPSENSOR);
		LL_ADC_SetCommonPathInternalCh(__LL_ADC_COMMON_INSTANCE(ADC1), (LL_ADC_PATH_INTERNAL_VREFINT| LL_ADC_PATH_INTERNAL_TEMPSENSOR));

		UTILI_usDelay(LL_ADC_DELAY_VREFINT_STAB_US);/*Delay for vref/temp stabilization time*/

		LL_ADC_REG_SetTriggerSource(ADC1, LL_ADC_REG_TRIG_SOFTWARE);
		LL_ADC_REG_SetContinuousMode(ADC1, LL_ADC_REG_CONV_SINGLE);
		LL_ADC_REG_SetDMATransfer(ADC1, /*LL_ADC_REG_DMA_TRANSFER_NONE*/LL_ADC_REG_DMA_TRANSFER_UNLIMITED);

	    /* Set ADC group regular sequencer length and scan direction */
	    LL_ADC_REG_SetSequencerLength(ADC1, LL_ADC_REG_SEQ_SCAN_ENABLE_2RANKS);
	    // LL_ADC_REG_SetSequencerDiscont(ADC1, LL_ADC_REG_SEQ_DISCONT_DISABLE);
	    LL_ADC_REG_SetSequencerRanks(ADC1, LL_ADC_REG_RANK_1, LL_ADC_CHANNEL_VREFINT);
	    LL_ADC_REG_SetSequencerRanks(ADC1, LL_ADC_REG_RANK_2, LL_ADC_CHANNEL_TEMPSENSOR);

		LL_ADC_SetResolution(ADC1, LL_ADC_RESOLUTION_12B);
		LL_ADC_SetDataAlignment(ADC1, LL_ADC_DATA_ALIGN_RIGHT);
		LL_ADC_SetLowPowerMode(ADC1, LL_ADC_LP_AUTOWAIT);

		/*TODO: refine this, smaller or larger better*/
		//LL_ADC_SetClock(ADC1, LL_ADC_CLOCK_SYNC_PCLK_DIV2);
		LL_ADC_SetChannelSamplingTime(ADC1, LL_ADC_CHANNEL_VREFINT, LL_ADC_SAMPLINGTIME_247CYCLES_5);
		LL_ADC_SetChannelSamplingTime(ADC1, LL_ADC_CHANNEL_TEMPSENSOR, LL_ADC_SAMPLINGTIME_247CYCLES_5);
		//LL_ADC_SetSamplingTimeCommonChannels(ADC1, LL_ADC_SAMPLINGTIME_160CYCLES_5);/*take maximum just in case*///LL_ADC_SAMPLINGTIME_79CYCLES_5);//LL_ADC_SAMPLINGTIME_1CYCLE_5);
		LL_ADC_SetOverSamplingScope(ADC1, LL_ADC_OVS_DISABLE);
		//LL_ADC_SetCommonFrequencyMode(__LL_ADC_COMMON_INSTANCE(ADC1), LL_ADC_CLOCK_FREQ_MODE_HIGH);

		NVIC_SetPriority(DMA1_Channel1_IRQn, 1);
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

		LL_DMA_SetPeriphRequest(DMA1, LL_DMA_CHANNEL_1, LL_DMA_REQUEST_0);/* Select ADC as DMA transfer request */

		/* Set DMA transfer addresses of source and destination */
		LL_DMA_ConfigAddresses(DMA1,
								LL_DMA_CHANNEL_1,
								LL_ADC_DMA_GetRegAddr(ADC1, LL_ADC_DMA_REG_REGULAR_DATA),
								(uint32_t)&aADC1ConvertedData,
								LL_DMA_DIRECTION_PERIPH_TO_MEMORY);


		LL_DMA_SetDataLength(DMA1, LL_DMA_CHANNEL_1, ADC_CONVERTED_DATA_BUFFER_SIZE);/* Set DMA transfer size */

//		LL_DMA_EnableIT_TC(DMA1, LL_DMA_CHANNEL_1);/* Enable DMA transfer interruption: transfer complete */
//		LL_DMA_EnableIT_TE(DMA1, LL_DMA_CHANNEL_1);/* Enable DMA transfer interruption: transfer error */

		LL_DMA_EnableChannel(DMA1, LL_DMA_CHANNEL_1);

		/* Disable ADC DMA transfer request during calibration. hardware constraint */
		__IO uint32_t _tempDMAReg = LL_ADC_REG_GetDMATransfer(ADC1);
	    LL_ADC_REG_SetDMATransfer(ADC1, LL_ADC_REG_DMA_TRANSFER_NONE);
		LL_ADC_StartCalibration(ADC1, LL_ADC_SINGLE_ENDED);
		while((1== LL_ADC_IsCalibrationOnGoing(ADC1))&& (0!= _usTimeoutCounter))
		{
			_usTimeoutCounter--;
		}

		UTILI_usDelay(5000);/*Must delay after calibration and before ADC enable*/

	    LL_ADC_REG_SetDMATransfer(ADC1, _tempDMAReg); /* Restore ADC DMA transfer request after calibration */
		LL_ADC_Enable(ADC1);
	}
}

void MCUADC_Task(void)
{
	static uint32_t _ulTimeoutCounter_us;
	static uint32_t _ulBackOffTimestamp_s;

	switch(ucState)
	{
		case INIT_COUNTER:
			_ulBackOffTimestamp_s= MGT_GetTick();
			_ulTimeoutCounter_us= 1000* (SystemCoreClock/ 1000000);/*assuming clock in Mhz range*/
			ucState= WAIT_VREFINTRDY;
		case WAIT_VREFINTRDY:
			if((0== LL_PWR_IsActiveFlag_VREFINTRDY())&& (0!= _ulTimeoutCounter_us))
			{
				_ulTimeoutCounter_us--;
				break;
			}
			ucState= START_CONVERSION;
		case START_CONVERSION:
			LL_ADC_REG_StartConversion(ADC1);
			ucState= WAIT_CONVERSION_FINISH;
		case WAIT_CONVERSION_FINISH:
			if((0== LL_ADC_IsActiveFlag_EOS(ADC1))&& (0!= _ulTimeoutCounter_us))/*wait till end of ADC sequence*/
			{
				_ulTimeoutCounter_us--;
				break;
			}
			/*done*/
			if(0!= _ulTimeoutCounter_us)
			{
				LL_ADC_ClearFlag_EOS(ADC1);
				uwVRef= (__LL_ADC_CALC_VREFANALOG_VOLTAGE(aADC1ConvertedData[0], LL_ADC_RESOLUTION_12B));
				ucTemperature= (uint8_t)( __LL_ADC_CALC_TEMPERATURE( ADC_SENSORS_VRef_GetValue(), aADC1ConvertedData[1], LL_ADC_RESOLUTION_12B));
				DBG_PrintLine("Temperature: %d", ucTemperature);
			}
			else
			{
				/*TODO: restart ADC*/
			}

			/*deliberate low voltage*/
			if((uwVRef/ 1000.0)< config.sensors.lowVBattThreshold)
			{
				config.diagnostic.vRefDippedCount++;
				uwVRefLowDebounceCounter++;
				if(config.sensors.lowVBattDebounceValue<= uwVRefLowDebounceCounter)
				{
					uwVRefLowDebounceCounter= 0;
					bVRefIsLow= true;
				}
			}

			ucState= WAIT_BACK_OFF;
			bKeepAwake= false;
			break;

		case BACK_OFF:
			MGT_Sleep(McuAdc_TaskId, MGT_GetTick()- _ulBackOffTimestamp_s);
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
