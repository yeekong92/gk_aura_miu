/*
 * datamonitoringtext.c
 *
 *  Created on: 2 Nov 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#include "common.h"
#include "datamonitoring.h"

const char *const *const DTMON_TEXT[]=
{
	(const char*[]) {
		"Tamper\0",
		"Monitor device's tamper counter (unit: integer counter).\0",
	},
	(const char*[]) {
		"High Flow\0",
    	"Monitor abnormally high water flow (unit: m3/hr).\0",
	},
    (const char*[]) {
    	"Reverse Flow\0",
    	"Monitor reverse water flow (unit: m3/hr).\0",
    },
    (const char*[]) {
    	"Average Current\0",
    	"Monitor device average current consumption (unit: Ah).\0",
    },
};



