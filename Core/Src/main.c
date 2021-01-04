/*
 * main.c
 *
 *  Created on: 16 Oct 2020
 *      Author: muhammad.ahmad@georgekent.net
 */
#include "main.h"
#include "eeprom.h"
#include "lptim2.h"
#include "dbg.h"
#include "nfctag.h"
#include "nbiot.h"

int main(void)
{
 	MGT_Init();
	//CFG_Load(&config);
	CFG_Store(&config);
	CFG_Load(&config);
	EEPROM_Init();//SPI_Init();

	uint8_t buffer[256];
	/* fetch the logs from eeprom*/
	EEPROM_ReadJob(
		EEPROM_PARTITION_RADIO_LOG,
		(uint8_t *) buffer,
			16,
			0,
		5);//TODO: scrutinize this timeout value

	do
	{
		EEPROM_Job();
	}while(EEPROM_STATUS_BUSY== EEPROM_GetJobStatus());

	LL_DBGMCU_APB1_GRP2_FreezePeriph(LL_DBGMCU_APB1_GRP2_LPTIM2_STOP);
	LPTIM2_Init();
	DBG_Init();
	DBG_Print("Running in Main. \r\n");
	//NFCTAG_Init();
	NBIOT_Init();
	while( 1)
	{
		NBIOT_Task();
		DBG_Task();
		MGT_Task();
	}
}

void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */

  /* USER CODE END Error_Handler_Debug */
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
