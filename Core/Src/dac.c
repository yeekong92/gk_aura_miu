/*
 * dac.c
 *
 *  Created on: 16 Oct 2020
 *      Author: muhammad.ahmad@georgekent.net
 */

#include "dac.h"

/**
  * @brief DAC1 Initialization Function
  * @param None
  * @retval None
  */
void MX_DAC1_Init(void)
{

//  /* USER CODE BEGIN DAC1_Init 0 */
//
//  /* USER CODE END DAC1_Init 0 */
//
//  LL_DAC_InitTypeDef DAC_InitStruct = {0};
//
//  LL_GPIO_InitTypeDef GPIO_InitStruct = {0};
//
//  /* Peripheral clock enable */
//  LL_APB1_GRP1_EnableClock(LL_APB1_GRP1_PERIPH_DAC1);
//
//  LL_AHB2_GRP1_EnableClock(LL_AHB2_GRP1_PERIPH_GPIOA);
//  /**DAC1 GPIO Configuration
//  PA4   ------> DAC1_OUT1
//  */
//  GPIO_InitStruct.Pin = DAC_OUT_Pin;
//  GPIO_InitStruct.Mode = LL_GPIO_MODE_ANALOG;
//  GPIO_InitStruct.Pull = LL_GPIO_PULL_NO;
//  LL_GPIO_Init(DAC_OUT_GPIO_Port, &GPIO_InitStruct);
//
//  /* USER CODE BEGIN DAC1_Init 1 */
//
//  /* USER CODE END DAC1_Init 1 */
//  /** DAC channel OUT1 config
//  */
//  DAC_InitStruct.TriggerSource = LL_DAC_TRIG_SOFTWARE;
//  DAC_InitStruct.WaveAutoGeneration = LL_DAC_WAVE_AUTO_GENERATION_NONE;
//  DAC_InitStruct.OutputBuffer = LL_DAC_OUTPUT_BUFFER_DISABLE;
//  DAC_InitStruct.OutputConnection = LL_DAC_OUTPUT_CONNECT_INTERNAL;
//  DAC_InitStruct.OutputMode = LL_DAC_OUTPUT_MODE_NORMAL;
//  LL_DAC_Init(DAC1, LL_DAC_CHANNEL_1, &DAC_InitStruct);
//  LL_DAC_DisableTrigger(DAC1, LL_DAC_CHANNEL_1);
//  /* USER CODE BEGIN DAC1_Init 2 */
//
//  /* USER CODE END DAC1_Init 2 */

}

