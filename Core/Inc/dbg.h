/*
 * debug.h
 *
 *  Created on: 18 Dec 2020
 *      Author: muhammad.ahmad@georgekent.net
 */

#ifndef INC_DBG_H_
#define INC_DBG_H_

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include "main.h"
#include "printf.h"

#define DBG_CONFIG_BUF_SIZE	1200

void DBG_Putc(void* _p, char _c);
void DBG_InitPrintf(void);
void DBG_Init(void);
void DBG_Task(void);
bool DBG_KeepAwake(void);
#define DBG_Print(f_, ...)  		tfp_printf((f_), ##__VA_ARGS__)
#define DBG_PrintLine(f_, ...)  	{tfp_printf((f_), ##__VA_ARGS__);tfp_printf("\r\n");}
void DBG_PrintByte(uint8_t byte);

#endif /* INC_DBG_H_ */
