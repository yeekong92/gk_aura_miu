/*
 * main.c
 *
 *  Created on: 16 Oct 2020
 *      Author: muhammad.ahmad@georgekent.net
 */

#include "common.h"
#include "bootloader.h"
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

#if PARTITION== 0
int MAIN_main(void)/*name changed so we don't enter here. Partition 0's main is in bootloader.c*/
#else
int main(void)
#endif
{
	///*for debug*/CFG_Store(&config);
	//config.system.mcuFrequency= 24000000;
	//config.pulser.mode= LCSENS_Mode;// TODO: ifdef for LC cos of shared pins
	SYS_PreInit();
	CFG_Load(&config);

//	config.pulser.mode= LCSENS_Mode;//LCSENS_Mode; TRACSENS_Mode
//	config.pulser.weight_liter= 1;//LCSENS_Mode; TRACSENS_Mode
//	config.pulser.tracsens.enableErrorPatternCheck= true;
//	config.nbiot.lwm2m.dtmon.rte[ALARMS_DtmonInstance].settings.alarms.activePeriod_s= 60;
//	config.sensors.flow.samplingPeriod_s= 60;
//  config.sensors.flow.burstSamplingPeriod_s= 30;
//	config.sensors.flow.burstThreshold= 3000;
//	config.sensors.flow.noflowSamplingPeriod_s= 300;
//	config.sensors.flow.leakageThreshold= 16;
//	config.sensors.flow.leakageSamplingPeriod_s= 300;
	//config.nbiot.gkcoap.retryBackoffMin_s= 60;

	///*for debug*/config.system.rteDisableSleep= true;
	//config.nbiot.enableRRCDrop= true;
	//config.nbiot.RRCDropPeriod_s= 3;
	//UTILI_Array_CopyString(config.system.fwVersion, "v1.7.N.0");
	//config.nbiot.lwm2m.enabled= config.nbiot.gkcoap.enabled= true;
	//config.nbiot.lwm2m.enabled= config.nbiot.gkcoap.enabled= false;
	//config.nbiot.lwm2m.enabled= true; config.nbiot.gkcoap.enabled= false;
	//config.nbiot.lwm2m.enabled= false; config.nbiot.gkcoap.enabled= true;
	//config.nbiot.modemMode= DISABLE_ModemMode;
	//config.sensors.ADCSensorsSamplingInterval_ms= SECONDS_TO_MILISECONDS(30),
//	config.nbiot.gkcoap.enabled= true;
//	config.nbiot.modemMode= APPLICATION_ModemMode;
//	config.nbiot.gkcoap.logTickType= 1;
//	config.nbiot.gkcoap.logTickSize= 1;
//	config.nbiot.gkcoap.logTickStartMask= 0xFFFFFF00;
//	config.nbiot.gkcoap.reportStartMask= 0xFFFFFFFFFF000000;/*0xYYMMDDhhmmss0000*/
//	config.nbiot.gkcoap.reportInterval_s= 300;

	SYS_Init();
	PULSER_Init(&(config.pulser));
	DIAG_Init(&(config.diagnostic));
	NFCTAG_Init();
	FAILSAFE_Init(&(config.failsafe));
	MSG_Init();
	SECURE_Init();
	SENSOR_Init(&(config.sensors));

	DBG_Init();
	//ALARM_Init(&(config.alarm));
	LOGGER_Init(&(config.log));
	NBIOT_Init(&(config.nbiot));
	//SLS32AIA_Init();/*not populated*/

	CFG_Store(&config);

	while( 3)
	{
		DBG_Task();
		NFCTAG_Task();
		PULSER_Task();
		SENSOR_Task();
		//ALARM_Task();
		LOGGER_Task();
		NBIOT_Task();
		MSG_Task();
		DIAG_Task();
		FAILSAFE_Task();
		SYS_Task();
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
