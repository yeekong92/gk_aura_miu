/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    stm32l4xx_it.c
  * @brief   Interrupt Service Routines.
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

/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "stm32l4xx_it.h"
/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN TD */

/* USER CODE END TD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/* External variables --------------------------------------------------------*/

/* USER CODE BEGIN EV */

/* USER CODE END EV */

/******************************************************************************/
/*           Cortex-M4 Processor Interruption and Exception Handlers          */
/******************************************************************************/
/**
  * @brief This function handles Non maskable interrupt.
  */
void NMI_Handler(void)
{
  /* USER CODE BEGIN NonMaskableInt_IRQn 0 */

  /* USER CODE END NonMaskableInt_IRQn 0 */
  /* USER CODE BEGIN NonMaskableInt_IRQn 1 */

  /* USER CODE END NonMaskableInt_IRQn 1 */
}

/**
  * @brief This function handles Hard fault interrupt.
  */
void HardFault_Handler(void)
{
  /* USER CODE BEGIN HardFault_IRQn 0 */

  /* USER CODE END HardFault_IRQn 0 */
  while (1)
  {
    /* USER CODE BEGIN W1_HardFault_IRQn 0 */
    /* USER CODE END W1_HardFault_IRQn 0 */
  }
}

/**
  * @brief This function handles Memory management fault.
  */
void MemManage_Handler(void)
{
  /* USER CODE BEGIN MemoryManagement_IRQn 0 */

  /* USER CODE END MemoryManagement_IRQn 0 */
  while (1)
  {
    /* USER CODE BEGIN W1_MemoryManagement_IRQn 0 */
    /* USER CODE END W1_MemoryManagement_IRQn 0 */
  }
}

/**
  * @brief This function handles Prefetch fault, memory access fault.
  */
void BusFault_Handler(void)
{
  /* USER CODE BEGIN BusFault_IRQn 0 */

  /* USER CODE END BusFault_IRQn 0 */
  while (1)
  {
    /* USER CODE BEGIN W1_BusFault_IRQn 0 */
    /* USER CODE END W1_BusFault_IRQn 0 */
  }
}

/**
  * @brief This function handles Undefined instruction or illegal state.
  */
void UsageFault_Handler(void)
{
  /* USER CODE BEGIN UsageFault_IRQn 0 */

  /* USER CODE END UsageFault_IRQn 0 */
  while (1)
  {
    /* USER CODE BEGIN W1_UsageFault_IRQn 0 */
    /* USER CODE END W1_UsageFault_IRQn 0 */
  }
}

/**
  * @brief This function handles System service call via SWI instruction.
  */
void SVC_Handler(void)
{
  /* USER CODE BEGIN SVCall_IRQn 0 */

  /* USER CODE END SVCall_IRQn 0 */
  /* USER CODE BEGIN SVCall_IRQn 1 */

  /* USER CODE END SVCall_IRQn 1 */
}

/**
  * @brief This function handles Debug monitor.
  */
void DebugMon_Handler(void)
{
  /* USER CODE BEGIN DebugMonitor_IRQn 0 */

  /* USER CODE END DebugMonitor_IRQn 0 */
  /* USER CODE BEGIN DebugMonitor_IRQn 1 */

  /* USER CODE END DebugMonitor_IRQn 1 */
}

/**
  * @brief This function handles Pendable request for system service.
  */
void PendSV_Handler(void)
{
  /* USER CODE BEGIN PendSV_IRQn 0 */

  /* USER CODE END PendSV_IRQn 0 */
  /* USER CODE BEGIN PendSV_IRQn 1 */

  /* USER CODE END PendSV_IRQn 1 */
}

/**
  * @brief This function handles System tick timer.
  */
void SysTick_Handler(void)
{
  /* USER CODE BEGIN SysTick_IRQn 0 */

  /* USER CODE END SysTick_IRQn 0 */

  /* USER CODE BEGIN SysTick_IRQn 1 */

  /* USER CODE END SysTick_IRQn 1 */
}

/**
  * @brief  This function handles DMA1 interrupt request.
  * @param  None
  * @retval None
  */
void SPI1_TransactionCpltCallback(void);
void DMA1_Channel3_IRQHandler(void)
{
	if(1== LL_DMA_IsActiveFlag_TC3(DMA1))
	{
		LL_DMA_ClearFlag_TC3(DMA1);
		SPI1_TransactionCpltCallback();
	}
	LL_DMA_ClearFlag_GI3(DMA1);/*global int flag also need to be cleared*/
	//DEBUG_IF_Print("woken by DMA1_Channel3_IRQHandler.\r\n");
}

/**
  * @brief  This function handles DMA1 interrupt request.
  * @param  None
  * @retval None
  */
void DMA1_Channel4_IRQHandler(void)
{
}

void LPTIM2_ARRM_EventCallback(void);
void LPTIM2_CMPM_EventCallback(void);
/**
* @brief  This function handles LPTIM2 interrupts.
* @param  None
* @retval None
*/
void LPTIM2_IRQHandler(void)
{
	if(LL_LPTIM_IsActiveFlag_ARRM(LPTIM2) == 1)
	{
		LL_LPTIM_ClearFLAG_ARRM(LPTIM2);
		LPTIM2_ARRM_EventCallback();
	}

	if(LL_LPTIM_IsActiveFlag_CMPM(LPTIM2) == 1)
	{
		LL_LPTIM_ClearFLAG_CMPM(LPTIM2);
		LPTIM2_CMPM_EventCallback();
	}
}

void RTC_WKUP_EventCallback(void);
/**
  * Brief   This function handles RTC interrupt request.
  * Param   None
  * Retval  None
  */
void RTC_WKUP_IRQHandler(void)
{
  /* Check WUT flag */
  if(LL_RTC_IsActiveFlag_WUT(RTC) == 1)
  {
    LL_RTC_ClearFlag_WUT(RTC); /* Reset Wake up flag */
    LL_EXTI_ClearFlag_0_31(LL_EXTI_LINE_20);/* clear exti line 20 flag */

    RTC_WKUP_EventCallback();
  }
  else
  {
    /* Disable RTC_IRQn */
    NVIC_DisableIRQ(RTC_WKUP_IRQn);
  }
}

/**
 * DMA1 channel 4, channel 5, channel 6 and channel 7 interrupts.
 */
 void LPUART1_TransmitCpltCallback(void);
 void DMA2_Channel6_IRQHandler(void)
 {
 	if(1== LL_DMA_IsActiveFlag_TC6(DMA2))
 	{
 		LL_DMA_ClearFlag_TC6(DMA2);
 		LPUART1_TransmitCpltCallback();
 	}

 	LL_DMA_ClearFlag_GI6(DMA2);/*global int flag also need to be cleared*/
 	//DEBUG_IF_Print("woken by DMA1_Channel4_5_6_7_IRQHandler.\r\n");
 }


/**
 * Brief   This function handles LPUARTx Instance interrupt request.
 * Param   None
 * Retval  None
 */
void LPUART1_ReceiveCallback(uint8_t _data8);
void LPUART1_IRQHandler(void)
{
// /* Check WUF flag value in ISR register */
// if(LL_LPUART_IsActiveFlag_WKUP(LPUART1) && LL_LPUART_IsEnabledIT_WKUP(LPUART1))
// {
//   /* Configure LPUART1 transfer interrupts : */
//   /* Disable the UART Wake UP from stop mode Interrupt */
//   LL_LPUART_DisableIT_WKUP(LPUART1);
//
//   /* WUF flag clearing */
//   LL_LPUART_ClearFlag_WKUP(LPUART1);
//
//   /* Call function in charge of handling Character reception */
//   BC66_RxCpltCallback();
// }
// else
// {
//   /* Call Error function */
//   //Error_Callback();
// }
	if(1== LL_LPUART_IsActiveFlag_RXNE(LPUART1))
	{
		/* isr flag is automatically cleared by reading LPUART1->RDR*/
		LPUART1_ReceiveCallback(LL_LPUART_ReceiveData8(LPUART1));
	}
	else
	{
		WRITE_REG(LPUART1->ICR, 0xFFFF);
	}
}

/************************ (C) COPYRIGHT STMicroelectronics *****END OF FILE****/
