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
	if(config.failsafe.WDTTimeout_ms== (++(config.failsafe.rteSWDTCounter)))
	{
		if(true== config.system.rteDisableSleep)
		{
			config.failsafe.rteSWDTCounter= 0;
		}
		else
		{
			SYS_ExecuteRequest(SOFT_REBOOT_SysRequest);
		}
	}
}

void FAILSAFE_SWDT_Init(void)
{

}

void FAILSAFE_SWDT_Clear(void)
{
	config.failsafe.rteSWDTCounter= 0;
}

void FAILSAFE_IWDT_Init(void)
{
	LL_IWDG_Enable(IWDG);
	LL_IWDG_EnableWriteAccess(IWDG);
	LL_IWDG_SetPrescaler(IWDG, LL_IWDG_PRESCALER_256);
	LL_IWDG_SetReloadCounter(IWDG, 0x0FFF);
	while(1!= LL_IWDG_IsReady(IWDG))
	{
	}

	LL_IWDG_ReloadCounter(IWDG);
}

void FAILSAFE_IWDT_Clear(void)
{
	LL_IWDG_ReloadCounter(IWDG);
}

void FAILSAFE_WWDT_Init(void)
{
	LL_APB1_GRP1_EnableClock(LL_APB1_GRP1_PERIPH_WWDG);

	NVIC_SetPriority(WWDG_IRQn, SYS_CFG_WATCHDOG_PRIORITY);
	NVIC_EnableIRQ(WWDG_IRQn);

	LL_WWDG_SetCounter(WWDG, config.system.watchdogWindow);
	LL_WWDG_Enable(WWDG);
	LL_WWDG_SetPrescaler(WWDG, config.system.watchdogPrescaler);
	LL_WWDG_SetWindow(WWDG, config.system.watchdogWindow);
	LL_WWDG_EnableIT_EWKUP(WWDG);
}

void FAILSAFE_WWDT_Clear(void)
{
	LL_WWDG_SetCounter(WWDG, config.system.watchdogWindow);
}

void FAILSAFE_PVD_Init(bool _enable, uint32_t _pvdLevel)
{
	if(true== _enable)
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

		LL_PWR_SetPVDLevel(_pvdLevel);
		LL_PWR_EnablePVD();
	}
	else
	{
		NVIC_DisableIRQ(PVD_PVM_IRQn);
		LL_PWR_DisablePVD();
	}
}

void FAILSAFE_BOR_Init(uint32_t _borLevel)
{
	FLASH_OBProgramInitTypeDef _config= {0};

	HAL_FLASHEx_OBGetConfig(&_config );

	if((FLASH_OPTR_BOR_LEV& _config.USERConfig)== _borLevel)
	{
		return;
	}

	/*no escape, must reboot to set new option bytes*/
	SYS_ExecuteRequest(PREPARE_REBOOT_SysRequest);

	if(HAL_OK== HAL_FLASH_OB_Unlock())
	{
		_config.OptionType= OPTIONBYTE_USER;
		_config.USERType= OB_USER_BOR_LEV;
		_config.USERConfig= _borLevel;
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

static uint32_t _next;

void FAILSAFE_Init(void)
{
	FAILSAFE_CheckResetType();
	FAILSAFE_SWDT_Init();
	FAILSAFE_IWDT_Init();
	FAILSAFE_PVD_Init(config.system.PVDEnabled, config.system.PVDLevel);
	//FAILSAFE_BOR_Init(config.system.BORLevel);
}

void FAILSAFE_Task(void)
{
	/*do a periodic config store here*/
	FAILSAFE_IWDT_Clear();
}

uint8_t FAILSAFE_TaskState(void)
{
	return SLEEP_TaskState;
}
