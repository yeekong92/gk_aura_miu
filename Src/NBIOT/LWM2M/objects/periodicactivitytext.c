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
    	"Get Reading\0",
    	"This activity returns the following:\r\n"
		"1) Meter reading(float, liter)\r\n"
		"2) Temperature(integer, Celsius)\r\n"
		"3) Alarm status(integer, bitmap)\r\n"
    	".\0",
    },
    (const char*[]) {
    	"Get Status\0",
    	"This activity returns device's status log.\r\n"
		"Data Type: Opaque\r\n"
		"Data: Refer manufacturer\r\n"
		"Settings: N/A\r\n"
    	"\0",
    },
    (const char*[]) {
    	"Query\0",
    	"This activity send query to device(via settings resource)."
		"Data Type: Opaque\r\n"
		"Data: Refer manufacturer\r\n"
		"Settings: Refer manufacturer"
    	"\0",
    },
};


