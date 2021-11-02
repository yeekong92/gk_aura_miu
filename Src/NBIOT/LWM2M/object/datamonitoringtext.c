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
		"Battery\0",
		"Monitor device's battery voltage (unit: milivolt).\0"
	},
//    (const char*[]) {
//    	"Tilt\0",
//    	"Monitor device tilting (unit: integer counter).\0",
//    },
//    (const char*[]) {
//    	"Magnet Tamper\0",
//    	"Monitor magnet tamper (unit: integer counter).\0",
//    },
//    (const char*[]) {
//    	"Tamper\0",
//    	"Monitor tamper or wire cut switch (unit: integer counter).\0",
//    },
//    (const char*[]) {
//    	"Reverse Flow\0",
//    	"Monitor reverse water flow (unit: m3/hr).\0",
//    },
//    (const char*[]) {
//    	"Large Flow\0",
//    	"Monitor abnormally large water flow (unit: m3/hr).\0",
//    },
//    (const char*[]) {
//    	"No Flow\0",
//    	"Monitor absent water flow (unit: m3/hr).\0",
//    },
    (const char*[]) {
    	"Small Flow\0",
    	"Monitor abnormally small water flow (unit: m3/hr).\0",
    },
};



