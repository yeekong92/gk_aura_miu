/*
 * main.c
 *
 *  Created on: 16 Oct 2020
 *      Author: muhammad.ahmad@georgekent.net
 */

#include "main.h"
#include "common.h"
#include "pulsecntr.h"
#include "logger.h"
#include "sensor.h"
#include "nfctag.h"
#include "bc66_link.h"

int main(void)
{
 	MGT_PreInit();

	//CFG_Store(&config);/*TODO: for some board(probably virgin board), reading a large amount of flash before we programmed something into it resulted in ecc error, and the stuckead at nmi interrupt.*/
	CFG_Load(&config);
	CFG_Store(&config);
	MGT_Init();
	//PULSECNTR_Init(TRACSENS);
	DBG_Init();
	SENSOR_Init();
	NFCTAG_Init();
	BC66_LINK_Init();

	DBG_Print("Running in Main. \r\n");

	LOGGER_Init();

	while( 3)
	{
		//PULSECNTR_Task();
		BC66_LINK_Task();
		DBG_Task();
		SENSOR_Task();
		LOGGER_Task();
		MGT_Task();
	}
}


//M95M01_Init();//SPI_Init();
//
//uint8_t buffer[256];
///* fetch the logs from eeprom*/
//M95M01_ReadJob(
//	M95M01_PARTITION_RADIOLOG,
//	(uint8_t *) buffer,
//		16,
//		0,
//	5);//TODO: scrutinize this timeout value
//
//do
//{
//	M95M01_Job();
//}while(M95M01_STATUS_BUSY== M95M01_GetJobStatus());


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
