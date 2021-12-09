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
    	"This activity returns water meter reading (unit: m3, data type: Float).\0",
    },
    (const char*[]) {
    	"Get Battery Level\0",
    	"This activity returns device's battery level (unit: V, data type: Float).\0",
    },
    (const char*[]) {
    	"Get Network Log\0",
    	"This activity returns network log.\0",
    },
    (const char*[]) {
    	"Reserved\0",
    	"This activity is reserved for future use.\0",
    },
};


