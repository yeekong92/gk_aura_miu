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
    	"This activity returns water meter reading.\r\n"
    	"Data type: Float\r\n"
		"Unit: m3"
    	".\0",
    },
    (const char*[]) {
    	"Get Device Status\0",
    	"This activity returns device's status.\r\n"
		"Data type: Opaque\r\n"
		"Opaque Data: Refer Manufacturer"
    	"\0",
    },
    (const char*[]) {
    	"Get Modem Status\0",
    	"This activity returns modem status."
		"Data type: Opaque\r\n"
		"Opaque Data: Refer Manufacturer"
    	"\0",
    },
    (const char*[]) {
    	"Execute Custom Command\0",
    	"This activity is executes custom command supplied by option resource.\0",
    },
};


