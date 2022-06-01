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
		"Alarm\0",
		"Monitor device's alarms.\r\n"
		"Data is device's alarm bitmap as following:\r\n"
		"bit0: Magnet tamper\r\n"
		"bit1: Tilt\r\n"
		"bit2: Wire cut\r\n"
		"bit3: Faulty sensor\r\n"
		"bit4: Battery low\r\n"
		"bit5: Back flow\r\n"
		"bit6: Burst\r\n"
		"bit7: No flow\r\n"
		"bit8: Leakage\r\n"
		"\0",
	},
	(const char*[]) {
		"Leakage\0",
		"Monitor leakage using water flow threshold.\r\n"
		"Data is water flow (m3/hr).\r\n"
		"\0",
	},
    (const char*[]) {
    	"Reverse Flow\0",
    	"Monitor reverse water flow.\r\n"
    	"Data is reverse water flow (m3/hr).\r\n"
    	"\0",
    },
};



