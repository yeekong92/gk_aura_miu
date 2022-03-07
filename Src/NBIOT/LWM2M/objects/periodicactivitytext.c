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
    	"This activity returns the following: "
		"1) Meter reading(float, liter). "
		"2) Temperature(integer, Celsius). "
		"3) Alarm status(integer, bitmap). "
    	"\0",
    },
    (const char*[]) {
    	"Get Status\0",
    	"This activity returns device's status log. "
		"Data Type: Opaque. "
		"Data: Refer manufacturer. "
		"Settings: N/A. "
    	"\0",
    },
    (const char*[]) {
    	"Query\0",
    	"This activity send query to device(via settings resource). "
		"Data Type: Opaque. "
		"Data: Refer manufacturer. "
		"Settings: Refer manufacturer. "
    	"\0",
    },
};


