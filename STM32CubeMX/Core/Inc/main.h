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
#include "stm32l4xx_ll_dac.h"
#include "stm32l4xx.h"
#include "stm32l4xx_ll_i2c.h"
#include "stm32l4xx_ll_crs.h"
#include "stm32l4xx_ll_rcc.h"
#include "stm32l4xx_ll_bus.h"
#include "stm32l4xx_ll_system.h"
#include "stm32l4xx_ll_exti.h"
#include "stm32l4xx_ll_cortex.h"
#include "stm32l4xx_ll_utils.h"
#include "stm32l4xx_ll_pwr.h"
#include "stm32l4xx_ll_dma.h"
#include "stm32l4xx_ll_spi.h"
#include "stm32l4xx_ll_gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Exported types ------------------------------------------------------------*/
/* USER CODE BEGIN ET */

/* USER CODE END ET */

/* Exported constants --------------------------------------------------------*/
/* USER CODE BEGIN EC */

/* USER CODE END EC */

/* Exported macro ------------------------------------------------------------*/
/* USER CODE BEGIN EM */

/* USER CODE END EM */

/* Exported functions prototypes ---------------------------------------------*/
void Error_Handler(void);

/* USER CODE BEGIN EFP */

/* USER CODE END EFP */

/* Private defines -----------------------------------------------------------*/
#define TAMPER_IN_Pin LL_GPIO_PIN_13
#define TAMPER_IN_GPIO_Port GPIOC
#define TILT_IN_Pin LL_GPIO_PIN_0
#define TILT_IN_GPIO_Port GPIOA
#define P_UP_PWR_2_Pin LL_GPIO_PIN_1
#define P_UP_PWR_2_GPIO_Port GPIOA
#define LC_2_Pin LL_GPIO_PIN_3
#define LC_2_GPIO_Port GPIOA
#define DAC_OUT_Pin LL_GPIO_PIN_4
#define DAC_OUT_GPIO_Port GPIOA
#define SPI_NSS_Pin LL_GPIO_PIN_0
#define SPI_NSS_GPIO_Port GPIOB
#define VBATT_ADC_Pin LL_GPIO_PIN_1
#define VBATT_ADC_GPIO_Port GPIOB
#define PWR_EN_RADIO_Pin LL_GPIO_PIN_2
#define PWR_EN_RADIO_GPIO_Port GPIOB
#define PWR_EN_Pin LL_GPIO_PIN_11
#define PWR_EN_GPIO_Port GPIOB
#define NFC_BUSY_Pin LL_GPIO_PIN_14
#define NFC_BUSY_GPIO_Port GPIOB
#define NFC_PWR_Pin LL_GPIO_PIN_15
#define NFC_PWR_GPIO_Port GPIOB
#define SER_DBG_TX_Pin LL_GPIO_PIN_9
#define SER_DBG_TX_GPIO_Port GPIOA
#define PWR_BY_MAG_Pin LL_GPIO_PIN_11
#define PWR_BY_MAG_GPIO_Port GPIOA
#define P_UP_PWR_3_Pin LL_GPIO_PIN_12
#define P_UP_PWR_3_GPIO_Port GPIOA
#define P_UP_PWR_1_Pin LL_GPIO_PIN_15
#define P_UP_PWR_1_GPIO_Port GPIOA
#define ADC_EN_CIRUIT_FLOAT_Pin LL_GPIO_PIN_3
#define ADC_EN_CIRUIT_FLOAT_GPIO_Port GPIOB
#define LC_1_Pin LL_GPIO_PIN_4
#define LC_1_GPIO_Port GPIOB
#define NB_IOT_RESET_Pin LL_GPIO_PIN_5
#define NB_IOT_RESET_GPIO_Port GPIOB
#define LC_3_Pin LL_GPIO_PIN_6
#define LC_3_GPIO_Port GPIOB
/* USER CODE BEGIN Private defines */

/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */

/************************ (C) COPYRIGHT STMicroelectronics *****END OF FILE****/
