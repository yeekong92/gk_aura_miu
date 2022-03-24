/*
 * lpuart1.h
 *
 *  Created on: 23 Dec 2020
 *      Author: muhammad.ahmad@georgekent.net
 */

#ifndef INC_LPUART1_H_
#define INC_LPUART1_H_

#include "main.h"

#define LPUART1_CFG_DFT_BAUDRATE	9600

void LPUART1_Init(void);
void LPUART1_ReStart(void);
void LPUART1_ReInit(uint32_t _baudrate);
uint32_t LPUART1_GetBaudrate(void);
uint32_t LPUART1_GetAccurateBaudrate(void);
void LPUART1_SetPinoutsOpenDrain(bool _mcuRxPin, bool _mcuTxPin);
ErrorStatus LPUART1_Transmit(__IO char* _string);
void LPUART1_TransmitCpltCallback(void);
bool LPUART1_IsTransmitInProgress(void);
void LPUART1_ReceiveCallback(uint8_t _data8);
void LPUART1_RequestReceiveDataFlush(void);

#endif /* INC_LPUART1_H_ */
