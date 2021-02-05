/*
 * debug.h
 *
 *  Created on: 18 Dec 2020
 *      Author: muhammad.ahmad@georgekent.net
 */

#ifndef INC_DBG_H_
#define INC_DBG_H_

#include "main.h"
#include "printf.h"

#define DBG_CFG_BUF_SIZE		2400
#define DBG_CFG_SLEEP_DELAY_MS	1000

void DBG_Putc(void* _p, char _c);
void DBG_InitPrintf(void);
void DBG_Init(void);
void DBG_Task(void);
uint8_t DBG_TaskState(void);
#define DBG_Print(f_, ...)  		tfp_printf((f_), ##__VA_ARGS__)
#define DBG_PrintLine(f_, ...)  	{tfp_printf((f_), ##__VA_ARGS__);tfp_printf("\r\n");}
void DBG_PrintByte(uint8_t byte);

#endif /* INC_DBG_H_ */
