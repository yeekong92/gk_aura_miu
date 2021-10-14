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

#define DBG_CFG_BUF_SIZE		5000//2400
#define DBG_CFG_SLEEP_DELAY_MS	1000

void DBG_Init(void);
void DBG_Task(void);
void DBG_Flush(void);
SYS_TaskState_t DBG_TaskState(void);
#define DBG_Print(f_, ...)  		printf((f_), ##__VA_ARGS__)
#define DBG_PrintLine(f_, ...)  	{printf((f_), ##__VA_ARGS__);printf("\r\n");}
void DBG_PrintByte(uint8_t _byte);

#endif /* INC_DBG_H_ */
