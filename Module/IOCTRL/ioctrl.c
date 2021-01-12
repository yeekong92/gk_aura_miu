/*
 * ioctrl.c
 *
 *  Created on: 15 Dec 2018
 *      Author: muhammad.ahmad@georgekent.net
 */
#include "ioctrl.h"

//static TaskState_TypeDef  eTaskState= StopAble;
//
//void IOCTRL_MainPower_Init(bool _enable)
//{
//	LL_GPIO_InitTypeDef GPIO_InitStruct;
//	LL_IOP_GRP1_EnableClock(LL_IOP_GRP1_PERIPH_GPIOB);/* turn on gpiob clock */
//
//	IOCTRL_MainPower_Enable(_enable);
//	GPIO_InitStruct.Pin = PWR_EN_Pin;
//	GPIO_InitStruct.Mode = LL_GPIO_MODE_OUTPUT;
//	GPIO_InitStruct.OutputType = LL_GPIO_OUTPUT_PUSHPULL;
//	GPIO_InitStruct.Pull = LL_GPIO_PULL_UP;/*somehow for wmbus this need a pullup.(not checked for nbiot)*/
//	GPIO_InitStruct.Speed = LL_GPIO_SPEED_FREQ_LOW;
//	LL_GPIO_Init(GPIOB, &GPIO_InitStruct);
//}
//
//void IOCTRL_MainPower_Enable(bool _enable)
//{
//	if(true== _enable)
//	{
//		LL_GPIO_SetOutputPin(GPIOB, PWR_EN_Pin);
//	}
//	else
//	{
//		LL_GPIO_ResetOutputPin(GPIOB, PWR_EN_Pin);
//	}
//}
//
//void IOCTRL_PullUpPower1_Init(bool _enable)
//{
//	LL_GPIO_InitTypeDef GPIO_InitStruct;
//
//	LL_IOP_GRP1_EnableClock(LL_IOP_GRP1_PERIPH_GPIOA);
//
//	IOCTRL_PullUpPower1_Enable(_enable);
//	GPIO_InitStruct.Pin = P_UP_PWR_1_Pin;
//	GPIO_InitStruct.Mode = LL_GPIO_MODE_OUTPUT;
//	GPIO_InitStruct.OutputType = LL_GPIO_OUTPUT_PUSHPULL;
//	GPIO_InitStruct.Pull = LL_GPIO_PULL_NO;
//	GPIO_InitStruct.Speed = LL_GPIO_SPEED_FREQ_LOW;
//	LL_GPIO_Init(GPIOA, &GPIO_InitStruct);
//}
//
//void IOCTRL_PullUpPower1_Enable(bool _enable)
//{
//	if(true== _enable)
//	{
//		LL_GPIO_SetOutputPin(GPIOA, P_UP_PWR_1_Pin);
//	}
//	else
//	{
//		LL_GPIO_ResetOutputPin(GPIOA, P_UP_PWR_1_Pin);
//	}
//}
//
//void IOCTRL_PullUpPower2_Init(bool _enable)
//{
//	LL_GPIO_InitTypeDef GPIO_InitStruct;
//
//	LL_IOP_GRP1_EnableClock(LL_IOP_GRP1_PERIPH_GPIOA);
//
//	/* always on */
//	IOCTRL_PullUpPower2_Enable(_enable);
//	GPIO_InitStruct.Pin = P_UP_PWR_2_Pin;
//	GPIO_InitStruct.Mode = LL_GPIO_MODE_OUTPUT;
//	GPIO_InitStruct.OutputType = LL_GPIO_OUTPUT_PUSHPULL;
//	GPIO_InitStruct.Pull = LL_GPIO_PULL_NO;
//	GPIO_InitStruct.Speed = LL_GPIO_SPEED_FREQ_LOW;
//	LL_GPIO_Init(GPIOA, &GPIO_InitStruct);
//}
//
//void IOCTRL_PullUpPower2_Enable(bool _enable)
//{
//	if(true== _enable)
//	{
//		LL_GPIO_SetOutputPin(GPIOA, P_UP_PWR_2_Pin);
//	}
//	else
//	{
//		LL_GPIO_ResetOutputPin(GPIOA, P_UP_PWR_2_Pin);
//	}
//}
//
//void IOCTRL_PullUpPower3_Init(bool _enable)
//{
//	LL_GPIO_InitTypeDef GPIO_InitStruct;
//
//	LL_IOP_GRP1_EnableClock(LL_IOP_GRP1_PERIPH_GPIOA);
//
//	/* always on */
//	IOCTRL_PullUpPower3_Enable(_enable);
//	GPIO_InitStruct.Pin = P_UP_PWR_3_Pin;
//	GPIO_InitStruct.Mode = LL_GPIO_MODE_OUTPUT;
//	GPIO_InitStruct.OutputType = LL_GPIO_OUTPUT_PUSHPULL;
//	GPIO_InitStruct.Pull = LL_GPIO_PULL_NO;
//	GPIO_InitStruct.Speed = LL_GPIO_SPEED_FREQ_LOW;
//	LL_GPIO_Init(GPIOA, &GPIO_InitStruct);
//}
//
//void IOCTRL_PullUpPower3_Enable(bool _enable)
//{
//	if(true== _enable)
//	{
//		LL_GPIO_SetOutputPin(GPIOA, P_UP_PWR_3_Pin);
//	}
//	else
//	{
//		LL_GPIO_ResetOutputPin(GPIOA, P_UP_PWR_3_Pin);
//	}
//}
//
//void IOCTRL_ExtPulserPower_Init(bool _enable)
//{
//	LL_GPIO_InitTypeDef GPIO_InitStruct;
//
//	LL_IOP_GRP1_EnableClock(LL_IOP_GRP1_PERIPH_GPIOB);
//
//	IOCTRL_ExtPulserPower_Enable(_enable);
//	GPIO_InitStruct.Pin = PWR_EXT_PULSER_Pin;
//	GPIO_InitStruct.Mode = LL_GPIO_MODE_OUTPUT;
//	GPIO_InitStruct.OutputType = LL_GPIO_OUTPUT_PUSHPULL;
//	GPIO_InitStruct.Pull = LL_GPIO_PULL_NO;
//	GPIO_InitStruct.Speed = LL_GPIO_SPEED_FREQ_LOW;
//	LL_GPIO_Init(GPIOB, &GPIO_InitStruct);
//}
//
//void IOCTRL_ExtPulserPower_Enable(bool _enable)
//{
//	if(true== _enable)
//	{
//		LL_GPIO_SetOutputPin(GPIOB, PWR_EXT_PULSER_Pin);
//	}
//	else
//	{
//		LL_GPIO_ResetOutputPin(GPIOB, PWR_EXT_PULSER_Pin);
//	}
//}
//
void IOCTRL_NFCPower_Init(bool _enable)
{
	LL_GPIO_InitTypeDef GPIO_InitStruct;

	LL_AHB2_GRP1_EnableClock(LL_AHB2_GRP1_PERIPH_GPIOA);

	IOCTRL_NFCPower_Enable(_enable);
	GPIO_InitStruct.Pin = NFC_PWR_Pin;
	GPIO_InitStruct.Mode = LL_GPIO_MODE_OUTPUT;
	GPIO_InitStruct.OutputType = LL_GPIO_OUTPUT_PUSHPULL;
	GPIO_InitStruct.Pull = LL_GPIO_PULL_NO;
	GPIO_InitStruct.Speed = LL_GPIO_SPEED_FREQ_LOW;
	LL_GPIO_Init(NFC_PWR_GPIO_Port, &GPIO_InitStruct);
}

void IOCTRL_NFCPower_Enable(bool _enable)
{
	if(true== _enable)
	{
		LL_GPIO_SetOutputPin(NFC_PWR_GPIO_Port, NFC_PWR_Pin);
	}
	else
	{
		LL_GPIO_ResetOutputPin(NFC_PWR_GPIO_Port, NFC_PWR_Pin);
	}
}

bool IOCTRL_NFCPower_IsEnable(void)
{
	return (1== LL_GPIO_IsOutputPinSet(NFC_PWR_GPIO_Port, NFC_PWR_Pin))? true: false;
}

void IOCTRL_RadioPower_Init(bool _enable)
{
	LL_GPIO_InitTypeDef GPIO_InitStruct;

	LL_AHB2_GRP1_EnableClock(LL_AHB2_GRP1_PERIPH_GPIOB);

	IOCTRL_RadioPower_Enable(_enable);
	GPIO_InitStruct.Pin = NB_PWR_EN_Pin;
	GPIO_InitStruct.Mode = LL_GPIO_MODE_OUTPUT;
	GPIO_InitStruct.OutputType = LL_GPIO_OUTPUT_OPENDRAIN;
	GPIO_InitStruct.Pull = LL_GPIO_PULL_UP;
	GPIO_InitStruct.Speed = LL_GPIO_SPEED_FREQ_LOW;
	LL_GPIO_Init(NB_PWR_EN_GPIO_Port, &GPIO_InitStruct);
}

void IOCTRL_RadioPower_Enable(bool _enable)
{
	if(true== _enable)
	{
		LL_GPIO_SetOutputPin(NB_PWR_EN_GPIO_Port, NB_PWR_EN_Pin);
	}
	else
	{
		LL_GPIO_ResetOutputPin(NB_PWR_EN_GPIO_Port, NB_PWR_EN_Pin);
	}
}

void IOCTRL_RadioPowerSignal_Init(bool _enable)
{
	LL_GPIO_InitTypeDef GPIO_InitStruct;

	LL_AHB2_GRP1_EnableClock(LL_AHB2_GRP1_PERIPH_GPIOA);

	IOCTRL_RadioPowerSignal_Enable(_enable);
	GPIO_InitStruct.Pin = NB_ONOFF_Pin;
	GPIO_InitStruct.Mode = LL_GPIO_MODE_OUTPUT;
	GPIO_InitStruct.OutputType = LL_GPIO_OUTPUT_PUSHPULL;
	GPIO_InitStruct.Pull = LL_GPIO_PULL_NO;
	GPIO_InitStruct.Speed = LL_GPIO_SPEED_FREQ_LOW;
	LL_GPIO_Init(NB_ONOFF_GPIO_Port, &GPIO_InitStruct);
}

void IOCTRL_RadioPowerSignal_Enable(bool _enable)
{
	if(true== _enable)
	{
		LL_GPIO_SetOutputPin(NB_ONOFF_GPIO_Port, NB_ONOFF_Pin);
	}
	else
	{
		LL_GPIO_ResetOutputPin(NB_ONOFF_GPIO_Port, NB_ONOFF_Pin);
	}
}

void IOCTRL_RadioReset_Init(bool _enable)
{
	LL_GPIO_InitTypeDef GPIO_InitStruct;

	LL_AHB2_GRP1_EnableClock(LL_AHB2_GRP1_PERIPH_GPIOH);

	IOCTRL_RadioReset_Enable(_enable);
	GPIO_InitStruct.Pin = NB_RESET_Pin;
	GPIO_InitStruct.Mode = LL_GPIO_MODE_OUTPUT;
	GPIO_InitStruct.OutputType = LL_GPIO_OUTPUT_OPENDRAIN;
	GPIO_InitStruct.Pull = LL_GPIO_PULL_UP;
	GPIO_InitStruct.Speed = LL_GPIO_SPEED_FREQ_LOW;
	LL_GPIO_Init(NB_RESET_GPIO_Port, &GPIO_InitStruct);
}

void IOCTRL_RadioReset_Enable(bool _enable)
{
	if(true== _enable)
	{
		LL_GPIO_SetOutputPin(NB_RESET_GPIO_Port, NB_RESET_Pin);
	}
	else
	{
		LL_GPIO_ResetOutputPin(NB_RESET_GPIO_Port, NB_RESET_Pin);
	}
}

void IOCTRL_RadioPSM_Init(bool _enable)
{
	LL_GPIO_InitTypeDef GPIO_InitStruct;

	LL_AHB2_GRP1_EnableClock(LL_AHB2_GRP1_PERIPH_GPIOC);

	IOCTRL_RadioPSM_Enable(_enable);
	GPIO_InitStruct.Pin = NB_PSM_EINT_Pin;
	GPIO_InitStruct.Mode = LL_GPIO_MODE_OUTPUT;
	GPIO_InitStruct.OutputType = LL_GPIO_OUTPUT_OPENDRAIN;
	GPIO_InitStruct.Pull = LL_GPIO_PULL_UP;
	GPIO_InitStruct.Speed = LL_GPIO_SPEED_FREQ_LOW;
	LL_GPIO_Init(NB_PSM_EINT_GPIO_Port, &GPIO_InitStruct);
}

void IOCTRL_RadioPSM_Enable(bool _enable)
{
	if(true== _enable)
	{
		LL_GPIO_SetOutputPin(NB_PSM_EINT_GPIO_Port, NB_PSM_EINT_Pin);
	}
	else
	{
		LL_GPIO_ResetOutputPin(NB_PSM_EINT_GPIO_Port, NB_PSM_EINT_Pin);
	}
}

//#if ENABLE_NFC_EH == 1
//void IOCTRL_ADCEnCircuit_Init(bool _enable)
//{
//	LL_GPIO_InitTypeDef GPIO_InitStruct;
//
//	LL_IOP_GRP1_EnableClock(LL_IOP_GRP1_PERIPH_GPIOB);
//
//	IOCTRL_ADCEnCircuit_Enable(_enable);
//	GPIO_InitStruct.Pin = ADC_EN_CIRUIT_Pin;
//	GPIO_InitStruct.Mode = LL_GPIO_MODE_OUTPUT;
//	GPIO_InitStruct.OutputType = LL_GPIO_OUTPUT_PUSHPULL;
//	GPIO_InitStruct.Pull = LL_GPIO_PULL_NO;
//	GPIO_InitStruct.Speed = LL_GPIO_SPEED_FREQ_HIGH;
//	LL_GPIO_Init(GPIOB, &GPIO_InitStruct);
//}
//
//void IOCTRL_ADCEnCircuit_DeInit()
//{
//	LL_GPIO_InitTypeDef GPIO_InitStruct;
//
//	LL_IOP_GRP1_EnableClock(LL_IOP_GRP1_PERIPH_GPIOB);
//
//	IOCTRL_ADCEnCircuit_Enable(false);
//	GPIO_InitStruct.Pin = ADC_EN_CIRUIT_Pin;
//	GPIO_InitStruct.Mode = LL_GPIO_MODE_ANALOG;
//	GPIO_InitStruct.OutputType = LL_GPIO_OUTPUT_OPENDRAIN;
//	GPIO_InitStruct.Pull = LL_GPIO_PULL_NO;
//	LL_GPIO_Init(GPIOB, &GPIO_InitStruct);
//}
//
//void IOCTRL_ADCEnCircuit_Enable(bool _enable)
//{
//	if(true== _enable)
//	{
//		LL_GPIO_SetOutputPin(GPIOB, ADC_EN_CIRUIT_Pin);
//	}
//	else
//	{
//		LL_GPIO_ResetOutputPin(GPIOB, ADC_EN_CIRUIT_Pin);
//	}
//}
//#endif
//
//void IOCTRL_Init(void)
//{
//	//IOCTRL_MainPower_Init(config.misc.powerEnabled);/*this latches power for the whole board, enable by demand*/
//	//IOCTRL_PullUpPower1_Init(true);/*tamper in pullup*/
//	//IOCTRL_PullUpPower2_Init(true);/*tilt sensor pullup*/
//	//IOCTRL_PullUpPower3_Init(true);/*external tamper pullup, also used for Elster Pr6 backward flow pin*/
//	//IOCTRL_ExtPulserPower_Init(true);/*pull up power for pulser(reed or elster pr6 forward flow pin)*/
//	//IOCTRL_NFCPower_Init(false);/*NFC st25dv chip power by demand when using mailbox function*/
//	//IOCTRL_CtrlPower_Init(false);/*3lc pulser power control, enable by demand*/
//}
//
//void IOCTRL_Task(void)
//{
//}
//
//TaskState_TypeDef IOCTRL_TaskState(void)
//{
//	return eTaskState;
//}



