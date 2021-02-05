/*
 * digitalsensor.c
 *
 *  Created on: 16 Jan 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#include "common.h"
#include "digitalsensor.h"

static void DIGISENSOR_Init_TamperIn(void);
static void DIGISENSOR_Init_RSTamper(void);

__IO ITStatus DIGISENSOR_Interrupt_TamperIn= RESET;
__IO ITStatus DIGISENSOR_Interrupt_RSTamper= RESET;
uint32_t DIGISENSOR_Counter_TamperIn= 0;
uint32_t DIGISENSOR_Counter_RSTamper= 0;
uint32_t DIGISENSOR_TotalCounter_TamperIn= 0;
uint32_t DIGISENSOR_TotalCounter_RSTamper= 0;

static void DIGISENSOR_Init_TamperIn(void)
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

static void DIGISENSOR_Init_RSTamper(void)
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

uint32_t DIGISENSOR_GetCount_TamperIN(void)
{
	return DIGISENSOR_TotalCounter_TamperIn- DIGISENSOR_Counter_TamperIn;
}

uint32_t DIGISENSOR_GetTotalCount_TamperIN(void)
{
	return DIGISENSOR_TotalCounter_TamperIn;
}

void DIGISENSOR_ClearCount_TamperIN(void)
{
	DIGISENSOR_Counter_TamperIn= DIGISENSOR_TotalCounter_TamperIn;
}

void  DIGISENSOR_ClearTotal_TamperIN(void)
{
	DIGISENSOR_TotalCounter_RSTamper= 0;
}

uint32_t DIGISENSOR_GetCount_RSTamper(void)
{
	return DIGISENSOR_TotalCounter_RSTamper- DIGISENSOR_Counter_RSTamper;
}

uint32_t DIGISENSOR_GetTotalCount_RSTamper(void)
{
	return DIGISENSOR_TotalCounter_RSTamper;
}

void DIGISENSOR_ClearCount_RSTamper(void)
{
	DIGISENSOR_Counter_RSTamper= DIGISENSOR_TotalCounter_RSTamper;
}

void  DIGISENSOR_ClearTotal_RSTamper(void)
{
	DIGISENSOR_TotalCounter_RSTamper= 0;
}

void DIGISENSOR_Init(void)
{
	DIGISENSOR_Init_TamperIn();
	DIGISENSOR_Init_RSTamper();
}

void DIGISENSOR_Task(void)
{
	if(SET== DIGISENSOR_Interrupt_TamperIn)
	{
		DIGISENSOR_Interrupt_TamperIn= RESET;
		DIGISENSOR_TotalCounter_TamperIn++;
	}

	if(SET== DIGISENSOR_Interrupt_RSTamper)
	{
		DIGISENSOR_Interrupt_RSTamper= RESET;
		DIGISENSOR_TotalCounter_RSTamper++;
	}
}

uint8_t DIGISENSOR_TaskState(void)
{
	return false;
}
