/*
 * lcsens.c
 *
 *  Created on: 22 Feb 2022
 *      Author: muhammad.ahmad@georgekent.net
 */

#include "common.h"
#include "lcsens.h"

static LCSENS_t *pConfig;

static void LCSENS_IO_Init(void)
{
	LL_GPIO_InitTypeDef GPIO_InitStruct;

	/*these pins are where the oscillating signals are
	 * activated and then sampled by comparator*/
	SYS_EnablePortClock(LC1_PIN_GPIO_Port);
    GPIO_InitStruct.Pin = LC1_PIN_Pin;
    GPIO_InitStruct.Mode = LL_GPIO_MODE_OUTPUT;
    GPIO_InitStruct.Pull = LL_GPIO_PULL_NO;
    GPIO_InitStruct.Speed = LL_GPIO_SPEED_FREQ_HIGH;
	GPIO_InitStruct.OutputType= LL_GPIO_OUTPUT_PUSHPULL;
    LL_GPIO_Init(LC1_PIN_GPIO_Port, &GPIO_InitStruct);
	LL_GPIO_SetOutputPin(LC1_PIN_GPIO_Port, LC1_PIN_Pin);/*default level*/
	LL_GPIO_SetPinMode(LC1_PIN_GPIO_Port, LC1_PIN_Pin, LL_GPIO_MODE_ANALOG);/*default mode*/

	SYS_EnablePortClock(LC2_PIN_GPIO_Port);
    GPIO_InitStruct.Pin = LC2_PIN_Pin;
    GPIO_InitStruct.Mode = LL_GPIO_MODE_OUTPUT;
    GPIO_InitStruct.Pull = LL_GPIO_PULL_NO;
    GPIO_InitStruct.Speed = LL_GPIO_SPEED_FREQ_HIGH;
	GPIO_InitStruct.OutputType= LL_GPIO_OUTPUT_PUSHPULL;
    LL_GPIO_Init(LC2_PIN_GPIO_Port, &GPIO_InitStruct);
	LL_GPIO_SetOutputPin(LC2_PIN_GPIO_Port, LC2_PIN_Pin);/*default level*/
	LL_GPIO_SetPinMode(LC2_PIN_GPIO_Port, LC2_PIN_Pin, LL_GPIO_MODE_ANALOG);/*default mode*/

	SYS_EnablePortClock(LC3_PIN_GPIO_Port);
    GPIO_InitStruct.Pin = LC3_PIN_Pin;
    GPIO_InitStruct.Mode = LL_GPIO_MODE_OUTPUT;
    GPIO_InitStruct.Pull = LL_GPIO_PULL_NO;
    GPIO_InitStruct.Speed = LL_GPIO_SPEED_FREQ_HIGH;
	GPIO_InitStruct.OutputType= LL_GPIO_OUTPUT_PUSHPULL;
    LL_GPIO_Init(LC3_PIN_GPIO_Port, &GPIO_InitStruct);
	LL_GPIO_SetOutputPin(LC3_PIN_GPIO_Port, LC3_PIN_Pin);/*default level*/
	LL_GPIO_SetPinMode(LC3_PIN_GPIO_Port, LC3_PIN_Pin, LL_GPIO_MODE_ANALOG);/*default mode*/

	/*these pins control the switch that disconnect the inductors
	 * from interfering with neighbors signals*/
	SYS_EnablePortClock(CN1_PIN_GPIO_Port);
	LL_GPIO_ResetOutputPin(CN1_PIN_GPIO_Port, CN1_PIN_Pin);
    GPIO_InitStruct.Pin = CN1_PIN_Pin;/*LC_CN1*/
    GPIO_InitStruct.Mode = LL_GPIO_MODE_OUTPUT;
    GPIO_InitStruct.Pull = LL_GPIO_PULL_NO;
    GPIO_InitStruct.Speed = LL_GPIO_SPEED_FREQ_LOW;
	GPIO_InitStruct.OutputType= LL_GPIO_OUTPUT_PUSHPULL;
    LL_GPIO_Init(CN1_PIN_GPIO_Port, &GPIO_InitStruct);

	SYS_EnablePortClock(CN2_PIN_GPIO_Port);
	LL_GPIO_ResetOutputPin(CN2_PIN_GPIO_Port, CN2_PIN_Pin);
    GPIO_InitStruct.Pin = CN2_PIN_Pin;/*LC_CN2*/
    GPIO_InitStruct.Mode = LL_GPIO_MODE_OUTPUT;
    GPIO_InitStruct.Pull = LL_GPIO_PULL_NO;
    GPIO_InitStruct.Speed = LL_GPIO_SPEED_FREQ_LOW;
	GPIO_InitStruct.OutputType= LL_GPIO_OUTPUT_PUSHPULL;
    LL_GPIO_Init(CN2_PIN_GPIO_Port, &GPIO_InitStruct);

	SYS_EnablePortClock(CN3_PIN_GPIO_Port);
	LL_GPIO_ResetOutputPin(CN3_PIN_GPIO_Port, CN3_PIN_Pin);
    GPIO_InitStruct.Pin = CN3_PIN_Pin;/*LC_CN3*/
    GPIO_InitStruct.Mode = LL_GPIO_MODE_OUTPUT;
    GPIO_InitStruct.Pull = LL_GPIO_PULL_NO;
    GPIO_InitStruct.Speed = LL_GPIO_SPEED_FREQ_LOW;
	GPIO_InitStruct.OutputType= LL_GPIO_OUTPUT_PUSHPULL;
    LL_GPIO_Init(CN3_PIN_GPIO_Port, &GPIO_InitStruct);
}

static void LCSENS_OPAMP_Init(void)
{
	LL_GPIO_InitTypeDef GPIO_InitStruct;

	/*this pin control the opamp on/off to save power*/
	SYS_EnablePortClock(OPAMP_PIN_GPIO_Port);
	LL_GPIO_ResetOutputPin(OPAMP_PIN_GPIO_Port, OPAMP_PIN_Pin);
	GPIO_InitStruct.Pin = OPAMP_PIN_Pin;
	GPIO_InitStruct.Mode = LL_GPIO_MODE_OUTPUT;
	GPIO_InitStruct.OutputType = LL_GPIO_OUTPUT_PUSHPULL;//Open drain + pull up will leak some current. Open drain + pull down won't work.
	GPIO_InitStruct.Pull = LL_GPIO_PULL_NO;
	GPIO_InitStruct.Speed = LL_GPIO_SPEED_FREQ_LOW;
	LL_GPIO_Init(OPAMP_PIN_GPIO_Port, &GPIO_InitStruct);
}

static void LCSENS_DAC_Init(void)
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
}

static void LCSENS_COMP_Init(void)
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

	//LL_COMP_SetOutputLPTIM(COMP2, LL_COMP_OUTPUT_CN1_PIN_COMP2);/*direct comp output to lptim1 to count the pulses*/
}

static void LCSENS_LPTIM2_Init(void)
{
	LL_RCC_SetLPTIMClockSource(LL_RCC_LPTIM2_CLKSOURCE_LSE);

    LL_APB1_GRP2_EnableClock(LL_APB1_GRP2_PERIPH_LPTIM2);
    LL_LPTIM_SetClockSource(LPTIM2, LL_LPTIM_CLK_SOURCE_EXTERNAL);/*using external clock, will lose 5 initil pulses*/
    //LL_LPTIM_SetClockSource(LPTIM2, LL_LPTIM_CLK_SOURCE_INTERNAL);
    LL_LPTIM_SetPrescaler(LPTIM2, LL_LPTIM_PRESCALER_DIV1);
    LL_LPTIM_SetPolarity(LPTIM2, LL_LPTIM_OUTPUT_POLARITY_REGULAR);
    LL_LPTIM_SetUpdateMode(LPTIM2, LL_LPTIM_UPDATE_MODE_IMMEDIATE);
    LL_LPTIM_SetCounterMode(LPTIM2, LL_LPTIM_COUNTER_MODE_EXTERNAL);
    LL_LPTIM_TrigSw(LPTIM2);

    LL_LPTIM_ConfigTrigger(LPTIM2, LL_LPTIM_TRIG_SOURCE_COMP2, LL_LPTIM_TRIG_FILTER_NONE,LL_LPTIM_TRIG_POLARITY_RISING);

    LL_LPTIM_Enable(LPTIM2);
	LL_LPTIM_SetAutoReload(LPTIM2, LCSENS_CFG_LPTIM2_AUTORELOAD_VALUE);
    LL_LPTIM_StartCounter(LPTIM2, LL_LPTIM_OPERATING_MODE_CONTINUOUS);
}

static void LCSENS_Sensor_Init(void)
{
	LCSENS_IO_Init();
	LCSENS_OPAMP_Init();
	LCSENS_DAC_Init();
	LCSENS_COMP_Init();
	LCSENS_LPTIM2_Init();/*as counter*/
}

static void LCSENS_Tempo_Init(void)
{
	LL_RCC_SetLPTIMClockSource(LL_RCC_LPTIM1_CLKSOURCE_LSE);

    NVIC_SetPriority(LPTIM1_IRQn, SYS_CFG_PULSE_CNTR_PRIORITY);
    NVIC_EnableIRQ(LPTIM1_IRQn);

    LL_APB1_GRP1_EnableClock(LL_APB1_GRP1_PERIPH_LPTIM1);
    LL_LPTIM_SetClockSource(LPTIM1, LL_LPTIM_CLK_SOURCE_INTERNAL);
    LL_LPTIM_SetPrescaler(LPTIM1, LL_LPTIM_PRESCALER_DIV1);
    LL_LPTIM_SetPolarity(LPTIM1, LL_LPTIM_OUTPUT_POLARITY_REGULAR);
    LL_LPTIM_SetUpdateMode(LPTIM1, LL_LPTIM_UPDATE_MODE_IMMEDIATE);
    LL_LPTIM_SetCounterMode(LPTIM1, LL_LPTIM_COUNTER_MODE_INTERNAL);
	LL_LPTIM_EnableIT_ARRM(LPTIM1);
    LL_LPTIM_TrigSw(LPTIM1);
    LL_LPTIM_Enable(LPTIM1);
}

__STATIC_INLINE void LCSENS_Tempo_Start(void)
{
    LL_LPTIM_Enable(LPTIM1);
	LL_LPTIM_ClearFLAG_ARRM(LPTIM1);
	LL_LPTIM_SetAutoReload(LPTIM1, 1+  LL_LPTIM_GetCounter(LPTIM1));
    LL_LPTIM_StartCounter(LPTIM1, LL_LPTIM_OPERATING_MODE_CONTINUOUS);
}

__STATIC_INLINE void LCSENS_Tempo_Stop(void)
{
    LL_LPTIM_Disable(LPTIM1);
}

__STATIC_INLINE void LCSENS_Tempo_Set(uint16_t _period)
{
	LL_LPTIM_SetAutoReload(LPTIM1, _period+  LL_LPTIM_GetCounter(LPTIM1));
}

#pragma GCC push_options
#pragma GCC optimize ("O0")
static uint32_t _timestamp;
void LCSENS_ARRM_Tempo_Callback(void)
{
	switch(pConfig->currTempo)
	{
		case INIT_Tempo:
			LCSENS_OPAMP_Enable();
			LCSENS_COMP_Enable();
			LCSENS_DAC_Enable();
			__DSB();__DSB();__DSB();__DSB();
			LCSENS_Tempo_Set(pConfig->sensor[0].dac[0].tempo);

			pConfig->currTempo++;

		case LC1_0_Tempo:
			//DBG_Print("Tempo %d at %d msec.\r\n", pConfig->currTempo, SYSCLK_GetTimestamp_ms()- _timestamp);
			//_timestamp= SYSCLK_GetTimestamp_ms();

			pConfig->currBitmap= 0;

			LCSENS_COMP_SetInput(LL_COMP_INPUT_PLUS_IO1);
			LCSENS_DAC_SetValue(pConfig->sensor[0].dac[0].level);
			LCSENS_IO_LC1_Enable();
			LCSENS_IO_LC1_Activate();
			LCSENS_IO_LC1_Sample();
			pConfig->prevCount= LL_LPTIM_GetCounter(LPTIM2);  /* Measure current value in LPTIM counter before starting oscillations */
			//LCSENS_Tempo_Set(pConfig->sensor[0].dac[0].tempo);

			pConfig->currTempo++;
			break;

		case LC1_1_Tempo:
//			DBG_Print("Tempo %d at %d msec.\r\n", pConfig->currTempo, SYSCLK_GetTimestamp_ms()- _timestamp);
//			_timestamp= SYSCLK_GetTimestamp_ms();

			LCSENS_DAC_SetValue(pConfig->sensor[0].dac[1].level);
			//LCSENS_Tempo_Set(pConfig->sensor[0].dac[1].tempo);

			pConfig->currTempo++;
			break;

		case LC2_0_Tempo:
			//DBG_Print("Tempo %d at %d msec.\r\n", pConfig->currTempo, SYSCLK_GetTimestamp_ms()- _timestamp);
			//_timestamp= SYSCLK_GetTimestamp_ms();

			LCSENS_IO_LC1_Disable();
			pConfig->currCount= LL_LPTIM_GetCounter(LPTIM1);
			pConfig->currCount= (pConfig->currCount>= pConfig->prevCount)? (pConfig->currCount- pConfig->prevCount): (pConfig->currCount+ (LCSENS_CFG_LPTIM2_AUTORELOAD_VALUE- pConfig->prevCount));
			pConfig->currBitmap|= (pConfig->currCount<= pConfig->sensor[0].detectThreshold)? 0b100: 0b000;

			LCSENS_COMP_SetInput(LL_COMP_INPUT_PLUS_IO2);
			LCSENS_DAC_SetValue(pConfig->sensor[1].dac[0].level);
			LCSENS_IO_LC2_Enable();
			LCSENS_IO_LC2_Activate();
			LCSENS_IO_LC2_Sample();
			pConfig->prevCount= LL_LPTIM_GetCounter(LPTIM2);  /* Measure current value in LPTIM counter before starting oscillations */
			//LCSENS_Tempo_Set(pConfig->sensor[1].dac[0].tempo);

			pConfig->currTempo++;
			break;

		case LC2_1_Tempo:
			//DBG_Print("Tempo %d at %d msec.\r\n", pConfig->currTempo, SYSCLK_GetTimestamp_ms()- _timestamp);
			//_timestamp= SYSCLK_GetTimestamp_ms();

			LCSENS_DAC_SetValue(pConfig->sensor[1].dac[1].level);
			//LCSENS_Tempo_Set(pConfig->sensor[1].dac[1].tempo);

			pConfig->currTempo++;
			break;

		case LC3_0_Tempo:
			//DBG_Print("Tempo %d at %d msec.\r\n", pConfig->currTempo, SYSCLK_GetTimestamp_ms()- _timestamp);
			//_timestamp= SYSCLK_GetTimestamp_ms();

			LCSENS_IO_LC2_Disable();
			pConfig->currCount= LL_LPTIM_GetCounter(LPTIM1);
			pConfig->currCount= (pConfig->currCount>= pConfig->prevCount)? (pConfig->currCount- pConfig->prevCount): (pConfig->currCount+ (LCSENS_CFG_LPTIM2_AUTORELOAD_VALUE- pConfig->prevCount));
			pConfig->currBitmap|= (pConfig->currCount<= pConfig->sensor[1].detectThreshold)? 0b010: 0b000;

			LCSENS_COMP_SetInput(LL_COMP_INPUT_PLUS_IO3);
			LCSENS_DAC_SetValue(pConfig->sensor[2].dac[0].level);
			LCSENS_IO_LC3_Enable();
			LCSENS_IO_LC3_Activate();
			LCSENS_IO_LC3_Sample();
			pConfig->prevCount= LL_LPTIM_GetCounter(LPTIM2);  /* Measure current value in LPTIM counter before starting oscillations */
			//LCSENS_Tempo_Set(pConfig->sensor[2].dac[0].tempo);

			pConfig->currTempo++;
			break;

		case LC3_1_Tempo:
			//DBG_Print("Tempo %d at %d msec.\r\n", pConfig->currTempo, SYSCLK_GetTimestamp_ms()- _timestamp);
			//_timestamp= SYSCLK_GetTimestamp_ms();

			LCSENS_DAC_SetValue(pConfig->sensor[2].dac[1].level);
			//LCSENS_Tempo_Set(pConfig->sensor[2].dac[1].tempo);

			pConfig->currTempo++;
			break;

		case FINAL_Tempo:
			//DBG_Print("Tempo %d at %d msec.\r\n", pConfig->currTempo, SYSCLK_GetTimestamp_ms()- _timestamp);
			//_timestamp= SYSCLK_GetTimestamp_ms();

			LCSENS_IO_LC3_Disable();
			pConfig->currCount= LL_LPTIM_GetCounter(LPTIM1);
			pConfig->currCount= (pConfig->currCount>= pConfig->prevCount)? (pConfig->currCount- pConfig->prevCount): (pConfig->currCount+ (LCSENS_CFG_LPTIM2_AUTORELOAD_VALUE- pConfig->prevCount));
			pConfig->currBitmap|= (pConfig->currCount<= pConfig->sensor[2].detectThreshold)? 0b001: 0b000;

			LCSENS_OPAMP_Disable();
			LCSENS_COMP_Disable();
			LCSENS_DAC_Disable();

			LCSENS_Tempo_Set(pConfig->tempo);

			pConfig->currTempo= 0;

			/*start processing*/
			pConfig->currTransitionVal= pConfig->transitionTable[pConfig->currBitmap];

			if((7== pConfig->currTransitionVal)|| (0xFF== pConfig->currTransitionVal))//error or sensors broke
			{
				if(0!= pConfig->prevTransitionVal)
				{
					pConfig->currTransitionVal= pConfig->prevTransitionVal;/*not necessarily sensor broke, for janz meter sometimes we just cant detect during transition., so we assign as previous value.*/
				}
				else
				{
					pConfig->currTransitionVal = 4;
				}
			}

			if((1== pConfig->currTransitionVal)&& (6== pConfig->prevTransitionVal))
			{
				pConfig->fwdTransitionCnt++;
				if(pConfig->initialTransitionVal== pConfig->currTransitionVal)
				{
					pConfig->fwdRevolutionCnt++;
				}
			}
			else if((6== pConfig->currTransitionVal)&& (1== pConfig->prevTransitionVal))
			{
				pConfig->bwdTransitionCnt++;
				if(pConfig->initialTransitionVal== pConfig->prevTransitionVal)
				{
					pConfig->bwdRevolutionCnt++;
				}
			}
			else if(pConfig->currTransitionVal> pConfig->prevTransitionVal)
			{
				pConfig->fwdTransitionCnt++;
				if(pConfig->initialTransitionVal== pConfig->currTransitionVal)
				{
					pConfig->fwdRevolutionCnt++;
				}
			}
			else if(pConfig->currTransitionVal< pConfig->prevTransitionVal)
			{
				pConfig->bwdTransitionCnt++;
				if(pConfig->initialTransitionVal== pConfig->prevTransitionVal)
				{
					pConfig->bwdRevolutionCnt++;
				}
			}

			pConfig->prevBitmap= pConfig->currBitmap;
			pConfig->prevTransitionVal= pConfig->currTransitionVal;
			break;

		default:
			//SYS_FailureHandler_HyperCritical();
			break;
	}
}
#pragma GCC pop_options

void LCSENS_Init(LCSENS_t *_config)
{
	pConfig= _config;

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

	pConfig->currTempo= LC1_0_Tempo;
	pConfig->tempo_hz= 1;
	pConfig->sensor[0].dac[0].tempo_us= //62;
	pConfig->sensor[0].dac[1].tempo_us= //62;
	pConfig->sensor[1].dac[0].tempo_us= //62;
	pConfig->sensor[1].dac[1].tempo_us= //62;
	pConfig->sensor[2].dac[0].tempo_us= //62;
	pConfig->sensor[2].dac[1].tempo_us= 31*3;

	pConfig->tempo= (HZ_TO_32768HZ_COUNTER(pConfig->tempo_hz));
	pConfig->sensor[0].dac[0].tempo= (MICROSEC_TO_32768HZ_COUNTER(pConfig->sensor[0].dac[0].tempo_us));
	pConfig->sensor[0].dac[1].tempo= (MICROSEC_TO_32768HZ_COUNTER(pConfig->sensor[0].dac[1].tempo_us));
	pConfig->sensor[1].dac[0].tempo= (MICROSEC_TO_32768HZ_COUNTER(pConfig->sensor[1].dac[0].tempo_us));
	pConfig->sensor[1].dac[1].tempo= (MICROSEC_TO_32768HZ_COUNTER(pConfig->sensor[1].dac[1].tempo_us));
	pConfig->sensor[2].dac[0].tempo= (MICROSEC_TO_32768HZ_COUNTER(pConfig->sensor[2].dac[0].tempo_us));
	pConfig->sensor[2].dac[1].tempo= (MICROSEC_TO_32768HZ_COUNTER(pConfig->sensor[2].dac[1].tempo_us));

	LCSENS_Sensor_Init();
	LCSENS_Tempo_Init();
	LCSENS_Tempo_Start();
	_timestamp= SYSCLK_GetTimestamp_ms();

	//LCSENS_Task();
}

void LCSENS_Task(void)
{
}

uint8_t LCSENS_TaskState(void)
{

}
