/*
 * syspower.c
 *
 *  Created on: 5 Feb 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#include "common.h"
#include "syspwr.h"
#include "ioctrl.h"

void SYSPWR_InitGPIO(void)
{
	LL_GPIO_InitTypeDef GPIO_InitStruct = {0};
	GPIO_InitStruct.Mode= LL_GPIO_MODE_ANALOG;
	GPIO_InitStruct.Pull= LL_GPIO_PULL_NO;

	/*except debug swdio(a13) and swclk(a14)*/
	GPIO_InitStruct.Pin= (	LL_GPIO_PIN_0| LL_GPIO_PIN_1| LL_GPIO_PIN_2| LL_GPIO_PIN_3| LL_GPIO_PIN_4|
							LL_GPIO_PIN_5| LL_GPIO_PIN_6| LL_GPIO_PIN_7| LL_GPIO_PIN_8| LL_GPIO_PIN_9|
							LL_GPIO_PIN_10|	LL_GPIO_PIN_11| LL_GPIO_PIN_12| LL_GPIO_PIN_15);
	//GPIO_InitStruct.Pin= LL_GPIO_PIN_ALL;
	LL_AHB2_GRP1_EnableClock(LL_AHB2_GRP1_PERIPH_GPIOA);
	LL_GPIO_Init(GPIOA, &GPIO_InitStruct);

	GPIO_InitStruct.Pin= LL_GPIO_PIN_ALL;
	LL_AHB2_GRP1_EnableClock(LL_AHB2_GRP1_PERIPH_GPIOB);
	LL_GPIO_Init(GPIOB, &GPIO_InitStruct);

	/*except debug LSE pins. Port C only have 3 pins*/
	GPIO_InitStruct.Pin= LL_GPIO_PIN_13;
	//GPIO_InitStruct.Pin= LL_GPIO_PIN_ALL;
	LL_AHB2_GRP1_EnableClock(LL_AHB2_GRP1_PERIPH_GPIOC);
	LL_GPIO_Init(GPIOC, &GPIO_InitStruct);

	GPIO_InitStruct.Pin= LL_GPIO_PIN_ALL;
	LL_AHB2_GRP1_EnableClock(LL_AHB2_GRP1_PERIPH_GPIOH);
	LL_GPIO_Init(GPIOH, &GPIO_InitStruct);
}

void SYSPWR_InitPower(void)
{
	IOCTRL_MainPower_Init(true);

	IOCTRL_RadioPower_Init(false);
	//IOCTRL_RadioPowerBypass_Init(false);/*never set to 1 when RadioPower is off, cos the pin will suck current*/
	//IOCTRL_NFCPower_Init(false);
	//IOCTRL_SEOnOff_Init(false);
}

void SYSPWR_InitStopMode(void)
{
	LL_DBGMCU_DisableDBGStopMode();
	//LL_DBGMCU_EnableDBGStopMode();
	//LL_DBGMCU_APB1_GRP1_FreezePeriph(LL_DBGMCU_APB1_GRP1_RTC_STOP);
	/*set in mgtclk*///LL_RCC_SetClkAfterWakeFromStop(LL_RCC_STOP_WAKEUPCLOCK_MSI);
}

void SYSPWR_EnterStopMode2(void)
{
	uint32_t _timestamp= SYS_GetTick_ms();

    LL_PWR_SetPowerMode(LL_PWR_MODE_STOP2); /* Enter STOP 2 mode */
    LL_LPM_EnableDeepSleep();  /* Set SLEEPDEEP bit of Cortex System Control Register */
    __WFI();/* Request Wait For Interrupt */

	SYSCLK_SyncTick();

	uint32_t _timestamp2= SYS_GetTick_ms();
	uint32_t _timestamp3= _timestamp2-_timestamp;
	//if(_timestamp3> 1)
		DBG_Print("SYS Slept for: %d ms (%u - %u).\r\n", _timestamp3, _timestamp2, _timestamp);
}
