/*
 * failsafe.c
 *
 *  Created on: 19 Nov 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#include "common.h"
#include "failsafe.h"

void HAL_SYSTICK_Callback(void) /*we use systick to detect software hang*/
{
	if(config.failsafe.SWDGTimeout_ms== (++(config.failsafe.rteSWDGCounter)))
	{
		if(true== config.system.rteDisableSleep)
		{
			config.failsafe.rteSWDGCounter= 0;
		}
		else
		{
			SYS_ExecuteRequest(SOFT_REBOOT_SysRequest);
		}
	}
}

void FAILSAFE_SWDG_Init(void)
{

}

void FAILSAFE_SWDG_Clear(void)
{
	config.failsafe.rteSWDGCounter= 0;
}

void FAILSAFE_IWDG_Init(void)
{
	if(false== config.failsafe.IWDGEnable)
	{
		return;
	}

	LL_IWDG_Enable(IWDG);
	LL_IWDG_EnableWriteAccess(IWDG);
	LL_IWDG_SetPrescaler(IWDG, config.failsafe.IWDGPrescaler);
	LL_IWDG_SetReloadCounter(IWDG, config.failsafe.IWDGReloadCounter);
	while(1!= LL_IWDG_IsReady(IWDG))
	{
	}

	LL_IWDG_ReloadCounter(IWDG);
}

void FAILSAFE_IWDG_Clear(void)
{
	LL_IWDG_ReloadCounter(IWDG);
}

void FAILSAFE_WWDG_Init(void)
{
	if(false== config.failsafe.WWDGEnable)
	{
		return;
	}

	LL_APB1_GRP1_EnableClock(LL_APB1_GRP1_PERIPH_WWDG);

	NVIC_SetPriority(WWDG_IRQn, SYS_CFG_WATCHDOG_PRIORITY);
	NVIC_EnableIRQ(WWDG_IRQn);

	LL_WWDG_SetCounter(WWDG, config.failsafe.WWDGWindow);
	LL_WWDG_Enable(WWDG);
	LL_WWDG_SetPrescaler(WWDG, config.failsafe.WWDGPrescaler);
	LL_WWDG_SetWindow(WWDG, config.failsafe.WWDGWindow);
	LL_WWDG_EnableIT_EWKUP(WWDG);
}

void FAILSAFE_WWDG_Clear(void)
{
	LL_WWDG_SetCounter(WWDG, config.failsafe.WWDGWindow);
}

void FAILSAFE_PVD_Init(void)
{
	if(false== config.failsafe.PVDEnable)
	{
		LL_APB2_GRP1_EnableClock(LL_APB2_GRP1_PERIPH_SYSCFG);
		LL_APB1_GRP1_EnableClock(LL_APB1_GRP1_PERIPH_PWR);

		NVIC_DisableIRQ(PVD_PVM_IRQn);
		LL_PWR_DisablePVD();
	}
	else
	{
		LL_EXTI_InitTypeDef EXTI_InitStruct;

		LL_APB2_GRP1_EnableClock(LL_APB2_GRP1_PERIPH_SYSCFG);
		LL_APB1_GRP1_EnableClock(LL_APB1_GRP1_PERIPH_PWR);

		EXTI_InitStruct.Line_0_31= LL_EXTI_LINE_16; /*PVD generate interrupt on this line*/
		EXTI_InitStruct.LineCommand= ENABLE;
		EXTI_InitStruct.Mode= LL_EXTI_MODE_IT;
		EXTI_InitStruct.Trigger= LL_EXTI_TRIGGER_RISING;/*rising will give interrupt when voltage is dropping*/
		LL_EXTI_Init(&EXTI_InitStruct);

		NVIC_SetPriority(PVD_PVM_IRQn, SYS_CFG_PVD_PRIORITY);
		NVIC_EnableIRQ(PVD_PVM_IRQn);

		LL_PWR_SetPVDLevel(config.failsafe.PVDLevel);
		LL_PWR_EnablePVD();
	}
}

void FAILSAFE_BOR_Init(void)
{
	FLASH_OBProgramInitTypeDef _config= {0};

	HAL_FLASHEx_OBGetConfig(&_config );

	if((FLASH_OPTR_BOR_LEV& _config.USERConfig)== config.failsafe.BORLevel)
	{
		return;
	}

	/*no escape, must reboot to set new option bytes*/
	SYS_ExecuteRequest(PREPARE_REBOOT_SysRequest);

	if(HAL_OK== HAL_FLASH_OB_Unlock())
	{
		_config.OptionType= OPTIONBYTE_USER;
		_config.USERType= OB_USER_BOR_LEV;
		_config.USERConfig= config.failsafe.BORLevel;
		HAL_FLASHEx_OBProgram(&_config);
		//HAL_FLASH_OB_Lock();
		HAL_FLASH_OB_Launch();/*this will reset the mcu*/
	}
}

void FAILSAFE_CheckResetType(void)
{
	if(1== LL_RCC_IsActiveFlag_FWRST())
	{
		DBG_Print("Reset Type: FIREWALL\r\n");
	}

	if(1== LL_RCC_IsActiveFlag_OBLRST())
	{
		DBG_Print("Reset Type: OPTION BYTES LOADER\r\n");
	}

	if(1== LL_RCC_IsActiveFlag_PINRST())
	{
		DBG_Print("Reset Type: NRST PIN\r\n");
	}

	if(1== LL_RCC_IsActiveFlag_BORRST())
	{
		DBG_Print("Reset Type: BOR\r\n");
	}

	if(1== LL_RCC_IsActiveFlag_SFTRST())
	{
		DBG_Print("Reset Type: SOFTWARE\r\n");
	}

	if(1== LL_RCC_IsActiveFlag_IWDGRST())
	{
		DBG_Print("Reset Type: IWDG\r\n");
	}

	if(1== LL_RCC_IsActiveFlag_WWDGRST())
	{
		DBG_Print("Reset Type: WWDG\r\n");
	}

	if(1== LL_RCC_IsActiveFlag_LPWRRST())
	{
		DBG_Print("Reset Type: LOW POWER\r\n");
	}

	LL_RCC_ClearResetFlags();
}

void FAILSAFE_TLVRequest(TLV_t *_tlv)
{
	_tlv->rv[0]= SUCCESS;
	_tlv->rl= 1;

	switch(_tlv->t)
	{

		default:
			_tlv->rv[0]= ERROR;
			break;
	}
}

void FAILSAFE_Init(void)
{
	FAILSAFE_CheckResetType();
	FAILSAFE_SWDG_Init();
	FAILSAFE_IWDG_Init();
	FAILSAFE_WWDG_Init();
	FAILSAFE_PVD_Init();
	//FAILSAFE_BOR_Init();
}

void FAILSAFE_Task(void)
{
	/*do a periodic config store here*/
	FAILSAFE_IWDG_Clear();
}

uint8_t FAILSAFE_TaskState(void)
{
	return SLEEP_TaskState;
}
