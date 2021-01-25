/*
 * lptim1.c
 *
 *  Created on: 25 Jan 2021
 *      Author: muhammad.ahmad@georgekent.net
 */
#include "common.h"
#include "lptim1.h"

void (*fpCounterCompareCallback)(void);
void (*fpAutoReloadMatchCallback)(void);
void (*fpCounterChangedToUpCallback)(void);
void (*fpCounterChangedToDownCallback)(void);

void LPTIM1_CompareCallback(void)
{
	if(NULL!= fpCounterCompareCallback)
	{
		fpCounterCompareCallback();
	}
}

void LPTIM1_AutoReloadMatchCallback(void)
{
	if(NULL!= fpAutoReloadMatchCallback)
	{
		fpAutoReloadMatchCallback();
	}
}

void LPTIM1_CounterChangedToUpCallback(void)
{
	if(NULL!= fpCounterChangedToUpCallback)
	{
		fpCounterChangedToUpCallback();
	}
}

void LPTIM1_CounterChangedToDownCallback(void)
{
	if(NULL!= fpCounterChangedToDownCallback)
	{
		fpCounterChangedToDownCallback();
	}
}
