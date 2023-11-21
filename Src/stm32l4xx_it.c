#if PARTITION== 0
#else

#include "main.h"
#include "common.h"
#include "stm32l4xx_it.h"

#define DBG_Print

/******************************************************************************/
/*           Cortex-M4 Processor Interruption and Exception Handlers          */
/******************************************************************************/

void SYS_FailureHandler_Critical();
#define SYS_FailureHandler_Critical_ASM()		\
   __asm volatile(								\
			"MRS r0, MSP       \n"				\
			"B SYS_FailureHandler_Critical\n"	\
		 	 	 	 	 	 	 	 	 	 	)

typedef struct __attribute__((packed)) ContextStateFrame {
  uint32_t r0;
  uint32_t r1;
  uint32_t r2;
  uint32_t r3;
  uint32_t r12;
  uint32_t lr;
  uint32_t return_address;
  uint32_t xpsr;
} sContextStateFrame;

#define IT_HaltIfDebugging_ASM()                         \
  do {                                                   \
    if ((*(volatile uint32_t *)0xE000EDF0) & (1 << 0)) { \
      __asm("bkpt 1");                                   \
    }                                                    \
  } while (0)

#define IT_FailureHandler_ASM(_x)                \
  __asm volatile(                                \
      "tst lr, #4 \n"                            \
      "ite eq \n"                                \
      "mrseq r0, msp \n"                         \
      "mrsne r0, psp \n"                         \
      "b IT_FailureHandler \n"                   \
                                                 )

__attribute__((optimize("O0")))
void IT_FailureHandler(sContextStateFrame *frame) {
	config.failsafe.rtePC= frame->return_address;
  //IT_HaltIfDebugging_ASM();

  // Logic for dealing with the exception. Typically:
  //  - log the fault which occurred for postmortem analysis
  //  - If the fault is recoverable,
  //    - clear errors and return back to Thread Mode
  //  - else
  //    - reboot system

  //
  // Example "recovery" mechanism for UsageFaults while not running
  // in an ISR
  //

  volatile uint32_t *cfsr = (volatile uint32_t *)0xE000ED28;
  const uint32_t usage_fault_mask = 0xffff0000;
  const bool non_usage_fault_occurred = (*cfsr & ~usage_fault_mask) != 0;
  // the bottom 8 bits of the xpsr hold the exception number of the
  // executing exception or 0 if the processor is in Thread mode
  const bool faulted_from_exception = ((frame->xpsr & 0xFF) != 0);

  if (faulted_from_exception || non_usage_fault_occurred) {
    // For any fault within an ISR or non-usage faults let's reboot the system
    volatile uint32_t *aircr = (volatile uint32_t *)0xE000ED0C;
    //blocked by muhd *aircr = (0x05FA << 16) | 0x1 << 2;
    //blocked by muhd while (1) { } // should be unreachable
  }

  // If it's just a usage fault, let's "recover"
  // Clear any faults from the CFSR
  *cfsr |= *cfsr;
  // the instruction we will return to when we exit from the exception
  frame->return_address = (uint32_t)SYS_FailureHandler_Critical;//recover_from_task_fault;
  // the function we are returning to should never branch
  // so set lr to a pattern that would fault if it did
  frame->lr = 0xdeadbeef;
  // reset the psr state and only leave the
  // "thumb instruction interworking" bit set
  frame->xpsr = (1 << 24);
}

void NMI_Handler(void)/*This function handles Non maskable interrupt.*/
{
	config.failsafe.rteResetFlags|= NMI_Reset;
	//IT_FailureHandler_ASM();
}


void HardFault_Handler(void)/*This function handles Hard fault interrupt.*/
{
	config.failsafe.rteResetFlags|= HARDFAULT_Reset;
	IT_FailureHandler_ASM();
}


void MemManage_Handler(void)/*This function handles Memory management fault.*/
{
	config.failsafe.rteResetFlags|= MEMANAGE_Reset;
	//IT_FailureHandler_ASM();
}


void BusFault_Handler(void)/*brief This function handles Prefetch fault, memory access fault.*/
{
	config.failsafe.rteResetFlags|= BUSFAULT_Reset;
	//IT_FailureHandler_ASM();
}


void UsageFault_Handler(void)/*brief This function handles Undefined instruction or illegal state.*/
{
	config.failsafe.rteResetFlags|= USAGEFAULT_Reset;
	//IT_FailureHandler_ASM();
}


void SVC_Handler(void)/*This function handles System service call via SWI instruction.*/
{
	config.failsafe.rteResetFlags|= SVC_HANDLER_Reset;
	//IT_FailureHandler_ASM();
}


void DebugMon_Handler(void)/*This function handles Debug monitor.*/
{
	config.failsafe.rteResetFlags|= DEBUG_MON_Reset;
	//IT_FailureHandler_ASM();
}


void PendSV_Handler(void)/*This function handles Pendable request for system service.*/
{
//	config.failsafe.rteResetFlags|= PENDSV_Reset;
//	IT_FailureHandler_ASM();
	/* PendSV is used to trigger the start of context switching in RTOS.
	 * Normally, Systick would schedule context switching, but context switching should not start before serving all the interrupt.
	 * Thus PendSV is used to signal start of context switching.
	 * PendSV is the lowest priority interrupt by hardware design*/
}

void PVD_PVM_IRQHandler(void)/*This function handles PVD/PVM interrupt request.*/
{
	if(LL_EXTI_IsActiveFlag_0_31(LL_EXTI_LINE_16)!= RESET) /*PVD latched on exti line 16*/
	{
		LL_EXTI_ClearFlag_0_31(LL_EXTI_LINE_16);

		/*only do PVD reset when power pin is already latched.
		otherwise it could be a shutdown*/
		if(IOCTRL_MainPower_IsEnabled())
		{
			config.failsafe.rteResetFlags|= PVD_PVM_Reset;
			IT_FailureHandler_ASM();
		}
	}

//	LL_EXTI_ClearFlag_0_31(LL_EXTI_LINE_16);
//	config.failsafe.rteResetFlags|= PVD_PVM_Reset;
//	IT_FailureHandler_ASM();
}

extern uint32_t FAILSAFE_ulSWDGCounter;
extern uint64_t SYSCLK_rteSysTick;
void SysTick_Handler(void)/*This function handles System tick timer.*/
{
	/*
	 * IMPORTANT !!
	 * don't simply change this handler.
	 * to use, IT_FailureHandler_ASM we CANNOT have other function call
	 * inside this handler (or use inline function)!!
	 *
	 * */
	SYSCLK_rteSysTick++;

	if(config.failsafe.SWDGTimeout_ms!= (++(FAILSAFE_ulSWDGCounter)))
	{
		return;
	}
	FAILSAFE_ulSWDGCounter= 0;
	config.failsafe.rteResetFlags|= SWDG_Reset;
	IT_FailureHandler_ASM();
}


void WWDG_IRQHandler(void)/*This function handles Window watchdog interrupt.*/
{
	if(LL_WWDG_IsActiveFlag_EWKUP(WWDG)!= RESET)
	{
	   LL_WWDG_ClearFlag_EWKUP(WWDG);
	}
}

void ADC1_2_IRQHandler(void)/*This function handles ADC1 interrupt request.*/
{
  /* Check whether ADC group regular overrun caused the ADC interruption */
  if(LL_ADC_IsActiveFlag_OVR(ADC1) != 0)
  {
    /* Clear flag ADC group regular overrun */
    LL_ADC_ClearFlag_OVR(ADC1);
	SYS_Wakeup();

    /* Call interruption treatment function */
    //AdcGrpRegularOverrunError_Callback();
  }
}

#include "mcuadc.h"
void DMA1_Channel1_IRQHandler(void)/*This function handles DMA1 interrupt request.*/
{
	if(1== LL_DMA_IsActiveFlag_TC1(DMA1))/*transmit completed*/
	{
		LL_DMA_ClearFlag_TC1(DMA1);
		SYS_Wakeup();
	}

	if(1== LL_DMA_IsActiveFlag_TE1(DMA1))/*transmit error*/
	{
		LL_DMA_ClearFlag_TE1(DMA1);
		MCUADC_ErrorHandler(MCUADC_Error_DMA_TE);
		SYS_Wakeup();
	}

	LL_DMA_ClearFlag_GI1(DMA1);
}


void SPI1_TransactionCpltCallback(void);
void DMA1_Channel2_IRQHandler(void)/*This function handles DMA1 interrupt request.*/
{
	if(1== LL_DMA_IsActiveFlag_TC2(DMA1))
	{
		LL_DMA_ClearFlag_TC2(DMA1);
		SPI1_TransactionCpltCallback();
		SYS_Wakeup();
	}
	LL_DMA_ClearFlag_GI2(DMA1);/*global int flag also need to be cleared*/
}


void DMA1_Channel3_IRQHandler(void)/*This function handles DMA1 interrupt request.*/
{
}

extern void (*LPTIM1_CompareCallback)(void);
extern void (*LPTIM1_AutoReloadMatchCallback)(void);
extern void (*LPTIM1_CounterChangedToUpCallback)(void);
extern void (*LPTIM1_CounterChangedToDownCallback)(void);
void LPTIM1_IRQHandler(void)/*This function handles LPTIM1 interrupt request.*/
{
	if(1== LL_LPTIM_IsActiveFlag_ARRM(LPTIM1))
	{
		LL_LPTIM_ClearFLAG_ARRM(LPTIM1);
		LPTIM1_AutoReloadMatchCallback();
		//DBG_Print("------------------------------LL_LPTIM_IsActiveFlag_ARRM------ \r\n");
	}

	if(1== LL_LPTIM_IsActiveFlag_CMPM(LPTIM1))
	{
		LL_LPTIM_ClearFLAG_CMPM(LPTIM1);
		LPTIM1_CompareCallback();
		//DBG_Print("------------------------------LL_LPTIM_IsActiveFlag_CMPM------ \r\n");
	}

	if(1== LL_LPTIM_IsActiveFlag_UP(LPTIM1))
	{
		LL_LPTIM_ClearFlag_UP(LPTIM1);
		LPTIM1_CounterChangedToUpCallback();
		//DBG_Print("------------------------------LL_LPTIM_IsActiveFlag_UP------ \r\n");
	}

	if(1== LL_LPTIM_IsActiveFlag_DOWN(LPTIM1))
	{
		LL_LPTIM_ClearFlag_DOWN(LPTIM1);
		LPTIM1_CounterChangedToDownCallback();
		//DBG_Print("------------------------------LL_LPTIM_IsActiveFlag_DOWN------ \r\n");
	}
}

extern void (*LPTIM2_CompareCallback)(void);
extern void (*LPTIM2_AutoReloadMatchCallback)(void);
extern void (*LPTIM2_CounterChangedToUpCallback)(void);
extern void (*LPTIM2_CounterChangedToDownCallback)(void);
void LPTIM2_IRQHandler(void)/*This function handles LPTIM2 interrupt request.*/
{
	if(1== LL_LPTIM_IsActiveFlag_CMPM(LPTIM2))
	{
		LL_LPTIM_ClearFLAG_CMPM(LPTIM2);
		LPTIM2_CompareCallback();
		//DBG_Print("------------------------------LL_LPTIM_IsActiveFlag_CMPM------ \r\n");
	}

	if(1== LL_LPTIM_IsActiveFlag_ARRM(LPTIM2))
	{
		LL_LPTIM_ClearFLAG_ARRM(LPTIM2);
		LPTIM2_AutoReloadMatchCallback();
		//DBG_Print("------------------------------LL_LPTIM_IsActiveFlag_ARRM------ \r\n");
	}

	if(1== LL_LPTIM_IsActiveFlag_UP(LPTIM2))
	{
		LL_LPTIM_ClearFlag_UP(LPTIM2);
		LPTIM2_CounterChangedToUpCallback();
		//DBG_Print("------------------------------LL_LPTIM_IsActiveFlag_UP------ \r\n");
	}

	if(1== LL_LPTIM_IsActiveFlag_DOWN(LPTIM2))
	{
		LL_LPTIM_ClearFlag_DOWN(LPTIM2);
		LPTIM2_CounterChangedToDownCallback();
		//DBG_Print("------------------------------LL_LPTIM_IsActiveFlag_DOWN------ \r\n");
	}
}

void TIM6_DAC_IRQHandler(void)
{
	if(1== LL_TIM_IsActiveFlag_UPDATE(TIM6))
	{
		LL_TIM_ClearFlag_UPDATE(TIM6);
	}
}

void RTCALARM_A_Callback(void);
void RTC_Alarm_IRQHandler(void)/*This function handles RTC_Alarm interrupt request.*/
{
	if(0!= LL_RTC_IsEnabledIT_ALRA(RTC))
	{
		if(0!= LL_RTC_IsActiveFlag_ALRA(RTC))
		{
			RTCALARM_A_Callback();
			LL_RTC_ClearFlag_ALRA(RTC);
			//DBG_Print("RTCALARM_A_Callback \r\n");
			SYS_Wakeup();
		}
	}
	LL_EXTI_ClearFlag_0_31(LL_EXTI_LINE_18);
}


void SYSSLEEP_EventCallback(void);
void RTC_WKUP_IRQHandler(void)/*This function handles RTC_WKUP interrupt request.*/
{
  /* Check WUT flag */
  if(LL_RTC_IsActiveFlag_WUT(RTC) == 1)
  {
    LL_RTC_ClearFlag_WUT(RTC); /* Reset Wake up flag */

    SYSSLEEP_EventCallback();
  }
  LL_EXTI_ClearFlag_0_31(LL_EXTI_LINE_20);/* clear exti line 20 flag */
  SYS_Wakeup();
}


 void LPUART1_TransmitCpltCallback(void);
 void DMA2_Channel6_IRQHandler(void)/*This function handles DMA2_Channel6 interrupt request.*/
 {
 	if(1== LL_DMA_IsActiveFlag_TC6(DMA2))
 	{
 		LL_DMA_ClearFlag_TC6(DMA2);
 		LPUART1_TransmitCpltCallback();
		SYS_Wakeup();
 	}

 	LL_DMA_ClearFlag_GI6(DMA2);/*global int flag also need to be cleared*/
 }


void LPUART1_ReceiveCallback(uint8_t _data8);
void LPUART1_IRQHandler(void)/*This function handles LPUART1 interrupt request.*/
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
		SYS_Wakeup();
	}
	else
	{
		WRITE_REG(LPUART1->ICR, 0xFFFF);
		SYS_Wakeup();
	}
}


__IO extern ITStatus LIS2DH12_Interrupt_INT2;
void EXTI0_IRQHandler(void)/*This function handles external lines 0 interrupt request.*/
{
	DBG_Print("------------------------------MEMS_INT2_EXTI_Line---------------------------------------------- \r\n");
	if(LL_EXTI_IsActiveFlag_0_31(MEMS_INT2_EXTI_Line)!= RESET)
	{
		LL_EXTI_ClearFlag_0_31(MEMS_INT2_EXTI_Line);
		LIS2DH12_Interrupt_INT2= SET;
		SYS_Wakeup();
	}
}


__IO extern ITStatus LIS2DH12_Interrupt_INT1;
void EXTI1_IRQHandler(void)/*This function handles external lines 1 interrupt request.*/
{
	DBG_Print("------------------------------MEMS_INT1_EXTI_Line---------------------------------------------- \r\n");
	if(LL_EXTI_IsActiveFlag_0_31(MEMS_INT1_EXTI_Line)!= RESET)
	{
		LL_EXTI_ClearFlag_0_31(MEMS_INT1_EXTI_Line);
		LIS2DH12_Interrupt_INT1= SET;
		SYS_Wakeup();
	}
}


__IO extern ITStatus NFCTAG_Interrupt_GPO;
void EXTI2_IRQHandler(void)/*This function handles external lines 2 interrupt request.*/
{
	if(LL_EXTI_IsActiveFlag_0_31(NFC_BUSY_EXTI_Line)!= RESET)
	{
		LL_EXTI_ClearFlag_0_31(NFC_BUSY_EXTI_Line);
		NFCTAG_Interrupt_GPO= SET;
		SYS_Wakeup();
	}
}


__IO extern ITStatus DIGISENSOR_RSTamper_Interrupt;
void EXTI3_IRQHandler(void)/*This function handles external lines 3 interrupt request.*/
{
	if(LL_EXTI_IsActiveFlag_0_31(RS_TAMPER_EXTI_Line)!= RESET)
	{
		LL_EXTI_ClearFlag_0_31(RS_TAMPER_EXTI_Line);
		DIGISENSOR_RSTamper_Interrupt= SET;
		SYS_Wakeup();
	}
}

__IO extern ITStatus DIGISENSOR_TamperIn_Interrupt;
void ELSTER_CH1DPinCallback(void);
void EXTI9_5_IRQHandler(void)/*This function handles external lines 5 to 9 interrupt request.*/
{
	if(LL_EXTI_IsActiveFlag_0_31(TAMPER_IN_EXTI_Line)!= RESET)
	{
		LL_EXTI_ClearFlag_0_31(TAMPER_IN_EXTI_Line);
		DIGISENSOR_TamperIn_Interrupt= SET;
		SYS_Wakeup();
	}

	if(LL_EXTI_IsActiveFlag_0_31(LPTIM1_IN2_EXTI_Line)!= RESET)
	{
		LL_EXTI_ClearFlag_0_31(LPTIM1_IN2_EXTI_Line);
		ELSTER_CH1DPinCallback();
		SYS_Wakeup();/*no need to run Elster task up but we just wake up for precaution*/
	}
}

__IO extern ITStatus DIGISENSOR_PBMag_Interrupt;
__IO extern ITStatus MAX17260_Interrupt_ALRT;
void EXTI15_10_IRQHandler(void)/*This function handles external lines 10 to 15 interrupt request.*/
{
	//DBG_Print("------------------------------EXTI15_10_IRQHandler---------------------------------------------- \r\n");
	if(LL_EXTI_IsActiveFlag_0_31(FUEL_GAUGE_ALRT_EXTI_Line)!= RESET)
	{
		//DBG_Print("------------------------------MAX17260_Interrupt_ALRT---------------------------------------------- \r\n");
		LL_EXTI_ClearFlag_0_31(FUEL_GAUGE_ALRT_EXTI_Line);
		MAX17260_Interrupt_ALRT= SET;
		SYS_Wakeup();
	}

	if(LL_EXTI_IsActiveFlag_0_31(PWR_BY_MAG_EXTI_Line)!= RESET)
	{
		LL_EXTI_ClearFlag_0_31(PWR_BY_MAG_EXTI_Line);
		DIGISENSOR_PBMag_Interrupt= SET;
		SYS_Wakeup();
	}
}
#endif
