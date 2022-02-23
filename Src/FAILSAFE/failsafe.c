/*
 * failsafe.c
 *
 *  Created on: 19 Nov 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#include "common.h"
#include "failsafe.h"

static FAILSAFE_t *pConfig;
uint32_t FAILSAFE_ulSWDGCounter= 0;

bool FAILSAFE_SWDGTimeout(void) /*we use systick to detect software hang*/
{
	if(config.failsafe.SWDGTimeout_ms== (++(FAILSAFE_ulSWDGCounter)))
	{
		FAILSAFE_SWDG_Clear();
		return true;
	}
	return false;
}

void FAILSAFE_CFG_Check(void)
{
	if((config.flash.failsafeWordA!= FAILSAVE_CFG_WORD_A)|| (config.failsafe.failsafeWordB!= FAILSAVE_CFG_WORD_B))
	{
		config.failsafe.rteResetFlags|= FS_CORR_CFG_Reset;
		SYS_Reset();
	}
}

bool FAILSAFE_CFG_IsCorrupted(void)
{
	return (0!= (FS_CORR_CFG_Reset& LL_RTC_BAK_GetRegister(RTC, FS_RST_FLAGS_BKPReg)))? true: false;
}

void FAILSAFE_SWDG_Init(void)
{

}

void FAILSAFE_SWDG_Clear(void)
{
	FAILSAFE_ulSWDGCounter= 0;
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

void FAILSAFE_PVD_DeInit(void)
{
	LL_PWR_DisablePVD();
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

void FAILSAFE_Reset_Check(void)
{
	if(1== LL_RCC_IsActiveFlag_FWRST())
	{
		config.failsafe.rteResetFlags|= FIREWALL_Reset;
		DBG_Print("Reset Type: FIREWALL\r\n");
	}

	if(1== LL_RCC_IsActiveFlag_OBLRST())
	{
		config.failsafe.rteResetFlags|= OB_LOAD_Reset;
		DBG_Print("Reset Type: OPTION BYTES LOADER\r\n");
	}

	if(1== LL_RCC_IsActiveFlag_PINRST())
	{
		config.failsafe.rteResetFlags|= NRST_PIN_Reset;
		DBG_Print("Reset Type: NRST PIN\r\n");
	}

	if(1== LL_RCC_IsActiveFlag_BORRST())
	{
		config.failsafe.rteResetFlags|= BOR_Reset;
		DBG_Print("Reset Type: BOR\r\n");
	}

	if(1== LL_RCC_IsActiveFlag_SFTRST())
	{
		/*other reset*/
	}

	if(1== LL_RCC_IsActiveFlag_IWDGRST())
	{
		config.failsafe.rteResetFlags|= IWDG_Reset;
		DBG_Print("Reset Type: IWDG\r\n");
	}

	if(1== LL_RCC_IsActiveFlag_WWDGRST())
	{
		config.failsafe.rteResetFlags|= WWDG_Reset;
		DBG_Print("Reset Type: WWDG\r\n");
	}

	if(1== LL_RCC_IsActiveFlag_LPWRRST())
	{
		config.failsafe.rteResetFlags|= LOW_POWER_Reset;
		DBG_Print("Reset Type: LOW POWER\r\n");
	}

	LL_RCC_ClearResetFlags();
}

void FAILSAFE_Reset_Log(void)
{
	uint32_t _PC= LL_RTC_BAK_GetRegister(RTC, FS_RST_PC_BKPReg);
	uint32_t _flags= LL_RTC_BAK_GetRegister(RTC, FS_RST_FLAGS_BKPReg);
	uint32_t _timestamp= LL_RTC_BAK_GetRegister(RTC, FS_RST_TIMESTAMP_BKPReg);

	for(int i= 0; i< 32; i++)
	{
		uint32_t _flag= (_flags& (0b1<< i));
		if(0!= _flag)
		{
			config.failsafe.resetLog[config.failsafe.rteResetLogCounter% FAILSAVE_CFG_RESET_LOG_COUNT].PC= _PC;
			config.failsafe.resetLog[config.failsafe.rteResetLogCounter% FAILSAVE_CFG_RESET_LOG_COUNT].flag= _flag;
			config.failsafe.resetLog[config.failsafe.rteResetLogCounter% FAILSAVE_CFG_RESET_LOG_COUNT].timestamp= _timestamp;
			config.failsafe.rteResetLogCounter++;
			if(FAILSAVE_CFG_RESET_LOG_COUNT== config.failsafe.rteResetLogCounter)
			{
				break;
			}
		}
	}

	if(0!= (NMI_Reset& _flags)){DBG_Print("Reset Type: SOFTWARE: NMI\r\n");}
	if(0!= (HARDFAULT_Reset& _flags)){DBG_Print("Reset Type: SOFTWARE: HARDFAULT\r\n");}
	if(0!= (MEMANAGE_Reset& _flags)){DBG_Print("Reset Type: SOFTWARE: MEMANAGE\r\n");}
	if(0!= (BUSFAULT_Reset& _flags)){DBG_Print("Reset Type: SOFTWARE: BUSFAULT\r\n");}
	if(0!= (USAGEFAULT_Reset& _flags)){DBG_Print("Reset Type: SOFTWARE: USAGEFAULT\r\n");}
	if(0!= (SVC_HANDLER_Reset& _flags)){DBG_Print("Reset Type: SOFTWARE: SVC_HANDLER\r\n");}
	if(0!= (DEBUG_MON_Reset& _flags)){DBG_Print("Reset Type: SOFTWARE: DEBUG_MON\r\n");}
	if(0!= (PENDSV_Reset& _flags)){DBG_Print("Reset Type: SOFTWARE: PENDSV\r\n");}
	if(0!= (SWDG_Reset& _flags)){DBG_Print("Reset Type: SOFTWARE: SWDG\r\n");}
	if(0!= (USER_Reset& _flags)){DBG_Print("Reset Type: SOFTWARE: USER\r\n");}
	if(0!= (SHUTDOWN_Reset& _flags)){DBG_Print("Reset Type: SOFTWARE: SHUTDOWN\r\n");}
	if(0!= (FWU_Reset& _flags)){DBG_Print("Reset Type: SOFTWARE: FWU\r\n");}
	if(0!= (FS_CORR_CFG_Reset& _flags)){DBG_Print("Reset Type: SOFTWARE: FS_CORR_CFG\r\n");}
	if(0!= (PVD_PVM_Reset& _flags)){DBG_Print("Reset Type: SOFTWARE: PVD_PVM\r\n");}

	/*reset*/
	config.failsafe.rteResetFlags= 0;
	LL_RTC_BAK_SetRegister(RTC, FS_RST_PC_BKPReg, 0);
	LL_RTC_BAK_SetRegister(RTC, FS_RST_FLAGS_BKPReg, 0);
	LL_RTC_BAK_SetRegister(RTC, FS_RST_TIMESTAMP_BKPReg, 0);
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

void FAILSAFE_Save(void)
{
	LL_RTC_BAK_SetRegister(RTC, FS_RST_PC_BKPReg, config.failsafe.rtePC);
	LL_RTC_BAK_SetRegister(RTC, FS_RST_FLAGS_BKPReg, config.failsafe.rteResetFlags);
	LL_RTC_BAK_SetRegister(RTC, FS_RST_TIMESTAMP_BKPReg, SYSCLK_GetTimestamp_s());
}

void FAILSAFE_Init(FAILSAFE_t *_config)
{
	pConfig= _config;

	if(ERROR== CFG_ReadSingleStruct((uint8_t *)pConfig, sizeof(FAILSAFE_t), CFG_CONFIG_ADDRESS_FAILSAFE))
	{
		pConfig->failsafeWordB= FAILSAVE_CFG_WORD_B;
		pConfig->SWDGTimeout_ms= 25000;//25000,/*IWDG will force reset maximum at about 32sec, SWDG must timeout before that so that we can save config */
		pConfig->IWDGEnable= true;
		pConfig->IWDGPrescaler= LL_IWDG_PRESCALER_256;
		pConfig->IWDGReloadCounter= 0x0FFF;
		pConfig->WWDGEnable= false;
		pConfig->WWDGPrescaler= LL_WWDG_PRESCALER_8;
		pConfig->WWDGWindow= 0x7E;
		pConfig->PVDEnable= true;
		pConfig->PVDLevel= PWR_PVDLEVEL_1;
		pConfig->BORLevel= OB_BOR_LEVEL_1;
		pConfig->periodicStoreInterval_s= 3600;
		memset(pConfig->resetLog, 0, sizeof(FAILSAVE_ResetInfo_t)* FAILSAVE_CFG_RESET_LOG_COUNT);
		pConfig->rteResetLogCounter= 0;
		pConfig->rtePC= 0;
		pConfig->rteResetFlags= 0;
	}

	switch(pConfig->version)/*config migration*/
	{
		case 0x01:
		/*no break in-between*/
		default:
			pConfig->version= FAILSAFE_CFG_VERSION;
			break;
	}

	FAILSAFE_CFG_Check();
	FAILSAFE_Reset_Check();
	FAILSAFE_Reset_Log();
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
