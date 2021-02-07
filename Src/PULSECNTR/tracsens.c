/*
 * tracsens.c
 *
 *  Created on: 13 Jan 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#include "common.h"
#include "tracsens.h"

extern void (*fpCounterCompareCallback)(void);
extern void (*fpAutoReloadMatchCallback)(void);
extern void (*fpCounterChangedToUpCallback)(void);
extern void (*fpCounterChangedToDownCallback)(void);

static TRACSENS_Mode_t eMode= Normal;
__IO static int32_t lCntrErrorReading= 0;
__IO static int32_t lCntrMultiplier= 0;
__IO static int32_t lCntrBackwardFlowMarker= 0;
__IO static bool bAutoReloadArmed= true;
__IO static uint16_t uwCompareValue;
__IO static TRACSENS_CounterDirection_t eCounterDirection= Unknown;
__IO static TRACSENS_CounterDirection_t eExpectedDirection= Unknown;

static void TRACSENS_Power(bool _enable);

void TRACSENS_Init(TRACSENS_Mode_t _mode)
{
	LL_GPIO_InitTypeDef GPIO_InitStruct;

	eMode= _mode;

	MGT_EnablePortClock(LPTIM1_IN1_GPIO_Port);
    GPIO_InitStruct.Pin = LPTIM1_IN1_Pin;
    GPIO_InitStruct.Mode = LL_GPIO_MODE_ALTERNATE;
    GPIO_InitStruct.Pull = LL_GPIO_PULL_NO;
    GPIO_InitStruct.Speed = LL_GPIO_SPEED_FREQ_HIGH;
	GPIO_InitStruct.OutputType= LL_GPIO_OUTPUT_OPENDRAIN;
    GPIO_InitStruct.Alternate = LL_GPIO_AF_1;
    LL_GPIO_Init(LPTIM1_IN1_GPIO_Port, &GPIO_InitStruct);

	MGT_EnablePortClock(LPTIM1_IN2_GPIO_Port);
    GPIO_InitStruct.Pin = LPTIM1_IN2_Pin;
    GPIO_InitStruct.Mode = LL_GPIO_MODE_ALTERNATE;
    GPIO_InitStruct.Pull = LL_GPIO_PULL_NO;
    GPIO_InitStruct.Speed = LL_GPIO_SPEED_FREQ_HIGH;
	GPIO_InitStruct.OutputType= LL_GPIO_OUTPUT_OPENDRAIN;
    GPIO_InitStruct.Alternate = LL_GPIO_AF_1;
    LL_GPIO_Init(LPTIM1_IN2_GPIO_Port, &GPIO_InitStruct);

    NVIC_SetPriority(LPTIM1_IRQn, MGT_CFG_PULSE_CNTR_PRIORITY); /* LPTIM1 interrupt Init */
    NVIC_EnableIRQ(LPTIM1_IRQn);

	LL_RCC_SetLPTIMClockSource(LL_RCC_LPTIM1_CLKSOURCE_LSE);
    LL_APB1_GRP1_EnableClock(LL_APB1_GRP1_PERIPH_LPTIM1);
    LL_LPTIM_SetClockSource(LPTIM1, LL_LPTIM_CLK_SOURCE_INTERNAL);
    LL_LPTIM_SetPrescaler(LPTIM1, LL_LPTIM_PRESCALER_DIV1);
    LL_LPTIM_SetPolarity(LPTIM1, LL_LPTIM_OUTPUT_POLARITY_REGULAR);
    LL_LPTIM_SetUpdateMode(LPTIM1, LL_LPTIM_UPDATE_MODE_IMMEDIATE);
    LL_LPTIM_SetCounterMode(LPTIM1, LL_LPTIM_COUNTER_MODE_EXTERNAL);

    /*TODO: check if need to apply glitch filter*/
    //LL_LPTIM_ConfigClock(LPTIM1, LL_LPTIM_CLK_FILTER_8, LL_LPTIM_CLK_POLARITY_FALLING);

    LL_LPTIM_TrigSw(LPTIM1);
}

static void TRACSENS_Power(bool _enable)
{
}

void TRACSENS_StartCounting()
{
	TRACSENS_Power(true);

	if(Normal== eMode)
	{
		fpCounterCompareCallback= TRACSENS_CompareCallback;
		fpAutoReloadMatchCallback= TRACSENS_AutoReloadMatchCallback;
		fpCounterChangedToUpCallback= TRACSENS_CounterChangedToUpCallback;
		fpCounterChangedToDownCallback= TRACSENS_CounterChangedToDownCallback;
	}
	else if(Invert== eMode)
	{
		fpCounterCompareCallback= TRACSENS_AutoReloadMatchCallback;
		fpAutoReloadMatchCallback= TRACSENS_CompareCallback;
		fpCounterChangedToUpCallback= TRACSENS_CounterChangedToDownCallback;
		fpCounterChangedToDownCallback= TRACSENS_CounterChangedToUpCallback;
	}

	uwCompareValue=0x01;/*used once to detect direction*/

	LL_LPTIM_EnableIT_CMPM(LPTIM1);
	LL_LPTIM_EnableIT_ARRM(LPTIM1);
	LL_LPTIM_EnableIT_UP(LPTIM1);/*direction change from down to up*/
	LL_LPTIM_EnableIT_DOWN(LPTIM1);/*direction change from up to down*/

	LL_LPTIM_SetCompare(LPTIM1, uwCompareValue);/*we need this to know the initial pulse direction(which we don't know after reset)*/

	LL_LPTIM_SetEncoderMode(LPTIM1, LL_LPTIM_ENCODER_MODE_RISING_FALLING);
    LL_LPTIM_EnableEncoderMode(LPTIM1);
    LL_LPTIM_Enable(LPTIM1);
	LL_LPTIM_SetAutoReload(LPTIM1, TRACSENS_CFG_AUTORELOAD_VALUE);
    LL_LPTIM_StartCounter(LPTIM1, LL_LPTIM_OPERATING_MODE_CONTINUOUS);
    //LPTIM_FeedExternalClock();/*needed when using external clock in counter mode*/

    /*this is needed during power up as we always get extra pulse a bit while after start counting*/
	//UTILI_usDelay((true== config.misc.isReboot)? 30: 250);/*reboot needs shorter delay somehow*/
	//UTILI_usDelay(20);

	do/* 2 consecutive readings need to be the same*/
    {
    	lCntrErrorReading= LL_LPTIM_GetCounter(LPTIM1);
    }while(LL_LPTIM_GetCounter(LPTIM1)!= lCntrErrorReading);
}

void TRACSENS_CompareCallback(void)
{
	if(Unknown== eCounterDirection)/*initially we don't know. we choose forward cos this compare confirming it forward*/
	{
		eCounterDirection= Forward;
	}

	//DEBUG_IF_Print("CompareCallback:%d, multiplier:%d \r\n", eCounterDirection, lCntrMultiplier);
}

void TRACSENS_AutoReloadMatchCallback(void)
{
	if(Unknown== eCounterDirection)/*initially we don't know. we choose backward cos we have a compare int to choose forward*/
	{
		eCounterDirection= Backward;
	}

	/*check and set cos sometimes direction interrupt will occur simultaneously with ARR interrupt, but served after ARR*/
	if(LL_LPTIM_IsActiveFlag_UP(LPTIM1))
	{
		eCounterDirection= Forward;
	}
	else if(LL_LPTIM_IsActiveFlag_DOWN(LPTIM1))
	{
		eCounterDirection= Backward;
	}

	if(Forward== eCounterDirection)
	{
		lCntrMultiplier++;
	}
	else if(Backward== eCounterDirection)
	{
		lCntrMultiplier--;
	}

	//DEBUG_IF_Print("AutoReloadMatchCallback:%d, multiplier:%d \r\n", eCounterDirection, lCntrMultiplier);
}

void TRACSENS_CounterChangedToUpCallback(void)
{
	eCounterDirection= Forward;

	//DEBUG_IF_Print("CounterChangedToUpCallback:%d, multiplier:%d \r\n", eCounterDirection, lCntrMultiplier);
}

void TRACSENS_CounterChangedToDownCallback(void)
{
	int32_t _value;
    do/* 2 consecutive readings need to be the same*/
    {
    	_value= LL_LPTIM_GetCounter(LPTIM1);
    }while(LL_LPTIM_GetCounter(LPTIM1)!= _value);

	if(Invert== eMode)
	{
		_value= 0xFFFF& ((TRACSENS_CFG_AUTORELOAD_VALUE+ 1)- _value);
	}

	lCntrBackwardFlowMarker= _value+ 1;/*+1 to count this pulse*/
	eCounterDirection= Backward;

	//DEBUG_IF_Print("CounterChangedToDownCallback:%d, multiplier:%d \r\n", eCounterDirection, lCntrMultiplier);
}

void TRACSENS_StopCounting(void)
{
	TRACSENS_Power(false);
}

uint32_t TRACSENS_GetValue(void)
{
	uint16_t _valueRaw;
	int32_t _value;
    do/* 2 consecutive readings need to be the same*/
    {
    	_value= _valueRaw= LL_LPTIM_GetCounter(LPTIM1);
    }while(LL_LPTIM_GetCounter(LPTIM1)!= _value);

	if(Invert== eMode)
	{
		_value= 0xFFFF& ((TRACSENS_CFG_AUTORELOAD_VALUE+ 1)- _value);
	}

	_value+= (lCntrMultiplier* (TRACSENS_CFG_AUTORELOAD_VALUE+ 1));

	_value-= lCntrErrorReading;

	_value+= (config.pulseCntr.offsetPulse+ config.pulseCntr.lastPulse);

	//DEBUG_IF_Print("Direction:%d, multiplier:%d, valueRaw:%d, value:%d \r\n", eCounterDirection, lCntrMultiplier, _valueRaw, _value);
	return (uint32_t)_value;
}

uint32_t TRACSENS_GetBackflowValue(void)
{
	int32_t _value;
	int32_t _backwardValue;
    do/* 2 consecutive readings need to be the same*/
    {
    	_value= LL_LPTIM_GetCounter(LPTIM1);
    }while(LL_LPTIM_GetCounter(LPTIM1)!= _value);

	if(Invert== eMode)
	{
		_value= 0xFFFF& ((TRACSENS_CFG_AUTORELOAD_VALUE+ 1)- _value);
	}

    _value+= (lCntrMultiplier* (TRACSENS_CFG_AUTORELOAD_VALUE+ 1));
    _backwardValue= (lCntrBackwardFlowMarker- _value);

    return (uint32_t)((_backwardValue> 0)? _backwardValue: 0);
}


