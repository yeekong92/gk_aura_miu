/*
 * diag_flow.h
 *
 *  Created on: 27 Mar 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#ifndef DIAG_FLOW_H_
#define DIAG_FLOW_H_

#include "main.h"

typedef enum
{
	DCODE_EXTENDED,
	DCODE_LOAD_SYS_CFG,
	DCODE_STAY_ON_CURRENT_BANK,
	DCODE_JUMPING_TO_OTHER_BANK,
	DCODE_PREINIT_DONE,
	DCODE_CFG_LOADED,
	DCODE_STORE_CFG,
}DCODE_Flow_t;

#endif /* DIAG_FLOW_H_ */
