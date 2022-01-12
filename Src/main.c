/*
 * main.c
 *
 *  Created on: 16 Oct 2020
 *      Author: muhammad.ahmad@georgekent.net
 */

#include "common.h"
#include "failsafe.h"
#include "nbiot.h"
#include "ioctrl.h"
#include "pulser.h"
#include "logger.h"
#include "sensor.h"
#include "alarm.h"
#include "nfctag.h"
#include "security.h"
#include "dbg.h"
#include "msg.h"
#include "sls32aia010ms.h"
#include "lwm2m.h"
#include "stm32l4xx_it.h"

int main(void)
{
	DBG_Print("\r\n\r\n-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-\r\n");
//	DBG_Print("CFG_MCU_FLASH_SIZE: %d.\r\n", CFG_MCU_FLASH_SIZE);
//	DBG_Print("CFG_PARTITION_SIZE: %d.\r\n", CFG_PARTITION_SIZE);
//	DBG_Print("CFG_PARTITION_CONFIG_SIZE: %d.\r\n", CFG_PARTITION_CONFIG_SIZE);
//	DBG_Print("CFG_PARTITION_1_ADDR: %d.\r\n", CFG_PARTITION_1_ADDR);
//	DBG_Print("CFG_PARTITION_2_ADDR: %d.\r\n", CFG_PARTITION_2_ADDR);
//	DBG_Print("CFG_PARTITION_CONFIG_ADDR: %d.\r\n", CFG_PARTITION_CONFIG_ADDR);

	/*for debug*/
	//CFG_Store(&config);/*TODO: for some board(probably virgin board), reading a large amount of flash before we programmed something into it resulted in ecc error, and the stucked at nmi interrupt.*/
	/*end for debug*/

	//DBG_Print("key.cfg.user:%s.\r\n", UTILI_BytesToHexString(config.system.key.cfg.user, 16, NULL));
	SYS_PreInit();//DBG_Print("key.cfg.user:%s.\r\n", UTILI_BytesToHexString(config.system.key.cfg.user, 16, NULL));
	CFG_Load(&config);//DBG_Print("key.cfg.user:%s.\r\n", UTILI_BytesToHexString(config.system.key.cfg.user, 16, NULL));

 	/*for debug*/
	//config.system.rteDisableSleep= true;
	IOCTRL_MainPower_Enable(true);
 	/*end for debug*/

	SYS_Init();
	FAILSAFE_Init();
	RTC_Init();
	SYSCLK_SyncTick();
	DIAG_Init();
	MSG_Init();
	SECURE_Init();

	DBG_Init();
	NFCTAG_Init();

	PULSER_Init(TRACSENS_Mode);PULSER_Start();
	SENSOR_Init();
	ALARM_Init();
	LOGGER_Init();
	NBIOT_Init();

	//SLS32AIA_Init();

	DBG_Print("Fw Vers: %s.\r\n", config.system.fwVersion);
	DBG_Print("SysTick_Handler at  %d, count: %d \r\n", (uint32_t)&SysTick_Handler, HAL_GetTick());
	DBG_Print("\r\n----------------------------- PARTITION %d -----------------------------\r\n", config.flash.partition);
	//DBG_Print("sizeof(time_t): %d \r\n", sizeof(time_t));

	CFG_Store(&config);//DBG_Print("key.cfg.user:%s.\r\n", UTILI_BytesToHexString(config.system.key.cfg.user, 16, NULL));

	while( 3)
	{
		DBG_Task();
		NFCTAG_Task();
		PULSER_Task();
		SENSOR_Task();
		ALARM_Task();
		LOGGER_Task();
		NBIOT_Task();
		MSG_Task();
		DIAG_Task();
		FAILSAFE_Task();
		SYS_Task();
		if(DIGISENSOR_PBMag_IsActive())
		{
			SYS_FailureHandler_Critical();
		}
	}
}

void Error_Handler(void)
{
}

#ifdef  USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     tex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */

/************************ (C) COPYRIGHT STMicroelectronics *****END OF FILE****/
