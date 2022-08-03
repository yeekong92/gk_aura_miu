/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.h
  * @brief          : Header for main.c file.
  *                   This file contains the common defines of the application.
  ******************************************************************************
  * @attention
  *
  * <h2><center>&copy; Copyright (c) 2020 STMicroelectronics.
  * All rights reserved.</center></h2>
  *
  * This software component is licensed by ST under BSD 3-Clause license,
  * the "License"; You may not use this file except in compliance with the
  * License. You may obtain a copy of the License at:
  *                        opensource.org/licenses/BSD-3-Clause
  *
  ******************************************************************************
  */
/* USER CODE END Header */

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __MAIN_H
#define __MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "stm32l4xx_hal.h"
#include "stm32l4xx.h"
#include "stm32l4xx_ll_adc.h"
#include "stm32l4xx_ll_dac.h"
#include "stm32l4xx_ll_i2c.h"
#include "stm32l4xx_ll_crs.h"
#include "stm32l4xx_ll_rcc.h"
#include "stm32l4xx_ll_bus.h"
#include "stm32l4xx_ll_system.h"
#include "stm32l4xx_ll_exti.h"
#include "stm32l4xx_ll_rtc.h"
#include "stm32l4xx_ll_cortex.h"
#include "stm32l4xx_ll_utils.h"
#include "stm32l4xx_ll_pwr.h"
#include "stm32l4xx_ll_dma.h"
#include "stm32l4xx_ll_spi.h"
#include "stm32l4xx_ll_gpio.h"
#include "stm32l4xx_ll_lptim.h"
#include "stm32l4xx_ll_usart.h"
#include "stm32l4xx_ll_lpuart.h"
#include "stm32l4xx_ll_crc.h"
#include "stm32l4xx_ll_wwdg.h"
#include "stm32l4xx_ll_iwdg.h"
#include "stm32l4xx_ll_comp.h"
#include "stm32l4xx_ll_tim.h"

#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include <time.h>

#if defined(USE_FULL_ASSERT)
#include "stm32_assert.h"
#endif /* USE_FULL_ASSERT */

int main(void);
void Error_Handler(void);

#ifndef NVIC_PRIORITYGROUP_0

#define NVIC_PRIORITYGROUP_0         ((uint32_t)0x00000007) /*!< 0 bit  for pre-emption priority,
                                                                 4 bits for subpriority */
#define NVIC_PRIORITYGROUP_1         ((uint32_t)0x00000006) /*!< 1 bit  for pre-emption priority,
                                                                 3 bits for subpriority */
#define NVIC_PRIORITYGROUP_2         ((uint32_t)0x00000005) /*!< 2 bits for pre-emption priority,
                                                                 2 bits for subpriority */
#define NVIC_PRIORITYGROUP_3         ((uint32_t)0x00000004) /*!< 3 bits for pre-emption priority,
                                                                 1 bit  for subpriority */
#define NVIC_PRIORITYGROUP_4         ((uint32_t)0x00000003) /*!< 4 bits for pre-emption priority,
                                                                 0 bit  for subpriority */
#endif

/* Private defines -----------------------------------------------------------*/
//#define TAMPER_IN_Pin 				LL_GPIO_PIN_13
//#define TAMPER_IN_GPIO_Port 		GPIOC
//#define TILT_IN_Pin 				LL_GPIO_PIN_0
//#define TILT_IN_GPIO_Port 			GPIOA
//#define P_UP_PWR_2_Pin 				LL_GPIO_PIN_1
//#define P_UP_PWR_2_GPIO_Port 		GPIOA
//#define DAC_OUT_Pin 				LL_GPIO_PIN_4
//#define DAC_OUT_GPIO_Port 			GPIOA
//#define SPI_MISO_Pin 				LL_GPIO_PIN_6
//#define SPI_MISO_GPIO_Port 			GPIOA
//#define SPI_MOSI_Pin 				LL_GPIO_PIN_7
//#define SPI_MOSI_GPIO_Port 			GPIOA
//#define SPI_CLK_Pin 				LL_GPIO_PIN_5
//#define SPI_CLK_GPIO_Port 			GPIOA
//#define I2C_SDA_Pin 				LL_GPIO_PIN_10
//#define I2C_SDA_GPIO_Port 			GPIOA
//#define I2C_SCL_Pin 				LL_GPIO_PIN_8
//#define I2C_SCL_GPIO_Port 			GPIOB
//#define CS_EEPROM_Pin 				LL_GPIO_PIN_0
//#define CS_EEPROM_GPIO_Port 		GPIOB
//#define VBATT_ADC_Pin 				LL_GPIO_PIN_1
//#define VBATT_ADC_GPIO_Port 		GPIOB
//#define PWR_EN_RADIO_Pin 			LL_GPIO_PIN_2
//#define PWR_EN_RADIO_GPIO_Port 		GPIOB
//#define NB_IOT_RESET_Pin 			LL_GPIO_PIN_10
//#define NB_IOT_RESET_GPIO_Port 		GPIOB
//#define PWR_EN_Pin 					LL_GPIO_PIN_11
//#define PWR_EN_GPIO_Port 			GPIOB
//#define NFC_BUSY_Pin 				LL_GPIO_PIN_14
//#define NFC_BUSY_GPIO_Port 			GPIOB
//#define NFC_PWR_Pin 				LL_GPIO_PIN_15
//#define NFC_PWR_GPIO_Port 			GPIOB
//#define PWR_BY_MAG_Pin 				LL_GPIO_PIN_11
//#define PWR_BY_MAG_GPIO_Port 		GPIOA
//#define P_UP_PWR_3_Pin 				LL_GPIO_PIN_12
//#define P_UP_PWR_3_GPIO_Port 		GPIOA
//#define P_UP_PWR_1_Pin 				LL_GPIO_PIN_15
//#define P_UP_PWR_1_GPIO_Port 		GPIOA
//#define SER_DBG_TX_Pin 				LL_GPIO_PIN_9
//#define SER_DBG_TX_GPIO_Port 		GPIOA
//#define LC_1_Pin 					LL_GPIO_PIN_4
//#define LC_1_GPIO_Port 				GPIOB
//#define LC_2_LPTIM_IN_Pin 			LL_GPIO_PIN_5
//#define LC_2_LPTIM_IN_GPIO_Port 	GPIOB
//#define LC_3_Pin 					LL_GPIO_PIN_6
//#define LC_3_GPIO_Port 				GPIOB
//#define PWR_EXT_PULSER_Pin 			LL_GPIO_PIN_8
//#define PWR_EXT_PULSER_GPIO_Port 	GPIOB
//#define SIM_TAMPER_DT_Pin 			LL_GPIO_PIN_9
//#define SIM_TAMPER_DT_GPIO_Port 	GPIOB
//#define LPUART_TX_Pin 				LL_GPIO_PIN_2
//#define LPUART_TX_GPIO_Port 		GPIOA
//#define LPUART_RX_Pin 				LL_GPIO_PIN_10
//#define LPUART_RX_GPIO_Port 		GPIOB
//#define LPUART_RTS_Pin 				LL_GPIO_PIN_12
//#define LPUART_RTS_GPIO_Port 		GPIOB
//#define LPUART_CTS_Pin 				LL_GPIO_PIN_13
//#define LPUART_CTS_GPIO_Port 		GPIOB

#define MEMS_INT1_Pin 				GPIO_PIN_1
#define MEMS_INT1_GPIO_Port 		GPIOH
#define MEMS_INT1_SYCFG_EXTI_Port	LL_SYSCFG_EXTI_PORTH
#define MEMS_INT1_SYCFG_EXTI_Line	LL_SYSCFG_EXTI_LINE1
#define MEMS_INT1_EXTI_Line 		LL_EXTI_LINE_1
#define MEMS_INT1_EXTI_IRQn			EXTI1_IRQn
#define MEMS_INT2_Pin 				GPIO_PIN_0
#define MEMS_INT2_GPIO_Port 		GPIOH
#define MEMS_INT2_SYCFG_EXTI_Port	LL_SYSCFG_EXTI_PORTH
#define MEMS_INT2_SYCFG_EXTI_Line	LL_SYSCFG_EXTI_LINE0
#define MEMS_INT2_EXTI_Line 		LL_EXTI_LINE_0
#define MEMS_INT2_EXTI_IRQn			EXTI0_IRQn
#define VBATT_ADC_Pin 				GPIO_PIN_0
#define VBATT_ADC_GPIO_Port 		GPIOA
#define COMP2_INP_CH1_Pin 			GPIO_PIN_3
#define COMP2_INP_CH1_GPIO_Port 	GPIOA
#define DAC1_OUT1_Pin 				GPIO_PIN_4
#define DAC1_OUT1_GPIO_Port 		GPIOA
#define TAMPER_IN_Pin 				GPIO_PIN_5
#define TAMPER_IN_GPIO_Port 		GPIOA
#define TAMPER_IN_SYCFG_EXTI_Port	LL_SYSCFG_EXTI_PORTA
#define TAMPER_IN_SYCFG_EXTI_Line	LL_SYSCFG_EXTI_LINE5
#define TAMPER_IN_EXTI_Line 		LL_EXTI_LINE_5
#define TAMPER_IN_EXTI_IRQn			EXTI9_5_IRQn
#define RS_TAMPER_Pin 				GPIO_PIN_3
#define RS_TAMPER_GPIO_Port 		GPIOB
#define RS_TAMPER_SYCFG_EXTI_Port	LL_SYSCFG_EXTI_PORTB
#define RS_TAMPER_SYCFG_EXTI_Line	LL_SYSCFG_EXTI_LINE3
#define RS_TAMPER_EXTI_Line 		LL_EXTI_LINE_3
#define RS_TAMPER_EXTI_IRQn 		EXTI3_IRQn
#define SPI1_MISO_Pin 				GPIO_PIN_6
#define SPI1_MISO_GPIO_Port 		GPIOA
#define SPI1_MOSI_Pin 				GPIO_PIN_7
#define SPI1_MOSI_GPIO_Port 		GPIOA
#define SPI1_SCK_Pin 				GPIO_PIN_1
#define SPI1_SCK_GPIO_Port 			GPIOA
#define SPI1_NSS_Pin 				GPIO_PIN_0
#define SPI1_NSS_GPIO_Port 			GPIOB
#define LPUART1_RX_Pin 				GPIO_PIN_10
#define LPUART1_RX_GPIO_Port 		GPIOB
#define LPUART1_TX_Pin 				GPIO_PIN_11
#define LPUART1_TX_GPIO_Port 		GPIOB
#define SIM_DT_Pin 					GPIO_PIN_12
#define SIM_DT_GPIO_Port 			GPIOB
#define I2C1_SCL_Pin 				GPIO_PIN_8
#define I2C1_SCL_GPIO_Port 			GPIOB
#define I2C1_SDA_Pin 				GPIO_PIN_9
#define I2C1_SDA_GPIO_Port 			GPIOB
#define I2C2_SCL_Pin 				GPIO_PIN_13
#define I2C2_SCL_GPIO_Port 			GPIOB
#define I2C2_SDA_Pin 				GPIO_PIN_14
#define I2C2_SDA_GPIO_Port 			GPIOB
#define VBATT_DET_Pin 				GPIO_PIN_8
#define VBATT_DET_GPIO_Port 		GPIOA
#define USART1_TX_Pin 				GPIO_PIN_9
#define USART1_TX_GPIO_Port 		GPIOA
#define USART1_RX_Pin 				GPIO_PIN_10
#define USART1_RX_GPIO_Port 		GPIOA
#define PWR_BY_MAG_Pin 				GPIO_PIN_11
#define PWR_BY_MAG_GPIO_Port 		GPIOA
#define PWR_BY_MAG_SYCFG_EXTI_Port	LL_SYSCFG_EXTI_PORTA
#define PWR_BY_MAG_SYCFG_EXTI_Line	LL_SYSCFG_EXTI_LINE11
#define PWR_BY_MAG_EXTI_Line 		LL_EXTI_LINE_11
#define PWR_BY_MAG_EXTI_IRQn 		EXTI15_10_IRQn
#define NFC_BUSY_Pin 				GPIO_PIN_2
#define NFC_BUSY_GPIO_Port 			GPIOA
#define NFC_BUSY_Pin 				GPIO_PIN_2
#define NFC_BUSY_GPIO_Port 			GPIOA
#define NFC_BUSY_SYSCFG_EXTI_Port	LL_SYSCFG_EXTI_PORTA
#define NFC_BUSY_SYSCFG_EXTI_Line	LL_SYSCFG_EXTI_LINE2
#define NFC_BUSY_EXTI_Line 			LL_EXTI_LINE_2
#define NFC_BUSY_EXTI_IRQn 			EXTI2_IRQn
#define NFC_PWR_Pin 				GPIO_PIN_12
#define NFC_PWR_GPIO_Port 			GPIOA
#define COMP2_INP_CH2_Pin 			GPIO_PIN_4
#define COMP2_INP_CH2_GPIO_Port 	GPIOB
#define PWR_EN_Pin 					GPIO_PIN_6
#define PWR_EN_GPIO_Port 			GPIOB
#define NB_PWR_BYPASS_Pin 			GPIO_PIN_1
#define NB_PWR_BYPASS_GPIO_Port 	GPIOB
#define NB_ONOFF_Pin 				GPIO_PIN_15
#define NB_ONOFF_GPIO_Port 			GPIOA
#define NB_PWR_EN_Pin 				GPIO_PIN_2
#define NB_PWR_EN_GPIO_Port 		GPIOB
#define NB_RESET_Pin 				GPIO_PIN_3
#define NB_RESET_GPIO_Port 			GPIOH
#define NB_PSM_EINT_Pin 			GPIO_PIN_13
#define NB_PSM_EINT_GPIO_Port 		GPIOC
#define LPTIM1_IN1_Pin				GPIO_PIN_5
#define LPTIM1_IN1_GPIO_Port 		GPIOB
#define LPTIM1_IN2_Pin				GPIO_PIN_7
#define LPTIM1_IN2_GPIO_Port 		GPIOB
#define LPTIM1_IN2_SYCFG_EXTI_Port	LL_SYSCFG_EXTI_PORTB
#define LPTIM1_IN2_SYCFG_EXTI_Line	LL_SYSCFG_EXTI_LINE7
#define LPTIM1_IN2_EXTI_Line 		LL_EXTI_LINE_7
#define LPTIM1_IN2_EXTI_IRQn 		EXTI9_5_IRQn
#define FUEL_GAUGE_ALRT_Pin		 			GPIO_PIN_15
#define FUEL_GAUGE_ALRT_GPIO_Port	 		GPIOB
#define FUEL_GAUGE_ALRT_SYSCFG_EXTI_Port	LL_SYSCFG_EXTI_PORTB
#define FUEL_GAUGE_ALRT_SYSCFG_EXTI_Line	LL_SYSCFG_EXTI_LINE15
#define FUEL_GAUGE_ALRT_EXTI_Line 			LL_EXTI_LINE_15
#define FUEL_GAUGE_ALRT_EXTI_IRQn 			EXTI15_10_IRQn
#define LPTIM1_IN1_Pin 				GPIO_PIN_5
#define LPTIM1_IN1_GPIO_Port 		GPIOB
#define LPTIM1_IN2_Pin 				GPIO_PIN_7
#define LPTIM1_IN2_GPIO_Port 		GPIOB
#define COMP2_INP_CH1_Pin 			GPIO_PIN_3
#define COMP2_INP_CH1_GPIO_Port 	GPIOA
#define COMP2_INP_CH2_Pin 			GPIO_PIN_4
#define COMP2_INP_CH2_GPIO_Port 	GPIOB

typedef struct
{
	uint8_t Tg; /*group tag*/
	uint8_t t;	/*tag*/
	uint8_t l;	/*request length*/
	uint8_t *v;	/*request value*/
	uint8_t rl; /*response length*/
	uint8_t *rv;/*response value*/
}TLV_t;

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */

/************************ (C) COPYRIGHT STMicroelectronics *****END OF FILE****/
