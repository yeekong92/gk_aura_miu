/*
 * periodicactivitytext.c
 *
 *  Created on: 29 Oct 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#include "common.h"
#include "periodicactivity.h"

const char *const *const PRACT_TEXT[]=
{
    (const char*[]) {
    	"Get Meter Reading\0",
    	"This activity returns meter reading with following options: "
		"\r\n-l returns liter. "
		"\r\n-m returns meter cube. "
		"\r\n-p returns pulser counter value.\0",
    },
    (const char*[]) {
    	"Get Temperature\0",
    	"This activity returns temperature.\0",
    },
};


