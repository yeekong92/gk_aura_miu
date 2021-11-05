/*
 * datamonitoringtext.c
 *
 *  Created on: 2 Nov 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#include "common.h"
#include "periodicactivity.h"

const char *const *const DTMON_TEXT[]=
{
	(const char*[]) {
		"Tamper\0",
		"Monitor device's tamper counter (unit: integer counter).\0",
	},
	(const char*[]) {
		"Battery\0",
		"Monitor device's battery capacity (unit: Ah).\0"
	},
    (const char*[]) {
    	"Low Flow\0",
    	"Monitor abnormally small water flow (unit: m3/hr).\0",
    },
    (const char*[]) {
    	"Reverse Flow\0",
    	"Monitor reverse water flow (unit: m3/hr).\0",
    },
};



