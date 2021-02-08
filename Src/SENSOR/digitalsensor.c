/*
 * digitalsensor.c
 *
 *  Created on: 16 Jan 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#include "common.h"
#include "digitalsensor.h"

static void DIGISENSOR_TamperIn_Init(void);
static void DIGISENSOR_RSTamper_Init(void);

__IO ITStatus DIGISENSOR_TamperIn_Interrupt= RESET;
__IO ITStatus DIGISENSOR_RSTamper_Interrupt= RESET;
static uint32_t DIGISENSOR_TamperIn_Counter= 0;
static uint32_t DIGISENSOR_RSTamper_Counter= 0;
static uint32_t DIGISENSOR_TamperIn_TotalCounter= 0;
static uint32_t DIGISENSOR_RSTamper_TotalCounter= 0;

static bool bTamperInFlag= false;/*this flag has to be manuallay cleared*/
static bool bRSTamperFlag= false;/*this flag has to be manuallay cleared*/

static void DIGISENSOR_TamperIn_Init(void)
{
	LL_EXTI_InitTypeDef EXTI_InitStruct;

	MGT_EnablePortClock(TAMPER_IN_GPIO_Port);

	LL_APB2_GRP1_EnableClock(LL_APB2_GRP1_PERIPH_SYSCFG);
	LL_SYSCFG_SetEXTISource(TAMPER_IN_SYCFG_EXTI_Port, TAMPER_IN_SYCFG_EXTI_Line);

	LL_GPIO_SetPinPull(TAMPER_IN_GPIO_Port, TAMPER_IN_Pin, LL_GPIO_PULL_NO);
	LL_GPIO_SetPinMode(TAMPER_IN_GPIO_Port, TAMPER_IN_Pin, LL_GPIO_MODE_INPUT);

	EXTI_InitStruct.Line_0_31= TAMPER_IN_EXTI_Line;
	EXTI_InitStruct.LineCommand= ENABLE;
	EXTI_InitStruct.Mode= LL_EXTI_MODE_IT;
	EXTI_InitStruct.Trigger= LL_EXTI_TRIGGER_FALLING;
	LL_EXTI_Init(&EXTI_InitStruct);

	NVIC_SetPriority(TAMPER_IN_EXTI_IRQn, MGT_CFG_EXTI_PRIORITY);
	NVIC_EnableIRQ(TAMPER_IN_EXTI_IRQn);
}

uint32_t DIGISENSOR_TamperIN_GetCount(void)
{
	return DIGISENSOR_TamperIn_TotalCounter- DIGISENSOR_TamperIn_Counter;
}

uint32_t DIGISENSOR_TamperIN_GetTotalCount(void)
{
	return DIGISENSOR_TamperIn_TotalCounter;
}

void DIGISENSOR_TamperIN_ClearCount(void)
{
	DIGISENSOR_TamperIn_Counter= DIGISENSOR_TamperIn_TotalCounter;
}

void DIGISENSOR_TamperIN_ClearTotal(void)
{
	DIGISENSOR_RSTamper_TotalCounter= 0;
}

bool DIGISENSOR_TamperIN_GetFlag(void)
{
	return bTamperInFlag;
}

void DIGISENSOR_TamperIN_SetFlag(bool _flag)
{
	bTamperInFlag= _flag;
}

static void DIGISENSOR_RSTamper_Init(void)
{
	LL_EXTI_InitTypeDef EXTI_InitStruct;

	MGT_EnablePortClock(RS_TAMPER_GPIO_Port);

	LL_APB2_GRP1_EnableClock(LL_APB2_GRP1_PERIPH_SYSCFG);
	LL_SYSCFG_SetEXTISource(RS_TAMPER_SYCFG_EXTI_Port, RS_TAMPER_SYCFG_EXTI_Line);

	LL_GPIO_SetPinPull(RS_TAMPER_GPIO_Port, RS_TAMPER_Pin, LL_GPIO_PULL_NO);
	LL_GPIO_SetPinMode(RS_TAMPER_GPIO_Port, RS_TAMPER_Pin, LL_GPIO_MODE_INPUT);

	EXTI_InitStruct.Line_0_31= RS_TAMPER_EXTI_Line;
	EXTI_InitStruct.LineCommand= ENABLE;
	EXTI_InitStruct.Mode= LL_EXTI_MODE_IT;
	EXTI_InitStruct.Trigger= LL_EXTI_TRIGGER_FALLING;
	LL_EXTI_Init(&EXTI_InitStruct);

	NVIC_SetPriority(RS_TAMPER_EXTI_IRQn, MGT_CFG_EXTI_PRIORITY);
	NVIC_EnableIRQ(RS_TAMPER_EXTI_IRQn);
}

uint32_t DIGISENSOR_RSTamper_GetCount(void)
{
	return DIGISENSOR_RSTamper_TotalCounter- DIGISENSOR_RSTamper_Counter;
}

uint32_t DIGISENSOR_RSTamper_GetTotalCount(void)
{
	return DIGISENSOR_RSTamper_TotalCounter;
}

void DIGISENSOR_RSTamper_ClearCount(void)
{
	DIGISENSOR_RSTamper_Counter= DIGISENSOR_RSTamper_TotalCounter;
}

void DIGISENSOR_RSTamper_ClearTotal(void)
{
	DIGISENSOR_RSTamper_TotalCounter= 0;
}

bool DIGISENSOR_RSTamper_GetFlag(void)
{
	return bRSTamperFlag;
}

void DIGISENSOR_RSTamper_SetFlag(bool _flag)
{
	bRSTamperFlag= _flag;
}

void DIGISENSOR_Init(void)
{
	DIGISENSOR_TamperIn_Init();
	DIGISENSOR_RSTamper_Init();
}

void DIGISENSOR_Task(void)
{
	if(SET== DIGISENSOR_TamperIn_Interrupt)
	{
		DIGISENSOR_TamperIn_Interrupt= RESET;
		DIGISENSOR_TamperIn_TotalCounter++;
		bTamperInFlag= true;
	}

	if(SET== DIGISENSOR_RSTamper_Interrupt)
	{
		DIGISENSOR_RSTamper_Interrupt= RESET;
		DIGISENSOR_RSTamper_TotalCounter++;
		bRSTamperFlag= true;
	}
}

uint8_t DIGISENSOR_TaskState(void)
{
	return false;
}
