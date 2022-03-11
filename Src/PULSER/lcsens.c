/*
 * lcsens.c
 *
 *  Created on: 22 Feb 2022
 *      Author: muhammad.ahmad@georgekent.net
 */

#include "common.h"
#include "lcsens.h"

static LCSENS_t *pConfig;

static void LCSENS_Init_IO(void)
{
	LL_GPIO_InitTypeDef GPIO_InitStruct;

	/*these pins control the switch that disconnect the inductors
	 * from interfering with neighbors signals*/
	SYS_EnablePortClock(LPTIM1_IN1_GPIO_Port);
    GPIO_InitStruct.Pin = LPTIM1_IN1_Pin;/*LC_CN1*/
    GPIO_InitStruct.Mode = LL_GPIO_MODE_OUTPUT;
    GPIO_InitStruct.Pull = LL_GPIO_PULL_NO;
    GPIO_InitStruct.Speed = LL_GPIO_SPEED_FREQ_LOW;
	GPIO_InitStruct.OutputType= LL_GPIO_OUTPUT_PUSHPULL;
    LL_GPIO_Init(LPTIM1_IN1_GPIO_Port, &GPIO_InitStruct);

	SYS_EnablePortClock(LPTIM1_IN2_GPIO_Port);
    GPIO_InitStruct.Pin = LPTIM1_IN2_Pin;/*LC_CN2*/
    GPIO_InitStruct.Mode = LL_GPIO_MODE_OUTPUT;
    GPIO_InitStruct.Pull = LL_GPIO_PULL_NO;
    GPIO_InitStruct.Speed = LL_GPIO_SPEED_FREQ_LOW;
	GPIO_InitStruct.OutputType= LL_GPIO_OUTPUT_PUSHPULL;
    LL_GPIO_Init(LPTIM1_IN2_GPIO_Port, &GPIO_InitStruct);

	SYS_EnablePortClock(TAMPER_IN_GPIO_Port);
    GPIO_InitStruct.Pin = TAMPER_IN_Pin;/*LC_CN3*/
    GPIO_InitStruct.Mode = LL_GPIO_MODE_OUTPUT;
    GPIO_InitStruct.Pull = LL_GPIO_PULL_NO;
    GPIO_InitStruct.Speed = LL_GPIO_SPEED_FREQ_LOW;
	GPIO_InitStruct.OutputType= LL_GPIO_OUTPUT_PUSHPULL;
    LL_GPIO_Init(TAMPER_IN_GPIO_Port, &GPIO_InitStruct);


	/*these pins are where the oscillating signals are
	 * activated and then sampled by comparator*/
	SYS_EnablePortClock(COMP2_INP_CH1_GPIO_Port);
    GPIO_InitStruct.Pin = COMP2_INP_CH1_Pin;
    GPIO_InitStruct.Mode = LL_GPIO_MODE_OUTPUT;
    GPIO_InitStruct.Pull = LL_GPIO_PULL_NO;
    GPIO_InitStruct.Speed = LL_GPIO_SPEED_FREQ_HIGH;
	GPIO_InitStruct.OutputType= LL_GPIO_OUTPUT_PUSHPULL;
    LL_GPIO_Init(COMP2_INP_CH1_GPIO_Port, &GPIO_InitStruct);

	SYS_EnablePortClock(COMP2_INP_CH2_GPIO_Port);
    GPIO_InitStruct.Pin = COMP2_INP_CH2_Pin;
    GPIO_InitStruct.Mode = LL_GPIO_MODE_OUTPUT;
    GPIO_InitStruct.Pull = LL_GPIO_PULL_NO;
    GPIO_InitStruct.Speed = LL_GPIO_SPEED_FREQ_HIGH;
	GPIO_InitStruct.OutputType= LL_GPIO_OUTPUT_PUSHPULL;
    LL_GPIO_Init(COMP2_INP_CH2_GPIO_Port, &GPIO_InitStruct);

	SYS_EnablePortClock(COMP2_INP_CH3_GPIO_Port);
    GPIO_InitStruct.Pin = COMP2_INP_CH3_Pin;
    GPIO_InitStruct.Mode = LL_GPIO_MODE_OUTPUT;
    GPIO_InitStruct.Pull = LL_GPIO_PULL_NO;
    GPIO_InitStruct.Speed = LL_GPIO_SPEED_FREQ_HIGH;
	GPIO_InitStruct.OutputType= LL_GPIO_OUTPUT_PUSHPULL;
    LL_GPIO_Init(COMP2_INP_CH3_GPIO_Port, &GPIO_InitStruct);
}

static void LCSENS_Init_DAC(void)
{
	LL_GPIO_InitTypeDef GPIO_InitStruct;

	SYS_EnablePortClock(DAC1_OUT1_GPIO_Port);
	GPIO_InitStruct.Pin = DAC1_OUT1_Pin;
	GPIO_InitStruct.Mode = LL_GPIO_MODE_ANALOG;
	GPIO_InitStruct.Pull = LL_GPIO_PULL_NO;
	LL_GPIO_Init(DAC1_OUT1_GPIO_Port, &GPIO_InitStruct);

	LL_APB1_GRP1_EnableClock(LL_APB1_GRP1_PERIPH_DAC1);

	LL_DAC_DisableTrigger(DAC1, LL_DAC_CHANNEL_1);
	LL_DAC_SetOutputBuffer(DAC1, LL_DAC_CHANNEL_1, LL_DAC_OUTPUT_BUFFER_DISABLE);
	LL_DAC_ConvertData8RightAligned(DAC1, LL_DAC_CHANNEL_1, pConfig->sensor[0].DACLevel[0]);
}

static void LCSENS_Init_COMP(void)
{
	LL_COMP_InitTypeDef COMP_InitStruct;
	/*
	 * when used with 4Mz and below,
	 *  - set PowerMode to  LL_COMP_POWERMODE_MEDIUMSPEED, this can compesate DAC stabilization after wakeup.
	 *  - LL_PWR_EnableFastWakeUp() can be enabled.
	 * when used with 16Mhz and below,
	 * 	- set PowerMode to LL_COMP_POWERMODE_MEDIUMSPEED, LL_COMP_POWERMODE_ULTRALOWPOWER will give inaccurate pulse reading but won't save current much.
	 * 	- LL_PWR_EnableFastWakeUp() has to be disabled cos unstable reading between run and stop mode.*/
	COMP_InitStruct.PowerMode = LL_COMP_POWERMODE_MEDIUMSPEED;/*LL_COMP_POWERMODE_ULTRALOWPOWER produce different results for stopmode vs runmode*/
	COMP_InitStruct.InputPlus = LL_COMP_INPUT_PLUS_IO2;
	COMP_InitStruct.InputMinus = LL_COMP_INPUT_MINUS_DAC1_CH1;
	COMP_InitStruct.OutputPolarity = LL_COMP_OUTPUTPOL_NONINVERTED;
	LL_COMP_Init(COMP2, &COMP_InitStruct);

	LL_COMP_SetCommonWindowMode(__LL_COMP_COMMON_INSTANCE(COMP2), LL_COMP_WINDOWMODE_DISABLE);
	//LL_SYSCFG_VREFINT_EnableCOMP();

	/* Wait loop initialization and execution */
	/* Note: Variable divided by 2 to compensate partially CPU processing cycles */
	__IO uint32_t wait_loop_index = 0;
	wait_loop_index = (LL_COMP_DELAY_VOLTAGE_SCALER_STAB_US * (SystemCoreClock / (1000000 * 2)));
	while(wait_loop_index != 0)
	{
		wait_loop_index--;
	}

	//LL_COMP_SetOutputLPTIM(COMP2, LL_COMP_OUTPUT_LPTIM1_IN1_COMP2);/*direct comp output to lptim1 to count the pulses*/
}

static void LCSENS_Init_LPTIM1(void)
{
	LL_RCC_SetLPTIMClockSource(LL_RCC_LPTIM1_CLKSOURCE_LSE);

    LL_APB1_GRP1_EnableClock(LL_APB1_GRP1_PERIPH_LPTIM1);
    LL_LPTIM_SetClockSource(LPTIM1, LL_LPTIM_CLK_SOURCE_EXTERNAL);/*using external clock, will lose 5 initil pulses*/
    //LL_LPTIM_SetClockSource(LPTIM1, LL_LPTIM_CLK_SOURCE_INTERNAL);
    LL_LPTIM_SetPrescaler(LPTIM1, LL_LPTIM_PRESCALER_DIV1);
    LL_LPTIM_SetPolarity(LPTIM1, LL_LPTIM_OUTPUT_POLARITY_REGULAR);
    LL_LPTIM_SetUpdateMode(LPTIM1, LL_LPTIM_UPDATE_MODE_IMMEDIATE);
    LL_LPTIM_SetCounterMode(LPTIM1, LL_LPTIM_COUNTER_MODE_EXTERNAL);
    LL_LPTIM_TrigSw(LPTIM1);

    LL_LPTIM_ConfigTrigger(LPTIM1, LL_LPTIM_TRIG_SOURCE_COMP2, LL_LPTIM_TRIG_FILTER_NONE,LL_LPTIM_TRIG_POLARITY_RISING);

    LL_LPTIM_Enable(LPTIM1);
	LL_LPTIM_SetAutoReload(LPTIM1, LCSENS_CFG_LPTIM1_AUTORELOAD_VALUE);
    LL_LPTIM_StartCounter(LPTIM1, LL_LPTIM_OPERATING_MODE_CONTINUOUS);
}

static void LCSENS_Init_LPTIM2(void)
{
	LL_RCC_SetLPTIMClockSource(LL_RCC_LPTIM1_CLKSOURCE_LSE);

    NVIC_SetPriority(LPTIM2_IRQn, SYS_CFG_PULSE_CNTR_PRIORITY);
    NVIC_EnableIRQ(LPTIM2_IRQn);

    LL_APB1_GRP2_EnableClock(LL_APB1_GRP2_PERIPH_LPTIM2);
    LL_LPTIM_SetClockSource(LPTIM2, LL_LPTIM_CLK_SOURCE_INTERNAL);
    LL_LPTIM_SetPrescaler(LPTIM2, LL_LPTIM_PRESCALER_DIV1);
    LL_LPTIM_SetPolarity(LPTIM2, LL_LPTIM_OUTPUT_POLARITY_REGULAR);
    LL_LPTIM_SetUpdateMode(LPTIM2, LL_LPTIM_UPDATE_MODE_IMMEDIATE);
    LL_LPTIM_SetCounterMode(LPTIM2, LL_LPTIM_COUNTER_MODE_INTERNAL);
	LL_LPTIM_EnableIT_ARRM(LPTIM2);
    LL_LPTIM_TrigSw(LPTIM2);
    LL_LPTIM_Enable(LPTIM2);
}

__STATIC_INLINE void LCSENS_TempoTimer_Start(uint32_t _period)
{
    LL_LPTIM_Enable(LPTIM2);
	LL_LPTIM_ClearFLAG_ARRM(LPTIM2);
	LL_LPTIM_SetAutoReload(LPTIM2, _period+  LL_LPTIM_GetCounter(LPTIM2));
    LL_LPTIM_StartCounter(LPTIM2, LL_LPTIM_OPERATING_MODE_CONTINUOUS);
}

void LCSENS_ARRM_TempoTimer_HitCallback(void)
{
    LL_LPTIM_Disable(LPTIM2);
}

void LCSENS_Init(LCSENS_t *_config)
{
	//use 0 for min
	pConfig->transitionTable[0b100]= 1;
	pConfig->transitionTable[0b110]= 1;
	pConfig->transitionTable[0b010]= 4;
	pConfig->transitionTable[0b011]= 4;
	pConfig->transitionTable[0b001]= 6;
	pConfig->transitionTable[0b101]= 6;
	pConfig->transitionTable[0b000]= 7;//2 sensors broke
	//use 8 for max
	pConfig->transitionTable[0b111]= 0xFF;//all sensors broke

	for(int i= 0; i< LCSENS_CFG_SENSOR_COUNT; i++)
	{
		if(0== pConfig->sensor[i].detectThreshold)
		{
			pConfig->sensor[i].detectThreshold= (pConfig->sensor[i].maxCount* pConfig->sensor[i].detectPercentage)/ 100;
		}
	}

	LCSENS_Init_IO();
	LCSENS_Init_DAC();
	LCSENS_Init_COMP();
	LCSENS_Init_LPTIM1();/*as counter*/
	LCSENS_Init_LPTIM2();/*as timer for tempo*/
}
